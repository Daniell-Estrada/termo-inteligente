#include "occupancy_estimator.h"

#include <algorithm>

namespace thermo {

int OccupancyEstimator::toPercent(float distanceCm, float emptyCm, float fullCm) {
  if (emptyCm <= fullCm) return 0;
  const float clamped = std::clamp(distanceCm, fullCm, emptyCm);
  return static_cast<int>((emptyCm - clamped) * 100.0f / (emptyCm - fullCm));
}

CapacityChange OccupancyEstimator::update(float distanceCm) {
  distanceCm_ = distanceCm;
  percent_ = toPercent(distanceCm, settings_.emptyDistanceCm, settings_.fullDistanceCm);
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
