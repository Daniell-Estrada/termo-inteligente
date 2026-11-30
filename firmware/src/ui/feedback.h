#pragma once

#include <cstdint>

#include "event_sink.h"
#include "hw/actuators.h"
#include "sound.h"
#include "thermo_controller.h"

namespace ui {

class SoundEffects : public thermo::EventSink {
 public:
  void publish(const thermo::Event& event) override;
  void play(const thermo::Melody& melody);
  uint16_t mix(const thermo::ThermoState& state, uint32_t nowMs);

 private:
  thermo::MelodyPlayer player_;
};

class LockHaptics : public thermo::EventSink {
 public:
  explicit LockHaptics(hw::LockServo& servo) : servo_(servo) {}
  void publish(const thermo::Event& event) override;

 private:
  hw::LockServo& servo_;
};

}
