#include "sensors.h"

#include <SPI.h>

#include <cmath>
#include <cstdio>

namespace hw {

namespace {
constexpr float DS18B20_POWER_ON_RESET_C = 85.0f;
constexpr float SPEED_OF_SOUND_CM_PER_US = 0.0343f;
constexpr uint32_t TRIG_SETTLE_US = 2;
constexpr uint32_t TRIG_PULSE_US = 10;
}

InsideProbe::InsideProbe(uint8_t pin) : bus_(pin), sensor_(&bus_) {}

bool InsideProbe::begin() {
  sensor_.begin();
  sensor_.setWaitForConversion(false);
  sensor_.requestTemperatures();
  return sensor_.getDeviceCount() > 0;
}

std::optional<float> InsideProbe::validated(float celsius) {
  if (celsius == DEVICE_DISCONNECTED_C || celsius == DS18B20_POWER_ON_RESET_C) return std::nullopt;
  return celsius;
}

std::optional<float> InsideProbe::readAndRequestNext() {
  const std::optional<float> reading = validated(sensor_.getTempCByIndex(0));
  sensor_.requestTemperatures();
  return reading;
}

std::optional<float> InsideProbe::readBlocking() {
  sensor_.setWaitForConversion(true);
  sensor_.requestTemperatures();
  const std::optional<float> reading = validated(sensor_.getTempCByIndex(0));
  sensor_.setWaitForConversion(false);
  return reading;
}

AmbientSensor::AmbientSensor(uint8_t pin) : dht_(pin, DHT11) {}

void AmbientSensor::begin() { dht_.begin(); }

AmbientSample AmbientSensor::read() {
  const float humidity = dht_.readHumidity();
  const float temperature = dht_.readTemperature();
  AmbientSample sample;
  if (!std::isnan(temperature)) sample.temperatureC = temperature;
  if (!std::isnan(humidity)) sample.humidityPct = humidity;
  return sample;
}

UltrasonicSensor::UltrasonicSensor(uint8_t trigPin, uint8_t echoPin, uint32_t timeoutUs)
    : trigPin_(trigPin), echoPin_(echoPin), timeoutUs_(timeoutUs) {}

void UltrasonicSensor::begin() {
  pinMode(trigPin_, OUTPUT);
  pinMode(echoPin_, INPUT);
  digitalWrite(trigPin_, LOW);
}

std::optional<float> UltrasonicSensor::measureCm() {
  digitalWrite(trigPin_, LOW);
  delayMicroseconds(TRIG_SETTLE_US);
  digitalWrite(trigPin_, HIGH);
  delayMicroseconds(TRIG_PULSE_US);
  digitalWrite(trigPin_, LOW);
  const unsigned long echoUs = pulseIn(echoPin_, HIGH, timeoutUs_);
  if (echoUs == 0) return std::nullopt;
  return static_cast<float>(echoUs) * SPEED_OF_SOUND_CM_PER_US / 2.0f;
}

LidSwitch::LidSwitch(uint8_t pin, bool openWhenHigh) : pin_(pin), openWhenHigh_(openWhenHigh) {}

void LidSwitch::begin() { pinMode(pin_, INPUT_PULLUP); }

int LidSwitch::rawLevel() const { return digitalRead(pin_); }

bool LidSwitch::isOpen() const { return (rawLevel() == HIGH) == openWhenHigh_; }

CardReader::CardReader(uint8_t ssPin, uint8_t rstPin, uint8_t sckPin, uint8_t misoPin, uint8_t mosiPin)
    : reader_(ssPin, rstPin), sckPin_(sckPin), misoPin_(misoPin), mosiPin_(mosiPin), ssPin_(ssPin) {}

uint8_t CardReader::begin() {
  SPI.begin(sckPin_, misoPin_, mosiPin_, ssPin_);
  reader_.PCD_Init();
  return chipVersion();
}

uint8_t CardReader::chipVersion() { return reader_.PCD_ReadRegister(MFRC522::VersionReg); }

bool CardReader::poll(char* uid, size_t capacity) {
  if (!reader_.PICC_IsNewCardPresent() || !reader_.PICC_ReadCardSerial()) return false;
  size_t length = 0;
  for (byte i = 0; i < reader_.uid.size && length + 2 < capacity; ++i) {
    std::snprintf(uid + length, capacity - length, "%02X", reader_.uid.uidByte[i]);
    length += 2;
  }
  uid[length] = '\0';
  reader_.PICC_HaltA();
  reader_.PCD_StopCrypto1();
  return length > 0;
}

}
