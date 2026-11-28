#include "contract.h"

#include <cstring>

#include "text.h"

namespace thermo {

const char* alarmReasonCode(AlarmReason reason) {
  switch (reason) {
    case AlarmReason::Ok:
      return "OK";
    case AlarmReason::SensorFault:
      return "SENSOR_FAULT";
    case AlarmReason::TempHigh:
      return "TEMP_HIGH";
    case AlarmReason::TempLow:
      return "TEMP_LOW";
    case AlarmReason::DoorForced:
      return "DOOR_FORCED";
    case AlarmReason::DoorOpenTooLong:
      return "DOOR_OPEN_TOO_LONG";
    case AlarmReason::AmbientHot:
      return "AMBIENT_HOT";
  }
  return "OK";
}

const char* eventTypeCode(EventType type) {
  switch (type) {
    case EventType::SystemStarted:
      return "SYSTEM_STARTED";
    case EventType::AccessGranted:
      return "ACCESS_GRANTED";
    case EventType::AccessDenied:
      return "ACCESS_DENIED";
    case EventType::RemoteUnlock:
      return "REMOTE_UNLOCK";
    case EventType::BuzzerSilenced:
      return "BUZZER_SILENCED";
    case EventType::DoorOpened:
      return "DOOR_OPENED";
    case EventType::DoorForced:
      return "DOOR_FORCED";
    case EventType::DoorClosed:
      return "DOOR_CLOSED";
    case EventType::Locked:
      return "LOCKED";
    case EventType::AlarmRaised:
      return "ALARM_RAISED";
    case EventType::AlarmCleared:
      return "ALARM_CLEARED";
    case EventType::CapacityHigh:
      return "CAPACITY_HIGH";
    case EventType::CapacityNormal:
      return "CAPACITY_NORMAL";
    case EventType::SafeRangeReached:
      return "SAFE_RANGE_REACHED";
    case EventType::ItemAdded:
      return "ITEM_ADDED";
    case EventType::ItemRemoved:
      return "ITEM_REMOVED";
    case EventType::SelfTest:
      return "SELF_TEST";
    case EventType::ProfileChanged:
      return "PROFILE_CHANGED";
    case EventType::BuzzerResumed:
      return "BUZZER_RESUMED";
    case EventType::SensorsCalibrated:
      return "SENSORS_CALIBRATED";
    case EventType::FanModeChanged:
      return "FAN_MODE_CHANGED";
    case EventType::LocateStarted:
      return "LOCATE_STARTED";
    case EventType::StatsReset:
      return "STATS_RESET";
    case EventType::RebootRequested:
      return "REBOOT_REQUESTED";
  }
  return "SYSTEM_STARTED";
}

namespace {
struct CommandCode {
  CommandType type;
  const char* code;
};

constexpr CommandCode COMMAND_CODES[] = {
    {CommandType::Unlock, "UNLOCK"},
    {CommandType::Silence, "SILENCE"},
    {CommandType::UseColdChain, "USE_COLD_CHAIN"},
    {CommandType::UseControlledRoom, "USE_CONTROLLED_ROOM"},
    {CommandType::UseProfile, "USE_PROFILE"},
    {CommandType::Lock, "LOCK"},
    {CommandType::Unsilence, "UNSILENCE"},
    {CommandType::Calibrate, "CALIBRATE"},
    {CommandType::FanAuto, "FAN_AUTO"},
    {CommandType::FanOn, "FAN_ON"},
    {CommandType::FanOff, "FAN_OFF"},
    {CommandType::Locate, "LOCATE"},
    {CommandType::RunSelfTest, "SELF_TEST"},
    {CommandType::Reboot, "REBOOT"},
    {CommandType::ResetStats, "RESET_STATS"},
};
}

const char* commandTypeCode(CommandType type) {
  for (const CommandCode& entry : COMMAND_CODES) {
    if (entry.type == type) return entry.code;
  }
  return "UNLOCK";
}

std::optional<CommandType> parseCommandType(const char* code) {
  if (code == nullptr) return std::nullopt;
  for (const CommandCode& entry : COMMAND_CODES) {
    if (std::strcmp(code, entry.code) == 0) return entry.type;
  }
  return std::nullopt;
}

Event makeEvent(EventType type, const char* detail) {
  Event event{type, {}};
  copyText(event.detail, sizeof(event.detail), detail);
  return event;
}

Command makeCommand(CommandType type, const char* source) {
  Command command{type, {}, {}};
  copyText(command.source, sizeof(command.source), source);
  return command;
}

Command makeProfileCommand(const Profile& profile, const char* source) {
  Command command = makeCommand(CommandType::UseProfile, source);
  command.profile = profile;
  return command;
}

const char* fanModeCode(FanMode mode) {
  switch (mode) {
    case FanMode::On:
      return "ON";
    case FanMode::Off:
      return "OFF";
    case FanMode::Auto:
      break;
  }
  return "AUTO";
}

}
