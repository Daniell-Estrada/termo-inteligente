#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

namespace thermo {

constexpr int SCHEMA_VERSION = 3;

namespace paths {
constexpr char CURRENT[] = "/thermo/current";
constexpr char HISTORY[] = "/thermo/history";
constexpr char EVENTS[] = "/thermo/events";
constexpr char COMMANDS[] = "/thermo/commands";
}

enum class AlarmReason : uint8_t {
  Ok,
  SensorFault,
  TempHigh,
  TempLow,
  DoorForced,
  DoorOpenTooLong,
  AmbientHot,
};

enum class EventType : uint8_t {
  SystemStarted,
  AccessGranted,
  AccessDenied,
  RemoteUnlock,
  BuzzerSilenced,
  DoorOpened,
  DoorForced,
  DoorClosed,
  Locked,
  AlarmRaised,
  AlarmCleared,
  CapacityHigh,
  CapacityNormal,
  SafeRangeReached,
  ItemAdded,
  ItemRemoved,
  SelfTest,
  ProfileChanged,
};

enum class CommandType : uint8_t {
  Unlock,
  Silence,
  UseColdChain,
  UseControlledRoom,
};

constexpr size_t EVENT_DETAIL_SIZE = 32;
constexpr size_t COMMAND_SOURCE_SIZE = 24;

struct Event {
  EventType type;
  char detail[EVENT_DETAIL_SIZE];
};

struct Command {
  CommandType type;
  char source[COMMAND_SOURCE_SIZE];
};

const char* alarmReasonCode(AlarmReason reason);
const char* eventTypeCode(EventType type);
const char* commandTypeCode(CommandType type);
std::optional<CommandType> parseCommandType(const char* code);

Event makeEvent(EventType type, const char* detail = "");
Command makeCommand(CommandType type, const char* source);

}
