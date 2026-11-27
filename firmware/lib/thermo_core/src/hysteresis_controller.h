#pragma once

#include <optional>

#include "settings.h"

namespace thermo {

class HysteresisController {
 public:
  explicit HysteresisController(const TemperatureSettings& settings);

  bool update(std::optional<float> insideC, std::optional<float> ambientC);
  bool demand() const { return demand_; }
  float activeOnThresholdC(std::optional<float> ambientC) const;

 private:
  const TemperatureSettings& settings_;
  bool demand_ = false;
};

}
