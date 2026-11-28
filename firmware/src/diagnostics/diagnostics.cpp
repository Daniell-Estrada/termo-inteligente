#include <Arduino.h>

#include <algorithm>

#include "config.h"
#include "hw/actuators.h"
#include "hw/board.h"
#include "hw/oled_display.h"
#include "hw/sensors.h"

namespace {

constexpr uint32_t FAN_TEST_MS = 15000;
constexpr uint32_t REED_WATCH_MS = 15000;
constexpr uint32_t CARD_WAIT_MS = 10000;
constexpr uint32_t OLED_FILL_MS = 700;
constexpr uint32_t DHT_RETRY_MS = 2100;
constexpr uint32_t SERVO_SETTLE_MS = 1200;
constexpr int SAMPLES = 5;
constexpr float MAX_PROBE_SPREAD_C = 0.5f;
constexpr float MAX_DISTANCE_SPREAD_CM = 2.0f;

hw::InsideProbe insideProbe(config::pin::INSIDE_PROBE);
hw::AmbientSensor ambientSensor(config::pin::AMBIENT_SENSOR);
hw::UltrasonicSensor ultrasonic(config::pin::ULTRASONIC_TRIG, config::pin::ULTRASONIC_ECHO,
                                config::ULTRASONIC_TIMEOUT_US);
hw::UltrasonicSensor lowerUltrasonic(config::pin::LOWER_ULTRASONIC_TRIG, config::pin::LOWER_ULTRASONIC_ECHO,
                                     config::ULTRASONIC_TIMEOUT_US);
hw::LidSwitch lidSwitch(config::pin::LID_SWITCH, config::LID_OPEN_WHEN_HIGH);
hw::CardReader cardReader(config::pin::RFID_SS, config::pin::RFID_RST, config::pin::RFID_SCK, config::pin::RFID_MISO,
                          config::pin::RFID_MOSI);
hw::LockServo lockServo(hw::lockServoConfig());
hw::Fan fan(config::pin::FAN);
hw::Buzzer activeBuzzer(config::pin::BUZZER, hw::BuzzerDrive::Level);
hw::OledDisplay oled(config::pin::I2C_SDA, config::pin::I2C_SCL);

void result(const char* component, bool ok, const String& detail) {
  Serial.printf("RESULT,%s,%s,%s\n", component, ok ? "OK" : "FAIL", detail.c_str());
}

struct Spread {
  float min = 1e9f;
  float max = -1e9f;
  float sum = 0.0f;
  int count = 0;
  void add(float value) {
    min = std::min(min, value);
    max = std::max(max, value);
    sum += value;
    ++count;
  }
  float mean() const { return count > 0 ? sum / count : 0.0f; }
  float range() const { return count > 0 ? max - min : 0.0f; }
};

void testInsideProbe() {
  Spread readings;
  for (int i = 0; i < SAMPLES; ++i) {
    if (const std::optional<float> celsius = insideProbe.readBlocking()) readings.add(*celsius);
  }
  if (readings.count < SAMPLES) {
    result("DS18B20", false, String(readings.count) + "/5 valid readings (check DATA on GPIO 4 and 4.7k pull-up)");
    return;
  }
  result("DS18B20", readings.range() < MAX_PROBE_SPREAD_C,
         String(readings.mean(), 2) + " C, spread " + String(readings.range(), 2) + " C");
}

void testAmbientSensor() {
  hw::AmbientSample sample;
  for (int attempt = 0; attempt < 3 && !(sample.temperatureC && sample.humidityPct); ++attempt) {
    delay(DHT_RETRY_MS);
    sample = ambientSensor.read();
  }
  if (!sample.temperatureC || !sample.humidityPct) {
    result("DHT11", false, "no reading on GPIO 15 (check DATA and 3.3V)");
    return;
  }
  const bool plausible = *sample.temperatureC > 0 && *sample.temperatureC < 50 && *sample.humidityPct >= 20 &&
                         *sample.humidityPct <= 95;
  result("DHT11", plausible, String(*sample.temperatureC, 1) + " C, " + String(*sample.humidityPct, 0) + " %RH");
}

void testDisplay() {
  if (!oled.ready()) {
    result("OLED", false, "no answer at 0x3C/0x3D (SDA 21, SCL 22, VCC 3.3V)");
    return;
  }
  oled.fill();
  delay(OLED_FILL_MS);
  oled.drawStatus("PRUEBA", "OLED OK 128x64", "", "");
  result("OLED", true, "check visually: white screen, then PRUEBA");
}

void watchLid(uint32_t durationMs) {
  int last = lidSwitch.rawLevel();
  int changes = 0;
  Serial.printf("reed start level %d, move the magnet...\n", last);
  const uint32_t start = millis();
  while (millis() - start < durationMs) {
    const int level = lidSwitch.rawLevel();
    if (level != last) {
      ++changes;
      last = level;
      Serial.printf("  change %d: level %d\n", changes, level);
      delay(50);
    }
  }
  result("REED", changes >= 2, String(changes) + " changes in " + String(durationMs / 1000) + " s");
}

void testFan() {
  fan.set(true);
  Serial.println("fan on for 15 s");
  delay(FAN_TEST_MS);
  fan.set(false);
  result("FAN", true, "GPIO 26 switched; check visually that it spun");
}

void testUltrasonic(hw::UltrasonicSensor& sensor, const char* component, const char* wiring) {
  Spread readings;
  for (int i = 0; i < SAMPLES; ++i) {
    const std::optional<float> distance = sensor.measureCm();
    if (distance) readings.add(*distance);
    Serial.printf("  reading %d: %s\n", i + 1, distance ? (String(*distance, 1) + " cm").c_str() : "no echo");
    delay(100);
  }
  if (readings.count == 0) {
    result(component, false, String("no echo: check VCC 5V, ") + wiring);
    return;
  }
  result(component, readings.count == SAMPLES && readings.range() < MAX_DISTANCE_SPREAD_CM,
         String(readings.count) + "/5 echoes, mean " + String(readings.mean(), 1) + " cm, spread " +
             String(readings.range(), 1) + " cm");
}

void testUpperUltrasonic() { testUltrasonic(ultrasonic, "HC-SR04 upper", "TRIG->32, ECHO->divider->34"); }

void testLowerUltrasonic() { testUltrasonic(lowerUltrasonic, "HC-SR04 lower", "TRIG->14, ECHO->divider->35"); }

void testCardReader() {
  const uint8_t version = cardReader.chipVersion();
  if (!hw::CardReader::isChipVersionValid(version)) {
    result("RC522", false, "no answer: check 3.3V, SDA->5, SCK->13, MOSI->23, MISO->19, RST->17");
    return;
  }
  Serial.printf("rc522 version 0x%02X, present a card (10 s)\n", version);
  char uid[hw::CARD_UID_SIZE];
  const uint32_t start = millis();
  while (millis() - start < CARD_WAIT_MS) {
    if (cardReader.poll(uid, sizeof(uid))) {
      result("RC522", true, String("card UID ") + uid);
      return;
    }
    delay(50);
  }
  result("RC522", true, "chip answers, no card presented");
}

void testBuzzer() {
  Serial.println("buzzer phase 1: steady level (active buzzer)");
  activeBuzzer.play(1);
  delay(1000);
  activeBuzzer.play(0);
  delay(700);
  Serial.println("buzzer phase 2: 2 kHz tone (passive buzzer)");
  tone(config::pin::BUZZER, 2000);
  delay(1000);
  noTone(config::pin::BUZZER);
  activeBuzzer.begin();
  result("BUZZER", true, "phase 1 audible = active, only phase 2 = passive");
}

void closeDoor() { lockServo.moveToBlocking(config::SERVO_LOCKED_US); }

void openDoor() {
  lockServo.moveToBlocking(config::SERVO_UNLOCKED_US);
  delay(config::SERVO_RELEASE_DELAY_MS);
  lockServo.release();
}

void testDoorWithReed() {
  closeDoor();
  delay(SERVO_SETTLE_MS);
  const int closedLevel = lidSwitch.rawLevel();
  openDoor();
  delay(SERVO_SETTLE_MS);
  const int openLevel = lidSwitch.rawLevel();
  closeDoor();
  delay(SERVO_SETTLE_MS);
  const int closedAgainLevel = lidSwitch.rawLevel();
  const bool ok = closedLevel != openLevel && closedLevel == closedAgainLevel;
  result("DOOR+REED", ok,
         String("closed=") + closedLevel + " open=" + openLevel + " closed_again=" + closedAgainLevel +
             (ok ? (closedLevel == LOW ? " (LID_OPEN_WHEN_HIGH = true)" : " (LID_OPEN_WHEN_HIGH = false)") : ""));
}

void testServo() {
  closeDoor();
  delay(800);
  openDoor();
  delay(800);
  closeDoor();
  result("SERVO", true, "closed-open-closed sent on GPIO 18; check the travel visually");
}

void runAll() {
  Serial.println("== automatic tests ==");
  testInsideProbe();
  testAmbientSensor();
  testDisplay();
  testUpperUltrasonic();
  testLowerUltrasonic();
  testCardReader();
  testBuzzer();
  testFan();
  testDoorWithReed();
  Serial.println("== end ==");
}

}

void setup() {
  Serial.begin(config::SERIAL_BAUD);
  delay(300);
  lidSwitch.begin();
  fan.begin();
  ultrasonic.begin();
  lowerUltrasonic.begin();
  activeBuzzer.begin();
  cardReader.begin();
  oled.begin();
  insideProbe.begin();
  ambientSensor.begin();
  lockServo.begin();
  Serial.println("READY. commands: a t h o r v s p b c x u l f");
}

void loop() {
  if (!Serial.available()) return;
  switch (Serial.read()) {
    case 'a':
      runAll();
      break;
    case 't':
      testInsideProbe();
      break;
    case 'h':
      testAmbientSensor();
      break;
    case 'o':
      testDisplay();
      break;
    case 'r':
      watchLid(REED_WATCH_MS);
      break;
    case 'v':
      testFan();
      break;
    case 's':
      testServo();
      break;
    case 'p':
      testDoorWithReed();
      break;
    case 'b':
      testBuzzer();
      break;
    case 'u':
      testUpperUltrasonic();
      break;
    case 'l':
      testLowerUltrasonic();
      break;
    case 'f':
      testCardReader();
      break;
    case 'c':
      closeDoor();
      Serial.println("door closed and held");
      break;
    case 'x':
      openDoor();
      Serial.println("door open, servo released");
      break;
    default:
      break;
  }
}
