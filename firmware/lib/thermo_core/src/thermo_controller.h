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
  std::optional<float> lowerDistanceCm;
  std::optional<int> upperOccupancyPct;
  std::optional<int> lowerOccupancyPct;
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
  Profile profile;
  FanMode fanMode;
  bool locating;
  float safeMinC;
  float safeMaxC;
};

class ThermoController {
 public:
  ThermoController(ThermoSettings& settings, const Profile& profile, const CardAuthorizer& authorizer,
                   EventSink& events);

  void start(bool lidOpenRaw, uint32_t nowMs);
  void useProfile(const Profile& profile, const char* source, uint32_t nowMs);
  void restoreProfile(const Profile& profile);
  void onInsideTemperature(std::optional<float> insideC, uint32_t nowMs);
  void onAmbient(std::optional<float> temperatureC, std::optional<float> humidityPct);
  void onDistance(Compartment compartment, std::optional<float> distanceCm, uint32_t nowMs);
  void onCard(const char* uid, uint32_t nowMs);
  void onCommand(const Command& command, uint32_t nowMs);
  void update(bool lidOpenRaw, uint32_t nowMs);

  const ThermoState& state() const { return state_; }
  const TemperatureStats& temperatureStats() const { return stats_; }

 private:
  void refreshState(uint32_t nowMs);
  void trackLidTransitions(uint32_t nowMs);
  void reportItemChange(Compartment compartment, int previousPct, int currentPct);
  int overallOccupancyPct() const;
  void setFanMode(FanMode mode, const char* source, uint32_t nowMs);
  void calibrate(const char* source);

  struct CompartmentTracker {
    OccupancyEstimator estimator;
    std::optional<int> beforeOpenPct;
    bool settlePending = false;
    std::optional<int> stablePct;
  };
  CompartmentTracker& tracker(Compartment compartment);
  void formatCalibration(const CompartmentTracker& compartment, bool updated, char* buffer, size_t capacity) const;
  bool calibrateCompartment(CompartmentTracker& compartment, CompartmentGeometry& geometry);
  uint16_t soundAt(uint32_t nowMs) const;

  ThermoSettings& settings_;
  Profile profile_;
  FanMode fanMode_ = FanMode::Auto;
  uint32_t fanModeAtMs_ = 0;
  std::optional<uint32_t> locateStartedAtMs_;
  const CardAuthorizer& authorizer_;
  EventSink& events_;
  HysteresisController fan_;
  AlarmManager alarms_;
  LockStateMachine lock_;
  CompartmentTracker upper_;
  CompartmentTracker lower_;
  CapacityMonitor capacity_;
  AmbientFilter ambient_;
  Debouncer lid_;
  TemperatureStats stats_;
  std::optional<float> insideC_;
  bool insideSensorFault_ = false;
  bool wasLidOpen_ = false;
  std::optional<uint32_t> lidClosedAtMs_;
  char openedBy_[COMMAND_SOURCE_SIZE] = "";
  char lastCardUid_[EVENT_DETAIL_SIZE] = "";
  std::optional<uint32_t> lastCardAtMs_;
  ThermoState state_{};
};

}
