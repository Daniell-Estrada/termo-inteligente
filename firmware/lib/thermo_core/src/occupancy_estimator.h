#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "settings.h"

namespace thermo {

enum class CapacityChange { None, BecameHigh, BecameNormal };

class OccupancyEstimator {
 public:
  explicit OccupancyEstimator(const OccupancySettings& settings) : settings_(settings) {}

  CapacityChange update(float distanceCm);
  void resetFilter();
  int percent() const { return percent_; }
  std::optional<float> distanceCm() const { return distanceCm_; }
  static int toPercent(float distanceCm, float emptyCm, float fullCm);
  static constexpr size_t MEDIAN_WINDOW = 5;

 private:
  float median(float distanceCm);

  const OccupancySettings& settings_;
  std::optional<float> distanceCm_;
  int percent_ = 0;
  bool high_ = false;
  std::array<float, MEDIAN_WINDOW> window_{};
  size_t windowCount_ = 0;
  size_t windowHead_ = 0;
};

}
