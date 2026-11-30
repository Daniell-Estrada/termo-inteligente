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
  uint32_t doorReminderAfterMs = 30000;
  uint32_t doorReminderEveryMs = 10000;
  float temperatureHysteresisC = 0.5f;
  float ambientHotC = 35.0f;
  float ambientHotClearC = 33.0f;
};

struct AccessSettings {
  uint32_t unlockWindowMs = 10000;
  uint32_t lidDebounceMs = 80;
  uint32_t repeatedCardIgnoreMs = 1500;
};

enum class Compartment { Upper, Lower };

constexpr const char* compartmentCode(Compartment compartment) {
  return compartment == Compartment::Upper ? "UPPER" : "LOWER";
}

struct CompartmentGeometry {
  float emptyDistanceCm;
  float fullDistanceCm;
};

struct OccupancySettings {
  CompartmentGeometry upper;
  CompartmentGeometry lower;
  int highPercent = 90;
  int normalPercent = 80;
  int itemChangeMinPercent = 10;
  float noiseMarginCm = 1.5f;
  float calibrationMaxCm = 40.0f;
  float calibrationMinGapCm = 2.0f;
  uint32_t itemSettleMs = 2000;
};

struct ControlSettings {
  uint32_t manualFanMs = 1800000;
  uint32_t locateMs = 10000;
};

struct ThermoSettings {
  TemperatureSettings temperature;
  AlarmSettings alarm;
  AccessSettings access;
  OccupancySettings occupancy;
  ControlSettings control;
};

}
