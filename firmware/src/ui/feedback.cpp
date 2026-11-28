#include "feedback.h"

#include <Arduino.h>

#include "melodies.h"

namespace ui {

namespace {

const thermo::Melody* melodyFor(thermo::EventType type) {
  using thermo::EventType;
  switch (type) {
    case EventType::AccessGranted:
      return &melodies::ACCESS_GRANTED;
    case EventType::AccessDenied:
      return &melodies::ACCESS_DENIED;
    case EventType::RemoteUnlock:
      return &melodies::REMOTE_UNLOCK;
    case EventType::Locked:
      return &melodies::LOCKED;
    case EventType::DoorOpened:
      return &melodies::DOOR_OPENED;
    case EventType::SafeRangeReached:
      return &melodies::SAFE_RANGE;
    case EventType::AlarmCleared:
      return &melodies::ALARM_CLEARED;
    case EventType::CapacityHigh:
      return &melodies::CAPACITY_HIGH;
    case EventType::ItemRemoved:
      return &melodies::ITEM_REMOVED;
    case EventType::ItemAdded:
      return &melodies::ITEM_ADDED;
    case EventType::BuzzerSilenced:
      return &melodies::SILENCED;
    case EventType::SensorsCalibrated:
    case EventType::StatsReset:
    case EventType::BuzzerResumed:
      return &melodies::SAFE_RANGE;
    default:
      return nullptr;
  }
}

}

void SoundEffects::publish(const thermo::Event& event) {
  if (const thermo::Melody* melody = melodyFor(event.type)) play(*melody);
}

void SoundEffects::play(const thermo::Melody& melody) { player_.play(melody, millis()); }

uint16_t SoundEffects::mix(const thermo::ThermoState& state, uint32_t nowMs) {
  const uint16_t melodyHz = player_.toneAt(nowMs);
  const bool alarmSounding = state.alarmReason != thermo::AlarmReason::Ok && !state.buzzerSilenced;
  if (alarmSounding) return state.buzzerToneHz;
  return melodyHz != 0 ? melodyHz : state.buzzerToneHz;
}

void LockHaptics::publish(const thermo::Event& event) {
  if (event.type == thermo::EventType::AccessDenied) servo_.nudge(millis());
}

}
