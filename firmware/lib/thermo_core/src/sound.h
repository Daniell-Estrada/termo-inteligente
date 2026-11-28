#pragma once

#include <cstddef>
#include <cstdint>

#include "contract.h"

namespace thermo {

struct Note {
  uint16_t hz;
  uint16_t ms;
};

struct Melody {
  const Note* notes;
  size_t count;
};

template <size_t N>
constexpr Melody melodyOf(const Note (&notes)[N]) {
  return Melody{notes, N};
}

class MelodyPlayer {
 public:
  void play(const Melody& melody, uint32_t nowMs);
  void stop() { melody_ = Melody{nullptr, 0}; }
  uint16_t toneAt(uint32_t nowMs);
  bool playing() const { return melody_.notes != nullptr; }

 private:
  Melody melody_{nullptr, 0};
  uint32_t startedAtMs_ = 0;
};

uint16_t alarmPatternHz(AlarmReason reason, uint32_t nowMs);
uint16_t locatePatternHz(uint32_t elapsedMs);
uint16_t doorReminderHz(uint32_t lidOpenForMs, uint32_t remindAfterMs, uint32_t remindEveryMs);

}
