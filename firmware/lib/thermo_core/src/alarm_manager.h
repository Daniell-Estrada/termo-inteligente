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
};

class AlarmManager {
 public:
  AlarmManager(const TemperatureSettings& temperature, const AlarmSettings& settings, EventSink& events);

  AlarmReason update(const AlarmInputs& inputs, uint32_t nowMs);
  void silence(uint32_t nowMs);

  AlarmReason reason() const { return reason_; }
  bool active() const { return reason_ != AlarmReason::Ok; }
  bool preCooling() const { return preCooling_; }
  bool silenced(uint32_t nowMs) const;

 private:
  AlarmReason evaluate(const AlarmInputs& inputs) const;
  void confirmTransition(uint32_t nowMs);

  const TemperatureSettings& temperature_;
  const AlarmSettings& settings_;
  EventSink& events_;
  AlarmReason reason_ = AlarmReason::Ok;
  AlarmReason candidate_ = AlarmReason::Ok;
  AlarmReason notified_ = AlarmReason::Ok;
  uint32_t candidateSinceMs_ = 0;
  bool reachedSafeRange_ = false;
  bool preCooling_ = true;
  bool hasSilence_ = false;
  uint32_t silencedUntilMs_ = 0;
};

uint16_t buzzerToneHz(bool alarmActive, bool silenced, std::optional<uint32_t> msSinceCardDenied, uint32_t nowMs,
                      const AlarmSettings& settings);

}
