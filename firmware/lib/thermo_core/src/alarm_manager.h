#pragma once

#include <cstdint>
#include <optional>

#include "contract.h"
#include "event_sink.h"
#include "settings.h"

namespace thermo {

struct AlarmInputs {
  std::optional<float> insideC;
  bool insideSensorFault;
  bool lidOpen;
  bool openedWithoutPermission;
  uint32_t lidOpenForMs;
  std::optional<float> ambientC;
};

class AlarmManager {
 public:
  AlarmManager(const TemperatureSettings& temperature, const AlarmSettings& settings, EventSink& events);

  AlarmReason update(const AlarmInputs& inputs, uint32_t nowMs);
  void silence(uint32_t nowMs);
  void unsilence() { hasSilence_ = false; }
  void restartPreCooling(uint32_t nowMs);

  AlarmReason reason() const { return reason_; }
  bool active() const { return reason_ != AlarmReason::Ok; }
  bool preCooling() const { return preCooling_; }
  bool silenced(uint32_t nowMs) const;

 private:
  AlarmReason evaluate(const AlarmInputs& inputs) const;
  void latchTemperature(const AlarmInputs& inputs);
  void confirmTransition(uint32_t nowMs);

  const TemperatureSettings& temperature_;
  const AlarmSettings& settings_;
  EventSink& events_;
  AlarmReason reason_ = AlarmReason::Ok;
  AlarmReason candidate_ = AlarmReason::Ok;
  AlarmReason notified_ = AlarmReason::Ok;
  uint32_t candidateSinceMs_ = 0;
  bool reachedSafeRange_ = false;
  bool ambientHot_ = false;
  bool tempHigh_ = false;
  bool tempLow_ = false;
  uint32_t preCoolingStartedAtMs_ = 0;
  bool preCooling_ = true;
  bool hasSilence_ = false;
  uint32_t silencedUntilMs_ = 0;
};

}
