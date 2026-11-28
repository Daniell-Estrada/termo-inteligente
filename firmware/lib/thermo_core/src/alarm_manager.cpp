#include "alarm_manager.h"

namespace thermo {

AlarmManager::AlarmManager(const TemperatureSettings& temperature, const AlarmSettings& settings, EventSink& events)
    : temperature_(temperature), settings_(settings), events_(events) {}

AlarmReason AlarmManager::evaluate(const AlarmInputs& inputs) const {
  if (inputs.openedWithoutPermission) return AlarmReason::DoorForced;
  if (inputs.lidOpen && inputs.lidOpenForMs > settings_.doorOpenMaxMs) return AlarmReason::DoorOpenTooLong;
  if (inputs.insideSensorFault) return AlarmReason::SensorFault;
  if (!inputs.insideC) return ambientHot_ ? AlarmReason::AmbientHot : AlarmReason::Ok;
  if (*inputs.insideC > temperature_.safeMaxC && !preCooling_) return AlarmReason::TempHigh;
  if (*inputs.insideC < temperature_.safeMinC) return AlarmReason::TempLow;
  if (ambientHot_) return AlarmReason::AmbientHot;
  return AlarmReason::Ok;
}

AlarmReason AlarmManager::update(const AlarmInputs& inputs, uint32_t nowMs) {
  const bool insideInRange = !inputs.insideSensorFault && inputs.insideC && *inputs.insideC >= temperature_.safeMinC &&
                             *inputs.insideC <= temperature_.safeMaxC;
  if (insideInRange && !reachedSafeRange_) {
    reachedSafeRange_ = true;
    events_.publish(makeEvent(EventType::SafeRangeReached));
  }
  preCooling_ = !reachedSafeRange_ && nowMs - preCoolingStartedAtMs_ < settings_.preCoolingMaxMs;
  if (inputs.ambientC) {
    if (*inputs.ambientC > settings_.ambientHotC) ambientHot_ = true;
    if (*inputs.ambientC < settings_.ambientHotClearC) ambientHot_ = false;
  }
  reason_ = evaluate(inputs);
  confirmTransition(nowMs);
  return reason_;
}

void AlarmManager::confirmTransition(uint32_t nowMs) {
  if (reason_ != candidate_) {
    candidate_ = reason_;
    candidateSinceMs_ = nowMs;
  }
  if (candidate_ == notified_ || nowMs - candidateSinceMs_ <= settings_.confirmMs) return;
  const AlarmReason previous = notified_;
  notified_ = candidate_;
  if (notified_ == AlarmReason::Ok) {
    events_.publish(makeEvent(EventType::AlarmCleared, alarmReasonCode(previous)));
  } else {
    events_.publish(makeEvent(EventType::AlarmRaised, alarmReasonCode(notified_)));
  }
}

void AlarmManager::restartPreCooling(uint32_t nowMs) {
  reachedSafeRange_ = false;
  preCooling_ = true;
  preCoolingStartedAtMs_ = nowMs;
}

void AlarmManager::silence(uint32_t nowMs) {
  hasSilence_ = true;
  silencedUntilMs_ = nowMs + settings_.silenceMs;
}

bool AlarmManager::silenced(uint32_t nowMs) const {
  return hasSilence_ && static_cast<int32_t>(silencedUntilMs_ - nowMs) > 0;
}

}
