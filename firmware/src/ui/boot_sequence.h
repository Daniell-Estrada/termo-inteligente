#pragma once

#include <cstddef>
#include <cstdint>

#include "hw/actuators.h"
#include "hw/oled_display.h"
#include "sound.h"

namespace ui {

struct SelfTestItem {
  const char* label;
  bool (*probe)();
};

class BootSequence {
 public:
  BootSequence(hw::OledDisplay& display, hw::Buzzer& buzzer) : display_(display), buzzer_(buzzer) {}

  void playSplash();
  int runSelfTest(const SelfTestItem* items, size_t count);

 private:
  void splashFrame(uint32_t elapsedMs);
  void drawSelfTest(const SelfTestItem* items, const int8_t* results, size_t count, size_t current);
  void startMelody(const thermo::Melody& melody);
  void serviceBuzzer();

  hw::OledDisplay& display_;
  hw::Buzzer& buzzer_;
  thermo::MelodyPlayer player_;
};

}
