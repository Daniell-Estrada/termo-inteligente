#pragma once

#include <optional>

#include "settings.h"

namespace thermo {

enum class CapacityChange { None, BecameHigh, BecameNormal };

class OccupancyEstimator {
 public:
  explicit OccupancyEstimator(const OccupancySettings& settings) : settings_(settings) {}

  CapacityChange update(float distanceCm);
  int percent() const { return percent_; }
  std::optional<float> distanceCm() const { return distanceCm_; }
  static int toPercent(float distanceCm, float emptyCm, float fullCm);

 private:
  const OccupancySettings& settings_;
  std::optional<float> distanceCm_;
  int percent_ = 0;
  bool high_ = false;
};

}
