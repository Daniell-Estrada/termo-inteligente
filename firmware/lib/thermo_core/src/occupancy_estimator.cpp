#include "occupancy_estimator.h"

#include <algorithm>

namespace thermo {

int OccupancyEstimator::toPercent(float distanceCm, float emptyCm, float fullCm) {
  if (emptyCm <= fullCm) return 0;
  const float clamped = std::clamp(distanceCm, fullCm, emptyCm);
  return static_cast<int>((emptyCm - clamped) * 100.0f / (emptyCm - fullCm));
}

const CompartmentGeometry& OccupancyEstimator::geometry() const {
  return compartment_ == Compartment::Upper ? settings_.upper : settings_.lower;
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

void OccupancyEstimator::update(float distanceCm) {
  distanceCm_ = median(distanceCm);
  refresh();
}

void OccupancyEstimator::refresh() {
  if (!distanceCm_) return;
  percent_ = toPercent(*distanceCm_, geometry().emptyDistanceCm - settings_.noiseMarginCm, geometry().fullDistanceCm);
}

CapacityChange CapacityMonitor::update(int percent) {
  if (!high_ && percent >= settings_.highPercent) {
    high_ = true;
    return CapacityChange::BecameHigh;
  }
  if (high_ && percent < settings_.normalPercent) {
    high_ = false;
    return CapacityChange::BecameNormal;
  }
  return CapacityChange::None;
}

}
