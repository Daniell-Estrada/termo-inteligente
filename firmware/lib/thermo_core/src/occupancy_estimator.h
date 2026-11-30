#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "settings.h"

namespace thermo {

enum class CapacityChange { None, BecameHigh, BecameNormal };

class OccupancyEstimator {
 public:
  OccupancyEstimator(const OccupancySettings& settings, Compartment compartment)
      : settings_(settings), compartment_(compartment) {}

  void update(float distanceCm);
  void refresh();
  void resetFilter();
  std::optional<int> percent() const { return percent_; }
  std::optional<float> distanceCm() const { return distanceCm_; }
  bool windowFull() const { return windowCount_ == MEDIAN_WINDOW; }
  static int toPercent(float distanceCm, float emptyCm, float fullCm);
  static constexpr size_t MEDIAN_WINDOW = 5;

 private:
  float median(float distanceCm);
  const CompartmentGeometry& geometry() const;

  const OccupancySettings& settings_;
  Compartment compartment_;
  std::optional<float> distanceCm_;
  std::optional<int> percent_;
  std::array<float, MEDIAN_WINDOW> window_{};
  size_t windowCount_ = 0;
  size_t windowHead_ = 0;
};

class CapacityMonitor {
 public:
  explicit CapacityMonitor(const OccupancySettings& settings) : settings_(settings) {}

  CapacityChange update(int percent);

 private:
  const OccupancySettings& settings_;
  bool high_ = false;
};

}
