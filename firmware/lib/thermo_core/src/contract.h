#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "profiles.h"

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
  BuzzerResumed,
  SensorsCalibrated,
  FanModeChanged,
  LocateStarted,
  StatsReset,
  RebootRequested,
};

enum class CommandType : uint8_t {
  Unlock,
  Silence,
  UseColdChain,
  UseControlledRoom,
  UseProfile,
  Lock,
  Unsilence,
  Calibrate,
  FanAuto,
  FanOn,
  FanOff,
  Locate,
  RunSelfTest,
  Reboot,
  ResetStats,
};

enum class FanMode : uint8_t { Auto, On, Off };

constexpr size_t EVENT_DETAIL_SIZE = 32;
constexpr size_t COMMAND_SOURCE_SIZE = 24;

struct Event {
  EventType type;
  char detail[EVENT_DETAIL_SIZE];
};

struct Command {
  CommandType type;
  char source[COMMAND_SOURCE_SIZE];
  Profile profile;
};

const char* alarmReasonCode(AlarmReason reason);
const char* eventTypeCode(EventType type);
const char* commandTypeCode(CommandType type);
const char* fanModeCode(FanMode mode);
std::optional<CommandType> parseCommandType(const char* code);

Event makeEvent(EventType type, const char* detail = "");
Command makeCommand(CommandType type, const char* source);
Command makeProfileCommand(const Profile& profile, const char* source);

}
