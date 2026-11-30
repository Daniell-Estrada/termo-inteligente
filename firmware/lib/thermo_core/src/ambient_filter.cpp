#include "ambient_filter.h"

namespace thermo {

bool AmbientFilter::isPlausible(float temperatureC, float humidityPct) {
  return humidityPct >= MIN_VALID_HUMIDITY_PCT && humidityPct <= 100.0f && temperatureC > 1.0f && temperatureC < 60.0f;
}

void AmbientFilter::update(std::optional<float> temperatureC, std::optional<float> humidityPct) {
  if (temperatureC && humidityPct && isPlausible(*temperatureC, *humidityPct)) {
    last_ = AmbientReading{*temperatureC, *humidityPct};
    failures_ = 0;
    return;
  }
  if (failures_ < MAX_CONSECUTIVE_FAILURES) failures_++;
}

std::optional<AmbientReading> AmbientFilter::current() const {
  if (faulty()) return std::nullopt;
  return last_;
}

}
