#pragma once

#include <cstdint>

namespace thermo {

struct TemperatureSettings {
  float safeMinC = 2.0f;
  float safeMaxC = 8.0f;
  float fanOnC = 6.0f;
  float fanOffC = 4.0f;
  bool hotAmbientCompensation = true;
  float hotAmbientC = 28.0f;
  float fanOnWhenHotAmbientC = 5.5f;
};

struct AlarmSettings {
  uint32_t confirmMs = 3000;
  uint32_t silenceMs = 300000;
  uint32_t preCoolingMaxMs = 3600000;
  uint32_t doorOpenMaxMs = 60000;
  uint32_t beepHalfPeriodMs = 500;
  uint16_t alarmToneHz = 2000;
  uint16_t deniedToneHz = 400;
  uint32_t deniedToneMs = 600;
};

struct AccessSettings {
  uint32_t unlockWindowMs = 10000;
  uint32_t lidDebounceMs = 80;
  uint32_t repeatedCardIgnoreMs = 1500;
};

struct OccupancySettings {
  float emptyDistanceCm;
  float fullDistanceCm;
  int highPercent = 90;
  int normalPercent = 80;
};

struct ThermoSettings {
  TemperatureSettings temperature;
  AlarmSettings alarm;
  AccessSettings access;
  OccupancySettings occupancy;
};

}
