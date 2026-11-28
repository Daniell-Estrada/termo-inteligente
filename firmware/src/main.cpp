#include <Arduino.h>

#include <cstdio>
#include <optional>

#include "app/periodic.h"
#include "app/profile_store.h"
#include "app/serial_console.h"
#include "card_authorizer.h"
#include "config.h"
#include "event_sink.h"
#include "hw/actuators.h"
#include "hw/board.h"
#include "hw/oled_display.h"
#include "hw/sensors.h"
#include "net/command_sources.h"
#include "net/firebase_client.h"
#include "net/network_service.h"
#include "net/rtos.h"
#include "secrets.h"
#include "thermo_controller.h"
#include "ui/boot_sequence.h"
#include "ui/dashboard.h"
#include "ui/feedback.h"
#include "ui/strings_es.h"

namespace {

constexpr size_t EVENT_QUEUE_LENGTH = 20;
constexpr size_t COMMAND_QUEUE_LENGTH = 8;
constexpr size_t LOG_QUEUE_LENGTH = 16;
constexpr uint8_t NETWORK_CORE = 0;
constexpr uint32_t SERIAL_READ_TIMEOUT_MS = 200;
constexpr const char* SERIAL_SOURCE = "Serial";

thermo::ThermoSettings settings = config::thermoSettings();
const thermo::CardAuthorizer authorizer(secrets::AUTHORIZED_CARDS,
                                        sizeof(secrets::AUTHORIZED_CARDS) / sizeof(secrets::AUTHORIZED_CARDS[0]));

hw::InsideProbe insideProbe(config::pin::INSIDE_PROBE);
hw::AmbientSensor ambientSensor(config::pin::AMBIENT_SENSOR);
hw::UltrasonicSensor ultrasonic(config::pin::ULTRASONIC_TRIG, config::pin::ULTRASONIC_ECHO,
                                config::ULTRASONIC_TIMEOUT_US);
hw::UltrasonicSensor lowerUltrasonic(config::pin::LOWER_ULTRASONIC_TRIG, config::pin::LOWER_ULTRASONIC_ECHO,
                                     config::ULTRASONIC_TIMEOUT_US);
thermo::Compartment nextCompartment = thermo::Compartment::Upper;
hw::LidSwitch lidSwitch(config::pin::LID_SWITCH, config::LID_OPEN_WHEN_HIGH);
hw::CardReader cardReader(config::pin::RFID_SS, config::pin::RFID_RST, config::pin::RFID_SCK, config::pin::RFID_MISO,
                          config::pin::RFID_MOSI);
hw::LockServo lockServo(hw::lockServoConfig());
hw::Fan fan(config::pin::FAN);
hw::Buzzer buzzer(config::pin::BUZZER, hw::BUZZER_DRIVE);
hw::OledDisplay oled(config::pin::I2C_SDA, config::pin::I2C_SCL);

net::LogQueue logQueue(LOG_QUEUE_LENGTH);
net::EventQueue eventQueue(EVENT_QUEUE_LENGTH);
net::CommandQueue commandQueue(COMMAND_QUEUE_LENGTH);
net::SharedState sharedState;
net::NetworkStatus networkStatus;
net::QueueEventSink networkSink(eventQueue);

app::SerialConsole console(Serial, logQueue);
ui::SoundEffects sounds;
ui::LockHaptics haptics(lockServo);
app::ProfileStore profileStore(config::DEFAULT_PROFILE);
app::CalibrationStore calibrationStore;
extern ui::Dashboard dashboard;
thermo::EventFanOut<7> events(
    {&console, &networkSink, &sounds, &haptics, &profileStore, &calibrationStore, &dashboard});
thermo::ThermoController controller(settings, thermo::builtinProfile(config::DEFAULT_PROFILE), authorizer, events);
struct RebootRequest {
  uint32_t requestedAtMs;
  std::optional<uint32_t> queueEmptySinceMs;
};
std::optional<RebootRequest> reboot;
ui::Dashboard dashboard(oled, settings, controller.temperatureStats(),
                        {config::DISPLAY_OVERLAY_MS, config::DISPLAY_PAGE_MS});

net::FirebaseClient firebase(secrets::FIREBASE_URL, secrets::FIREBASE_SECRET, config::HTTP_TIMEOUT_MS, logQueue);
net::TelegramChannel telegram(secrets::TELEGRAM_BOT_TOKEN, secrets::TELEGRAM_CHAT_ID, sharedState, logQueue);
net::AppCommandChannel appCommands(firebase, logQueue);
net::NetworkService network({secrets::WIFI_SSID, secrets::WIFI_PASSWORD},
                            {config::FIREBASE_CURRENT_PERIOD_MS, config::FIREBASE_HISTORY_PERIOD_MS,
                             config::TELEGRAM_POLL_PERIOD_MS, config::APP_COMMAND_POLL_PERIOD_MS,
                             config::WIFI_RESTART_AFTER_MS, config::NETWORK_TASK_IDLE_MS},
                            sharedState, networkStatus, eventQueue, commandQueue, logQueue, firebase, telegram,
                            appCommands);

app::Periodic insideTimer(config::INSIDE_READ_PERIOD_MS);
app::Periodic ambientTimer(config::AMBIENT_READ_PERIOD_MS);
app::Periodic distanceTimer(config::DISTANCE_READ_PERIOD_MS);
app::Periodic displayTimer(config::DISPLAY_REFRESH_PERIOD_MS);
app::Periodic shareTimer(config::SHARED_STATE_PERIOD_MS);
app::Periodic csvTimer(config::CSV_LOG_PERIOD_MS);

bool probeDisplay() { return oled.ready(); }

bool probeInside() { return insideProbe.readBlocking().has_value(); }

bool probeAmbient() {
  const hw::AmbientSample sample = ambientSensor.read();
  return sample.temperatureC.has_value() && sample.humidityPct.has_value();
}

bool probeUltrasonic() { return ultrasonic.measureCm().has_value(); }

bool probeLowerUltrasonic() { return lowerUltrasonic.measureCm().has_value(); }

bool probeCardReader() { return hw::CardReader::isChipVersionValid(cardReader.chipVersion()); }

bool probeFan() {
  fan.set(true);
  delay(config::BOOT_FAN_PULSE_MS);
  fan.set(false);
  return true;
}

bool probeServo() {
  lockServo.moveToBlocking(config::SERVO_LOCKED_US + config::SERVO_NUDGE_US);
  lockServo.moveToBlocking(config::SERVO_LOCKED_US);
  return true;
}

bool probeBuzzer() { return true; }

const ui::SelfTestItem SELF_TEST[] = {
    {ui::es::oled::PART_DISPLAY, probeDisplay},     {ui::es::oled::PART_PROBE, probeInside},
    {ui::es::oled::PART_AMBIENT, probeAmbient},     {ui::es::oled::PART_ULTRASONIC, probeUltrasonic},
    {ui::es::oled::PART_LOWER_ULTRASONIC, probeLowerUltrasonic},
    {ui::es::oled::PART_RFID, probeCardReader},     {ui::es::oled::PART_FAN, probeFan},
    {ui::es::oled::PART_SERVO, probeServo},         {ui::es::oled::PART_BUZZER, probeBuzzer},
};
constexpr size_t SELF_TEST_COUNT = sizeof(SELF_TEST) / sizeof(SELF_TEST[0]);

bool isServoProbe(const ui::SelfTestItem& item) { return item.probe == probeServo; }

void publishSelfTest(int passed, size_t total) {
  char detail[thermo::EVENT_DETAIL_SIZE];
  std::snprintf(detail, sizeof(detail), "%d/%d", passed, static_cast<int>(total));
  events.publish(thermo::makeEvent(thermo::EventType::SelfTest, detail));
}

void runRemoteSelfTest() {
  const bool servoSafe = controller.state().locked && !controller.state().lidOpen;
  ui::SelfTestItem items[SELF_TEST_COUNT];
  size_t count = 0;
  for (const ui::SelfTestItem& item : SELF_TEST) {
    if (servoSafe || !isServoProbe(item)) items[count++] = item;
  }
  ui::BootSequence boot(oled, buzzer);
  publishSelfTest(boot.runSelfTest(items, count), count);
}

void beginHardware() {
  lidSwitch.begin();
  ultrasonic.begin();
  lowerUltrasonic.begin();
  fan.begin();
  lockServo.begin();
  buzzer.begin();
  ambientSensor.begin();
  insideProbe.begin();
  const uint8_t oledAddress = oled.begin();
  const uint8_t rfidVersion = cardReader.begin();
  console.info("LOG,oled %s 0x%02X", oledAddress != 0 ? "found at" : "not found", oledAddress);
  console.info("LOG,rc522 version 0x%02X%s", rfidVersion,
               hw::CardReader::isChipVersionValid(rfidVersion) ? "" : " (not responding)");
}

void runBootSequence() {
  ui::BootSequence boot(oled, buzzer);
  boot.playSplash();
  publishSelfTest(boot.runSelfTest(SELF_TEST, SELF_TEST_COUNT), SELF_TEST_COUNT);
}

void readNextCompartment(uint32_t now) {
  const bool upper = nextCompartment == thermo::Compartment::Upper;
  hw::UltrasonicSensor& sensor = upper ? ultrasonic : lowerUltrasonic;
  controller.onDistance(nextCompartment, sensor.measureCm(), now);
  nextCompartment = upper ? thermo::Compartment::Lower : thermo::Compartment::Upper;
}

void readSensors(uint32_t now) {
  if (insideTimer.due(now)) controller.onInsideTemperature(insideProbe.readAndRequestNext(), now);
  if (ambientTimer.due(now)) {
    const hw::AmbientSample sample = ambientSensor.read();
    controller.onAmbient(sample.temperatureC, sample.humidityPct);
  }
  if (distanceTimer.due(now) && !controller.state().lidOpen) readNextCompartment(now);
}

void handleCommand(const thermo::Command& command, uint32_t now) {
  switch (command.type) {
    case thermo::CommandType::RunSelfTest:
      runRemoteSelfTest();
      return;
    case thermo::CommandType::Reboot:
      events.publish(thermo::makeEvent(thermo::EventType::RebootRequested, command.source));
      reboot = RebootRequest{now, std::nullopt};
      return;
    default:
      controller.onCommand(command, now);
      return;
  }
}

void serviceReboot(uint32_t now) {
  const uint32_t elapsed = now - reboot->requestedAtMs;
  if (eventQueue.waiting() > 0 || networkStatus.eventInFlight()) {
    reboot->queueEmptySinceMs.reset();
  } else if (!reboot->queueEmptySinceMs) {
    reboot->queueEmptySinceMs = now;
  }
  const bool flushed =
      reboot->queueEmptySinceMs && now - *reboot->queueEmptySinceMs >= config::REBOOT_FLUSH_GRACE_MS;
  if ((elapsed >= config::REBOOT_DELAY_MS && flushed) || elapsed >= config::REBOOT_MAX_WAIT_MS) ESP.restart();
}

void readAccessInputs(uint32_t now) {
  char uid[hw::CARD_UID_SIZE];
  if (cardReader.poll(uid, sizeof(uid))) controller.onCard(uid, now);
  const app::SerialInput input = console.readInput();
  if (input.kind == app::SerialInputKind::Command) {
    handleCommand(thermo::makeCommand(input.command, SERIAL_SOURCE), now);
  } else if (input.kind == app::SerialInputKind::CardUid) {
    controller.onCard(input.text, now);
  }
  thermo::Command command;
  while (commandQueue.tryReceive(command)) handleCommand(command, now);
}

void driveOutputs(uint32_t now) {
  const thermo::ThermoState& state = controller.state();
  fan.set(state.fanOn);
  buzzer.play(sounds.mix(state, now));
  lockServo.setLocked(state.locked, now);
  lockServo.update(now);
  if (displayTimer.due(now)) dashboard.render(state, networkStatus.snapshot(), now);
  if (shareTimer.due(now)) sharedState.store(state);
  if (csvTimer.due(now)) console.printCsv(state);
}

}

void setup() {
  Serial.begin(config::SERIAL_BAUD);
  Serial.setTimeout(SERIAL_READ_TIMEOUT_MS);
  controller.restoreProfile(profileStore.load());
  calibrationStore.apply(settings.occupancy);
  beginHardware();
  runBootSequence();
  insideProbe.begin();
  controller.start(lidSwitch.isOpen(), millis());
  sharedState.store(controller.state());
  network.start(config::NETWORK_TASK_STACK_BYTES, NETWORK_CORE);
  console.printCsvHeader();
}

void loop() {
  const uint32_t now = millis();
  readSensors(now);
  readAccessInputs(now);
  controller.update(lidSwitch.isOpen(), millis());
  driveOutputs(millis());
  profileStore.saveIfChanged(controller.state().profile);
  console.printLogs();
  if (reboot) serviceReboot(millis());
  delay(config::CONTROL_LOOP_DELAY_MS);
}
