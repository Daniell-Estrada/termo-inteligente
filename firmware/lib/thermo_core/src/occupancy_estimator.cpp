#include "occupancy_estimator.h"

#include <algorithm>

namespace thermo {

int OccupancyEstimator::toPercent(float distanceCm, float emptyCm, float fullCm) {
  if (emptyCm <= fullCm) return 0;
  const float clamped = std::clamp(distanceCm, fullCm, emptyCm);
  return static_cast<int>((emptyCm - clamped) * 100.0f / (emptyCm - fullCm));
}

void OccupancyEstimator::resetFilter() {
  windowCount_ = 0;
  windowHead_ = 0;
}

float OccupancyEstimator::median(float distanceCm) {
  window_[windowHead_] = distanceCm;
  windowHead_ = (windowHead_ + 1) % MEDIAN_WINDOW;
  windowCount_ = std::min(windowCount_ + 1, MEDIAN_WINDOW);
  std::array<float, MEDIAN_WINDOW> sorted = window_;
  std::sort(sorted.begin(), sorted.begin() + windowCount_);
  return sorted[windowCount_ / 2];
}

CapacityChange OccupancyEstimator::update(float distanceCm) {
  const float filtered = median(distanceCm);
  distanceCm_ = filtered;
  percent_ = toPercent(filtered, settings_.emptyDistanceCm - settings_.noiseMarginCm, settings_.fullDistanceCm);
  if (!high_ && percent_ >= settings_.highPercent) {
    high_ = true;
    return CapacityChange::BecameHigh;
  }
  if (high_ && percent_ < settings_.normalPercent) {
    high_ = false;
    return CapacityChange::BecameNormal;
  }
  return CapacityChange::None;
}

}
