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
  }
  return "SYSTEM_STARTED";
}

const char* commandTypeCode(CommandType type) {
  return type == CommandType::Unlock ? "UNLOCK" : "SILENCE";
}

std::optional<CommandType> parseCommandType(const char* code) {
  if (code == nullptr) return std::nullopt;
  if (std::strcmp(code, "UNLOCK") == 0) return CommandType::Unlock;
  if (std::strcmp(code, "SILENCE") == 0) return CommandType::Silence;
  return std::nullopt;
}

Event makeEvent(EventType type, const char* detail) {
  Event event{type, {}};
  copyText(event.detail, sizeof(event.detail), detail);
  return event;
}

Command makeCommand(CommandType type, const char* source) {
  Command command{type, {}};
  copyText(command.source, sizeof(command.source), source);
  return command;
}

}
