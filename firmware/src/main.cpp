#include <Arduino.h>

#include "app/periodic.h"
#include "app/serial_console.h"
#include "card_authorizer.h"
#include "config.h"
#include "event_sink.h"
#include "hw/actuators.h"
#include "hw/oled_display.h"
#include "hw/sensors.h"
#include "net/command_sources.h"
#include "net/firebase_client.h"
#include "net/network_service.h"
#include "net/rtos.h"
#include "secrets.h"
#include "thermo_controller.h"
#include "ui/status_screen.h"

namespace {

constexpr size_t EVENT_QUEUE_LENGTH = 20;
constexpr size_t COMMAND_QUEUE_LENGTH = 8;
constexpr size_t LOG_QUEUE_LENGTH = 16;
constexpr uint8_t NETWORK_CORE = 0;
constexpr uint32_t SERIAL_READ_TIMEOUT_MS = 200;
constexpr const char* SERIAL_SOURCE = "Serial";

const thermo::ThermoSettings settings = config::thermoSettings();
const thermo::CardAuthorizer authorizer(secrets::AUTHORIZED_CARDS,
                                        sizeof(secrets::AUTHORIZED_CARDS) / sizeof(secrets::AUTHORIZED_CARDS[0]));

hw::InsideProbe insideProbe(config::pin::INSIDE_PROBE);
hw::AmbientSensor ambientSensor(config::pin::AMBIENT_SENSOR);
hw::UltrasonicSensor ultrasonic(config::pin::ULTRASONIC_TRIG, config::pin::ULTRASONIC_ECHO,
                                config::ULTRASONIC_TIMEOUT_US);
hw::LidSwitch lidSwitch(config::pin::LID_SWITCH, config::LID_OPEN_WHEN_HIGH);
hw::CardReader cardReader(config::pin::RFID_SS, config::pin::RFID_RST, config::pin::RFID_SCK, config::pin::RFID_MISO,
                          config::pin::RFID_MOSI);
hw::LockServo lockServo({config::pin::SERVO, config::SERVO_MIN_US, config::SERVO_MAX_US, config::SERVO_LOCKED_US,
                         config::SERVO_UNLOCKED_US, config::SERVO_TRAVEL_MS, config::SERVO_RELEASE_DELAY_MS,
                         config::SERVO_RELEASE_WHEN_UNLOCKED});
hw::Fan fan(config::pin::FAN);
hw::Buzzer buzzer(config::pin::BUZZER, config::BUZZER_IS_ACTIVE);
hw::OledDisplay oled(config::pin::I2C_SDA, config::pin::I2C_SCL);

net::LogQueue logQueue(LOG_QUEUE_LENGTH);
net::EventQueue eventQueue(EVENT_QUEUE_LENGTH);
net::CommandQueue commandQueue(COMMAND_QUEUE_LENGTH);
net::SharedState sharedState;
net::QueueEventSink networkSink(eventQueue);

app::SerialConsole console(Serial, logQueue);
ui::StatusScreen screen(oled, settings.temperature, config::DISPLAY_MESSAGE_MS);
thermo::EventFanOut<3> events({&console, &screen, &networkSink});
thermo::ThermoController controller(settings, authorizer, events);

net::FirebaseClient firebase(secrets::FIREBASE_URL, secrets::FIREBASE_SECRET, config::HTTP_TIMEOUT_MS, logQueue);
net::TelegramChannel telegram(secrets::TELEGRAM_BOT_TOKEN, secrets::TELEGRAM_CHAT_ID, sharedState, logQueue);
net::AppCommandChannel appCommands(firebase, logQueue);
net::NetworkService network({secrets::WIFI_SSID, secrets::WIFI_PASSWORD},
                            {config::FIREBASE_CURRENT_PERIOD_MS, config::FIREBASE_HISTORY_PERIOD_MS,
                             config::TELEGRAM_POLL_PERIOD_MS, config::APP_COMMAND_POLL_PERIOD_MS,
                             config::WIFI_RETRY_PERIOD_MS, config::NETWORK_TASK_IDLE_MS},
                            sharedState, eventQueue, commandQueue, logQueue, firebase, telegram, appCommands);

app::Periodic insideTimer(config::INSIDE_READ_PERIOD_MS);
app::Periodic ambientTimer(config::AMBIENT_READ_PERIOD_MS);
app::Periodic distanceTimer(config::DISTANCE_READ_PERIOD_MS);
app::Periodic displayTimer(config::DISPLAY_REFRESH_PERIOD_MS);
app::Periodic shareTimer(config::SHARED_STATE_PERIOD_MS);
app::Periodic csvTimer(config::CSV_LOG_PERIOD_MS);

void reportHardware() {
  const uint8_t oledAddress = oled.begin();
  if (oledAddress != 0) {
    console.info("LOG,oled found at 0x%02X", oledAddress);
  } else {
    console.info("LOG,oled not found (check SDA=21, SCL=22, VCC 3.3V)");
  }
  if (!insideProbe.begin()) console.info("LOG,ds18b20 not detected (check DATA on GPIO 4 and 4.7k pull-up)");
  const uint8_t rfidVersion = cardReader.begin();
  if (hw::CardReader::isChipVersionValid(rfidVersion)) {
    console.info("LOG,rc522 detected, version 0x%02X", rfidVersion);
  } else {
    console.info("LOG,rc522 not responding (check SPI wiring and 3.3V)");
  }
}

void readSensors(uint32_t now) {
  if (insideTimer.due(now)) controller.onInsideTemperature(insideProbe.readAndRequestNext());
  if (ambientTimer.due(now)) {
    const hw::AmbientSample sample = ambientSensor.read();
    controller.onAmbient(sample.temperatureC, sample.humidityPct);
  }
  if (distanceTimer.due(now) && !controller.state().lidOpen) controller.onDistance(ultrasonic.measureCm());
}

void readAccessInputs(uint32_t now) {
  char uid[hw::CARD_UID_SIZE];
  if (cardReader.poll(uid, sizeof(uid))) controller.onCard(uid, now);
  const app::SerialInput input = console.readInput();
  if (input.kind == app::SerialInputKind::Silence) {
    controller.onCommand(thermo::makeCommand(thermo::CommandType::Silence, SERIAL_SOURCE), now);
  } else if (input.kind == app::SerialInputKind::CardUid) {
    controller.onCard(input.text, now);
  }
  thermo::Command command;
  while (commandQueue.tryReceive(command)) controller.onCommand(command, now);
}

void driveOutputs(uint32_t now) {
  const thermo::ThermoState& state = controller.state();
  fan.set(state.fanOn);
  buzzer.play(state.buzzerToneHz);
  lockServo.setLocked(state.locked, now);
  lockServo.update(now);
  if (displayTimer.due(now)) screen.render(state, now);
  if (shareTimer.due(now)) sharedState.store(state);
  if (csvTimer.due(now)) console.printCsv(state);
}

}

void setup() {
  Serial.begin(config::SERIAL_BAUD);
  Serial.setTimeout(SERIAL_READ_TIMEOUT_MS);
  lidSwitch.begin();
  ultrasonic.begin();
  fan.begin();
  buzzer.begin();
  lockServo.begin();
  ambientSensor.begin();
  reportHardware();
  screen.showBoot();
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
  console.printLogs();
  delay(config::CONTROL_LOOP_DELAY_MS);
}
