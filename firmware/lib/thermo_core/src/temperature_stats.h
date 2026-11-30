#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "settings.h"

namespace thermo {

struct TemperatureSummary {
  std::optional<float> minC;
  std::optional<float> maxC;
  std::optional<float> mktC;
  std::optional<float> trendCPerMin;
  std::optional<uint32_t> minutesToLimit;
  std::optional<uint32_t> minutesToSafeRange;
  float timeInRangePct;
};

class TemperatureStats {
 public:
  static constexpr size_t TREND_SAMPLES = 32;
  static constexpr uint32_t SAMPLE_PERIOD_MS = 20000;
  static constexpr float ACTIVATION_ENERGY_OVER_R_K = 10000.0f;
  static constexpr float KELVIN_OFFSET = 273.15f;
  static constexpr float FLAT_TREND_C_PER_MIN = 0.02f;
  static constexpr uint32_t MAX_FORECAST_MIN = 24 * 60;

  explicit TemperatureStats(const TemperatureSettings& settings) : settings_(settings) {}

  void add(float insideC, uint32_t nowMs);
  void reset();
  TemperatureSummary summary() const;
  size_t historySize() const { return count_; }
  float historyAt(size_t indexFromOldest) const;

  static float meanKineticTemperatureC(float meanArrhenius);
  static std::optional<float> slopePerMinute(const float* samples, size_t count, uint32_t periodMs);
  static std::optional<uint32_t> minutesUntil(float currentC, float slopeCPerMin, float lowLimitC, float highLimitC);
  static std::optional<uint32_t> minutesToEnter(float currentC, float slopeCPerMin, float lowLimitC, float highLimitC);

 private:
  const TemperatureSettings& settings_;
  std::optional<float> min_;
  std::optional<float> max_;
  std::optional<float> last_;
  double arrheniusSum_ = 0.0;
  uint32_t arrheniusCount_ = 0;
  uint64_t observedMs_ = 0;
  uint64_t inRangeMs_ = 0;
  std::optional<uint32_t> lastAddMs_;
  std::optional<uint32_t> lastSampleMs_;
  std::array<float, TREND_SAMPLES> history_{};
  size_t head_ = 0;
  size_t count_ = 0;
};

std::optional<float> dewPointC(float temperatureC, float humidityPct);

}
