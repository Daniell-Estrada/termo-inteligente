#pragma once

#include <optional>

namespace thermo {

struct AmbientReading {
  float temperatureC;
  float humidityPct;
};

class AmbientFilter {
 public:
  static constexpr int MAX_CONSECUTIVE_FAILURES = 5;
  static constexpr float MIN_VALID_HUMIDITY_PCT = 1.0f;

  void update(std::optional<float> temperatureC, std::optional<float> humidityPct);
  std::optional<AmbientReading> current() const;
  bool faulty() const { return failures_ >= MAX_CONSECUTIVE_FAILURES; }

  static bool isPlausible(float temperatureC, float humidityPct);

 private:
  std::optional<AmbientReading> last_;
  int failures_ = 0;
};

}
