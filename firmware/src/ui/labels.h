#pragma once

#include <cstring>

#include "contract.h"
#include "profiles.h"
#include "strings_es.h"

namespace ui {

inline const char* alarmLabel(thermo::AlarmReason reason) {
  switch (reason) {
    case thermo::AlarmReason::Ok:
      return es::alarm::OK;
    case thermo::AlarmReason::SensorFault:
      return es::alarm::SENSOR_FAULT;
    case thermo::AlarmReason::TempHigh:
      return es::alarm::TEMP_HIGH;
    case thermo::AlarmReason::TempLow:
      return es::alarm::TEMP_LOW;
    case thermo::AlarmReason::DoorForced:
      return es::alarm::DOOR_FORCED;
    case thermo::AlarmReason::DoorOpenTooLong:
      return es::alarm::DOOR_OPEN_TOO_LONG;
    case thermo::AlarmReason::AmbientHot:
      return es::alarm::AMBIENT_HOT;
  }
  return es::alarm::OK;
}

inline const char* alarmSentence(thermo::AlarmReason reason) {
  switch (reason) {
    case thermo::AlarmReason::SensorFault:
      return es::telegram::ALARM_SENSOR_FAULT;
    case thermo::AlarmReason::TempHigh:
      return es::telegram::ALARM_TEMP_HIGH;
    case thermo::AlarmReason::TempLow:
      return es::telegram::ALARM_TEMP_LOW;
    case thermo::AlarmReason::DoorForced:
      return es::telegram::ALARM_DOOR_FORCED;
    case thermo::AlarmReason::DoorOpenTooLong:
      return es::telegram::ALARM_DOOR_OPEN_TOO_LONG;
    case thermo::AlarmReason::AmbientHot:
      return es::telegram::ALARM_AMBIENT_HOT;
    case thermo::AlarmReason::Ok:
      break;
  }
  return es::alarm::OK;
}

inline const char* alarmSentenceFromCode(const char* code) {
  using thermo::AlarmReason;
  for (AlarmReason reason : {AlarmReason::SensorFault, AlarmReason::TempHigh, AlarmReason::TempLow,
                             AlarmReason::DoorForced, AlarmReason::DoorOpenTooLong, AlarmReason::AmbientHot}) {
    if (std::strcmp(thermo::alarmReasonCode(reason), code) == 0) return alarmSentence(reason);
  }
  return code;
}

inline const char* profileLabel(thermo::TemperatureProfile profile) {
  return profile == thermo::TemperatureProfile::ColdChain ? es::oled::PROFILE_COLD_CHAIN
                                                           : es::oled::PROFILE_CONTROLLED_ROOM;
}

inline const char* profileTelegramLabel(thermo::TemperatureProfile profile) {
  return profile == thermo::TemperatureProfile::ColdChain ? es::telegram::PROFILE_COLD_CHAIN
                                                           : es::telegram::PROFILE_CONTROLLED_ROOM;
}

inline const char* alarmLabelFromCode(const char* code) {
  using thermo::AlarmReason;
  for (AlarmReason reason : {AlarmReason::Ok, AlarmReason::SensorFault, AlarmReason::TempHigh, AlarmReason::TempLow,
                             AlarmReason::DoorForced, AlarmReason::DoorOpenTooLong, AlarmReason::AmbientHot}) {
    if (std::strcmp(thermo::alarmReasonCode(reason), code) == 0) return alarmLabel(reason);
  }
  return code;
}

}
