#pragma once

#include <cstdint>

#include "profiles.h"
#include "settings.h"

namespace config {

namespace pin {
constexpr uint8_t INSIDE_PROBE = 4;
constexpr uint8_t AMBIENT_SENSOR = 15;
constexpr uint8_t ULTRASONIC_TRIG = 32;
constexpr uint8_t ULTRASONIC_ECHO = 34;
constexpr uint8_t LOWER_ULTRASONIC_TRIG = 14;
constexpr uint8_t LOWER_ULTRASONIC_ECHO = 35;
constexpr uint8_t LID_SWITCH = 27;
constexpr uint8_t RFID_SS = 5;
constexpr uint8_t RFID_RST = 17;
constexpr uint8_t RFID_SCK = 13;
constexpr uint8_t RFID_MISO = 19;
constexpr uint8_t RFID_MOSI = 23;
constexpr uint8_t SERVO = 18;
constexpr uint8_t FAN = 26;
constexpr uint8_t BUZZER = 25;
constexpr uint8_t I2C_SDA = 21;
constexpr uint8_t I2C_SCL = 22;
}

constexpr uint32_t SERIAL_BAUD = 115200;

constexpr thermo::TemperatureProfile DEFAULT_PROFILE = thermo::TemperatureProfile::ControlledRoom;

constexpr bool LID_OPEN_WHEN_HIGH = true;

constexpr uint16_t SERVO_MIN_US = 500;
constexpr uint16_t SERVO_MAX_US = 2500;
constexpr uint16_t SERVO_LOCKED_US = 2167;
constexpr uint16_t SERVO_UNLOCKED_US = 500;
constexpr uint32_t SERVO_TRAVEL_MS = 300;
constexpr uint32_t SERVO_RELEASE_DELAY_MS = 50;
constexpr bool SERVO_RELEASE_WHEN_UNLOCKED = true;
constexpr uint16_t SERVO_NUDGE_US = 56;
constexpr uint32_t SERVO_NUDGE_STEP_MS = 110;

constexpr float EMPTY_BOX_DISTANCE_CM = 11.1f;
constexpr float FULL_BOX_DISTANCE_CM = 4.0f;
constexpr float LOWER_EMPTY_DISTANCE_CM = 14.7f;
constexpr float LOWER_FULL_DISTANCE_CM = 4.0f;
constexpr uint32_t ULTRASONIC_TIMEOUT_US = 30000;

constexpr uint32_t INSIDE_READ_PERIOD_MS = 1000;
constexpr uint32_t AMBIENT_READ_PERIOD_MS = 2000;
constexpr uint32_t DISTANCE_READ_PERIOD_MS = 500;
constexpr uint32_t CSV_LOG_PERIOD_MS = 2000;
constexpr uint32_t DISPLAY_REFRESH_PERIOD_MS = 100;
constexpr uint32_t DISPLAY_OVERLAY_MS = 2500;
constexpr uint32_t DISPLAY_PAGE_MS = 4000;
constexpr uint32_t BOOT_FAN_PULSE_MS = 600;
constexpr uint32_t SHARED_STATE_PERIOD_MS = 500;
constexpr uint32_t CONTROL_LOOP_DELAY_MS = 20;
constexpr uint32_t REBOOT_DELAY_MS = 4000;
constexpr uint32_t REBOOT_FLUSH_GRACE_MS = 500;
constexpr uint32_t REBOOT_MAX_WAIT_MS = 20000;

constexpr uint32_t FIREBASE_CURRENT_PERIOD_MS = 5000;
constexpr uint32_t FIREBASE_HISTORY_PERIOD_MS = 30000;
constexpr uint32_t TELEGRAM_POLL_PERIOD_MS = 3000;
constexpr uint32_t APP_COMMAND_POLL_PERIOD_MS = 3000;
constexpr uint32_t COMMAND_MAX_AGE_MS = 60000;
constexpr uint32_t WIFI_RESTART_AFTER_MS = 60000;
constexpr uint16_t HTTP_TIMEOUT_MS = 5000;
constexpr uint32_t NETWORK_TASK_STACK_BYTES = 16384;
constexpr uint32_t NETWORK_TASK_IDLE_MS = 50;

inline thermo::ThermoSettings thermoSettings() {
  thermo::ThermoSettings settings{};
  settings.occupancy.upper = {EMPTY_BOX_DISTANCE_CM, FULL_BOX_DISTANCE_CM};
  settings.occupancy.lower = {LOWER_EMPTY_DISTANCE_CM, LOWER_FULL_DISTANCE_CM};
  return settings;
}

}
