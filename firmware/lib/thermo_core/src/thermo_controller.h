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
#include "settings.h"

namespace thermo {

struct ThermoState {
  std::optional<float> insideC;
  bool insideSensorFault;
  std::optional<AmbientReading> ambient;
  std::optional<float> distanceCm;
  int occupancyPct;
  bool lidOpen;
  bool fanOn;
  bool locked;
  AlarmReason alarmReason;
  bool preCooling;
  bool buzzerSilenced;
  uint16_t buzzerToneHz;
  uint32_t unlockRemainingMs;
  char lastUser[COMMAND_SOURCE_SIZE];
  uint32_t uptimeS;
};

class ThermoController {
 public:
  ThermoController(const ThermoSettings& settings, const CardAuthorizer& authorizer, EventSink& events);

  void start(bool lidOpenRaw, uint32_t nowMs);
  void onInsideTemperature(std::optional<float> insideC);
  void onAmbient(std::optional<float> temperatureC, std::optional<float> humidityPct);
  void onDistance(std::optional<float> distanceCm);
  void onCard(const char* uid, uint32_t nowMs);
  void onCommand(const Command& command, uint32_t nowMs);
  void update(bool lidOpenRaw, uint32_t nowMs);

  const ThermoState& state() const { return state_; }

 private:
  void refreshState(uint32_t nowMs);
  void grantAccess(const char* holder, uint32_t nowMs);

  const ThermoSettings& settings_;
  const CardAuthorizer& authorizer_;
  EventSink& events_;
  HysteresisController fan_;
  AlarmManager alarms_;
  LockStateMachine lock_;
  OccupancyEstimator occupancy_;
  AmbientFilter ambient_;
  Debouncer lid_;
  std::optional<float> insideC_;
  bool insideSensorFault_ = false;
  std::optional<uint32_t> cardDeniedAtMs_;
  char lastCardUid_[EVENT_DETAIL_SIZE] = "";
  std::optional<uint32_t> lastCardAtMs_;
  ThermoState state_{};
};

}
