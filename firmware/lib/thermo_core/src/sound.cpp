#include "sound.h"

namespace thermo {

namespace {

constexpr uint16_t SIREN_LOW_HZ = 1400;
constexpr uint16_t SIREN_HIGH_HZ = 2600;
constexpr uint32_t SIREN_STEP_MS = 250;
constexpr uint16_t HIGH_TEMP_HZ = 2400;
constexpr uint16_t LOW_TEMP_HZ = 900;
constexpr uint16_t DOOR_OPEN_HZ = 2000;
constexpr uint16_t SENSOR_FAULT_HZ = 1800;
constexpr uint16_t AMBIENT_HOT_LOW_HZ = 1200;
constexpr uint16_t AMBIENT_HOT_HIGH_HZ = 1700;
constexpr uint16_t REMINDER_HZ = 3000;
constexpr uint32_t REMINDER_CHIRP_MS = 60;

bool within(uint32_t phase, uint32_t fromMs, uint32_t toMs) { return phase >= fromMs && phase < toMs; }

}

void MelodyPlayer::play(const Melody& melody, uint32_t nowMs) {
  melody_ = melody;
  startedAtMs_ = nowMs;
}

uint16_t MelodyPlayer::toneAt(uint32_t nowMs) {
  if (!playing()) return 0;
  uint32_t elapsed = nowMs - startedAtMs_;
  for (size_t i = 0; i < melody_.count; ++i) {
    if (elapsed < melody_.notes[i].ms) return melody_.notes[i].hz;
    elapsed -= melody_.notes[i].ms;
  }
  stop();
  return 0;
}

uint16_t alarmPatternHz(AlarmReason reason, uint32_t nowMs) {
  switch (reason) {
    case AlarmReason::Ok:
      return 0;
    case AlarmReason::DoorForced:
      return (nowMs / SIREN_STEP_MS) % 2 == 0 ? SIREN_LOW_HZ : SIREN_HIGH_HZ;
    case AlarmReason::TempHigh: {
      const uint32_t phase = nowMs % 1000;
      return within(phase, 0, 120) || within(phase, 200, 320) ? HIGH_TEMP_HZ : 0;
    }
    case AlarmReason::TempLow:
      return within(nowMs % 2000, 0, 500) ? LOW_TEMP_HZ : 0;
    case AlarmReason::DoorOpenTooLong:
      return within(nowMs % 1500, 0, 150) ? DOOR_OPEN_HZ : 0;
    case AlarmReason::AmbientHot: {
      const uint32_t phase = nowMs % 3000;
      if (within(phase, 0, 150)) return AMBIENT_HOT_LOW_HZ;
      if (within(phase, 150, 300)) return AMBIENT_HOT_HIGH_HZ;
      return 0;
    }
    case AlarmReason::SensorFault: {
      const uint32_t phase = nowMs % 2000;
      return within(phase, 0, 100) || within(phase, 200, 300) || within(phase, 400, 500) ? SENSOR_FAULT_HZ : 0;
    }
  }
  return 0;
}

uint16_t doorReminderHz(uint32_t lidOpenForMs, uint32_t remindAfterMs, uint32_t remindEveryMs) {
  if (lidOpenForMs < remindAfterMs || remindEveryMs == 0) return 0;
  return (lidOpenForMs - remindAfterMs) % remindEveryMs < REMINDER_CHIRP_MS ? REMINDER_HZ : 0;
}

uint16_t locatePatternHz(uint32_t elapsedMs) {
  constexpr uint32_t PERIOD_MS = 600;
  constexpr uint32_t BEEP_MS = 150;
  constexpr uint16_t HIGH_HZ = 2637;
  constexpr uint16_t LOW_HZ = 1976;
  const uint32_t phase = elapsedMs % PERIOD_MS;
  if (phase < BEEP_MS) return HIGH_HZ;
  if (phase >= BEEP_MS * 2 && phase < BEEP_MS * 3) return LOW_HZ;
  return 0;
}

}
