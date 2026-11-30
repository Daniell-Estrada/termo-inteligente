#include "temperature_stats.h"

#include <algorithm>
#include <cmath>

namespace thermo {

namespace {
constexpr float MAGNUS_B = 17.62f;
constexpr float MAGNUS_C_C = 243.12f;
}

void TemperatureStats::add(float insideC, uint32_t nowMs) {
  min_ = min_ ? std::min(*min_, insideC) : insideC;
  max_ = max_ ? std::max(*max_, insideC) : insideC;
  if (lastAddMs_ && last_) {
    const uint32_t elapsed = nowMs - *lastAddMs_;
    observedMs_ += elapsed;
    if (*last_ >= settings_.safeMinC && *last_ <= settings_.safeMaxC) inRangeMs_ += elapsed;
  }
  last_ = insideC;
  lastAddMs_ = nowMs;
  arrheniusSum_ += std::exp(-ACTIVATION_ENERGY_OVER_R_K / (insideC + KELVIN_OFFSET));
  ++arrheniusCount_;
  if (lastSampleMs_ && nowMs - *lastSampleMs_ < SAMPLE_PERIOD_MS) return;
  lastSampleMs_ = nowMs;
  history_[head_] = insideC;
  head_ = (head_ + 1) % TREND_SAMPLES;
  count_ = std::min(count_ + 1, TREND_SAMPLES);
}

void TemperatureStats::reset() {
  min_.reset();
  max_.reset();
  last_.reset();
  arrheniusSum_ = 0.0;
  arrheniusCount_ = 0;
  observedMs_ = 0;
  inRangeMs_ = 0;
  lastAddMs_.reset();
  lastSampleMs_.reset();
  head_ = 0;
  count_ = 0;
}

float TemperatureStats::historyAt(size_t indexFromOldest) const {
  const size_t oldest = (head_ + TREND_SAMPLES - count_) % TREND_SAMPLES;
  return history_[(oldest + indexFromOldest) % TREND_SAMPLES];
}

float TemperatureStats::meanKineticTemperatureC(float meanArrhenius) {
  return ACTIVATION_ENERGY_OVER_R_K / -std::log(meanArrhenius) - KELVIN_OFFSET;
}

std::optional<float> TemperatureStats::slopePerMinute(const float* samples, size_t count, uint32_t periodMs) {
  if (count < 3) return std::nullopt;
  double sumX = 0, sumY = 0, sumXY = 0, sumXX = 0;
  for (size_t i = 0; i < count; ++i) {
    const double x = static_cast<double>(i);
    sumX += x;
    sumY += samples[i];
    sumXY += x * samples[i];
    sumXX += x * x;
  }
  const double n = static_cast<double>(count);
  const double denominator = n * sumXX - sumX * sumX;
  if (denominator == 0.0) return std::nullopt;
  const double slopePerSample = (n * sumXY - sumX * sumY) / denominator;
  return static_cast<float>(slopePerSample * 60000.0 / periodMs);
}

std::optional<uint32_t> TemperatureStats::minutesUntil(float currentC, float slopeCPerMin, float lowLimitC,
                                                       float highLimitC) {
  if (std::fabs(slopeCPerMin) < FLAT_TREND_C_PER_MIN) return std::nullopt;
  const float limit = slopeCPerMin > 0 ? highLimitC : lowLimitC;
  const float distance = limit - currentC;
  if ((slopeCPerMin > 0 && distance <= 0) || (slopeCPerMin < 0 && distance >= 0)) return std::nullopt;
  const float minutes = distance / slopeCPerMin;
  if (minutes > MAX_FORECAST_MIN) return std::nullopt;
  return static_cast<uint32_t>(minutes);
}

std::optional<uint32_t> TemperatureStats::minutesToEnter(float currentC, float slopeCPerMin, float lowLimitC,
                                                         float highLimitC) {
  if (std::fabs(slopeCPerMin) < FLAT_TREND_C_PER_MIN) return std::nullopt;
  float distance = 0.0f;
  if (currentC > highLimitC && slopeCPerMin < 0) {
    distance = currentC - highLimitC;
  } else if (currentC < lowLimitC && slopeCPerMin > 0) {
    distance = lowLimitC - currentC;
  } else {
    return std::nullopt;
  }
  const float minutes = distance / std::fabs(slopeCPerMin);
  if (minutes > MAX_FORECAST_MIN) return std::nullopt;
  return static_cast<uint32_t>(minutes);
}

TemperatureSummary TemperatureStats::summary() const {
  TemperatureSummary result{};
  result.minC = min_;
  result.maxC = max_;
  if (arrheniusCount_ > 0) result.mktC = meanKineticTemperatureC(static_cast<float>(arrheniusSum_ / arrheniusCount_));
  result.timeInRangePct = observedMs_ > 0 ? static_cast<float>(inRangeMs_ * 100.0 / observedMs_) : 0.0f;
  std::array<float, TREND_SAMPLES> ordered{};
  for (size_t i = 0; i < count_; ++i) ordered[i] = historyAt(i);
  result.trendCPerMin = slopePerMinute(ordered.data(), count_, SAMPLE_PERIOD_MS);
  if (result.trendCPerMin && last_) {
    const bool insideRange = *last_ >= settings_.safeMinC && *last_ <= settings_.safeMaxC;
    if (insideRange) {
      result.minutesToLimit = minutesUntil(*last_, *result.trendCPerMin, settings_.safeMinC, settings_.safeMaxC);
    } else {
      result.minutesToSafeRange =
          minutesToEnter(*last_, *result.trendCPerMin, settings_.safeMinC, settings_.safeMaxC);
    }
  }
  return result;
}

std::optional<float> dewPointC(float temperatureC, float humidityPct) {
  if (humidityPct <= 0.0f || humidityPct > 100.0f) return std::nullopt;
  const float gamma = std::log(humidityPct / 100.0f) + MAGNUS_B * temperatureC / (MAGNUS_C_C + temperatureC);
  return MAGNUS_C_C * gamma / (MAGNUS_B - gamma);
}

}
