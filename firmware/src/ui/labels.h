#pragma once

#include <cstring>

#include "contract.h"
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
  }
  return es::alarm::OK;
}

inline const char* alarmLabelFromCode(const char* code) {
  using thermo::AlarmReason;
  for (AlarmReason reason : {AlarmReason::Ok, AlarmReason::SensorFault, AlarmReason::TempHigh, AlarmReason::TempLow,
                             AlarmReason::DoorForced, AlarmReason::DoorOpenTooLong}) {
    if (std::strcmp(thermo::alarmReasonCode(reason), code) == 0) return alarmLabel(reason);
  }
  return code;
}

}
