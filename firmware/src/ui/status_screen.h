#pragma once

#include <cstdint>

#include "event_sink.h"
#include "hw/oled_display.h"
#include "settings.h"
#include "thermo_controller.h"

namespace ui {

class StatusScreen : public thermo::EventSink {
 public:
  StatusScreen(hw::OledDisplay& display, const thermo::TemperatureSettings& temperature, uint32_t messageMs);

  void showBoot();
  void publish(const thermo::Event& event) override;
  void render(const thermo::ThermoState& state, uint32_t nowMs);

 private:
  void showMessage(const char* line1, const char* line2);

  hw::OledDisplay& display_;
  const thermo::TemperatureSettings& temperature_;
  uint32_t messageMs_;
  bool messagePending_ = false;
  bool messageVisible_ = false;
  uint32_t messageShownAtMs_ = 0;
  char messageLine1_[22] = "";
  char messageLine2_[22] = "";
};

}
