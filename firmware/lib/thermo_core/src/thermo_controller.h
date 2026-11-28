#pragma once

#include <cstdint>
#include <optional>

#include "alarm_manager.h"
#include "ambient_filter.h"
#include "card_authorizer.h"
#include "contract.h"
#include "debouncer.h"
#include "event_sink.h"
#include "hysteresis_controller.h"
#include "lock_state_machine.h"
#include "occupancy_estimator.h"
#include "profiles.h"
#include "settings.h"
#include "temperature_stats.h"

namespace thermo {

struct ThermoState {
  std::optional<float> insideC;
  bool insideSensorFault;
  std::optional<AmbientReading> ambient;
  std::optional<float> dewPointC;
  std::optional<float> distanceCm;
  int occupancyPct;
  bool lidOpen;
  uint32_t lidOpenForMs;
  bool fanOn;
  bool locked;
  AlarmReason alarmReason;
  bool preCooling;
  bool buzzerSilenced;
  uint16_t buzzerToneHz;
  uint32_t unlockRemainingMs;
  char lastUser[COMMAND_SOURCE_SIZE];
  uint32_t uptimeS;
  TemperatureSummary temperature;
  TemperatureProfile profile;
  float safeMinC;
  float safeMaxC;
};

class ThermoController {
 public:
  ThermoController(ThermoSettings& settings, TemperatureProfile profile, const CardAuthorizer& authorizer,
                   EventSink& events);

  void start(bool lidOpenRaw, uint32_t nowMs);
  void useProfile(TemperatureProfile profile, const char* source, uint32_t nowMs);
  void restoreProfile(TemperatureProfile profile);
  void onInsideTemperature(std::optional<float> insideC, uint32_t nowMs);
  void onAmbient(std::optional<float> temperatureC, std::optional<float> humidityPct);
  void onDistance(std::optional<float> distanceCm, uint32_t nowMs);
  void onCard(const char* uid, uint32_t nowMs);
  void onCommand(const Command& command, uint32_t nowMs);
  void update(bool lidOpenRaw, uint32_t nowMs);

  const ThermoState& state() const { return state_; }
  const TemperatureStats& temperatureStats() const { return stats_; }

 private:
  void refreshState(uint32_t nowMs);
  void trackLidTransitions(uint32_t nowMs);
  void reportItemChange(int previousPct, int currentPct);
  uint16_t soundAt(uint32_t nowMs) const;

  ThermoSettings& settings_;
  TemperatureProfile profile_;
  const CardAuthorizer& authorizer_;
  EventSink& events_;
  HysteresisController fan_;
  AlarmManager alarms_;
  LockStateMachine lock_;
  OccupancyEstimator occupancy_;
  AmbientFilter ambient_;
  Debouncer lid_;
  TemperatureStats stats_;
  std::optional<float> insideC_;
  bool insideSensorFault_ = false;
  bool wasLidOpen_ = false;
  std::optional<int> occupancyBeforeOpenPct_;
  std::optional<uint32_t> lidClosedAtMs_;
  char openedBy_[COMMAND_SOURCE_SIZE] = "";
  char lastCardUid_[EVENT_DETAIL_SIZE] = "";
  std::optional<uint32_t> lastCardAtMs_;
  ThermoState state_{};
};

}
