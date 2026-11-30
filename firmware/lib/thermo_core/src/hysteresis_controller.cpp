#include "hysteresis_controller.h"

namespace thermo {

HysteresisController::HysteresisController(const TemperatureSettings& settings) : settings_(settings) {}

float HysteresisController::activeOnThresholdC(std::optional<float> ambientC) const {
  const bool hotAmbient = settings_.hotAmbientCompensation && ambientC && *ambientC > settings_.hotAmbientC;
  return hotAmbient ? settings_.fanOnWhenHotAmbientC : settings_.fanOnC;
}

bool HysteresisController::update(std::optional<float> insideC, std::optional<float> ambientC) {
  if (!insideC) return demand_;
  if (*insideC >= activeOnThresholdC(ambientC)) {
    demand_ = true;
  } else if (*insideC <= settings_.fanOffC) {
    demand_ = false;
  }
  return demand_;
}

}
