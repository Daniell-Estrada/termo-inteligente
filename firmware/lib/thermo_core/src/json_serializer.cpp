#include "json_serializer.h"

#include <cstdio>

namespace thermo {

namespace {

constexpr const char* SERVER_TIMESTAMP = "{\".sv\":\"timestamp\"}";

class NumberField {
 public:
  NumberField(std::optional<float> value, int decimals) {
    if (value) {
      std::snprintf(text_, sizeof(text_), "%.*f", decimals, static_cast<double>(*value));
    } else {
      std::snprintf(text_, sizeof(text_), "null");
    }
  }
  const char* c_str() const { return text_; }

 private:
  char text_[16];
};

std::optional<float> asNumber(std::optional<int> value) {
  return value ? std::optional<float>(static_cast<float>(*value)) : std::nullopt;
}

size_t clampLength(int written, size_t capacity) {
  if (written < 0) return 0;
  return static_cast<size_t>(written) < capacity ? static_cast<size_t>(written) : capacity - 1;
}

}

size_t escapeJson(const char* text, char* buffer, size_t capacity) {
  if (capacity == 0) return 0;
  size_t length = 0;
  for (const char* c = text; *c != '\0' && length + 1 < capacity; ++c) {
    const unsigned char current = static_cast<unsigned char>(*c);
    if (current < 0x20) continue;
    if (current == '"' || current == '\\') {
      if (length + 2 >= capacity) break;
      buffer[length++] = '\\';
    }
    buffer[length++] = static_cast<char>(current);
  }
  buffer[length] = '\0';
  return length;
}

size_t serializeReading(const ThermoState& state, uint32_t sequence, char* buffer, size_t capacity) {
  const NumberField insideC(state.insideSensorFault ? std::nullopt : state.insideC, 2);
  const NumberField ambientC(state.ambient ? std::optional<float>(state.ambient->temperatureC) : std::nullopt, 1);
  const NumberField humidity(state.ambient ? std::optional<float>(state.ambient->humidityPct) : std::nullopt, 0);
  const NumberField distance(state.distanceCm, 1);
  const NumberField lowerDistance(state.lowerDistanceCm, 1);
  const NumberField upperOccupancy(asNumber(state.upperOccupancyPct), 0);
  const NumberField lowerOccupancy(asNumber(state.lowerOccupancyPct), 0);
  const NumberField dewPoint(state.dewPointC, 1);
  char profileName[PROFILE_NAME_SIZE * 2];
  escapeJson(state.profile.name, profileName, sizeof(profileName));
  const TemperatureSummary& summary = state.temperature;
  const NumberField minC(summary.minC, 2);
  const NumberField maxC(summary.maxC, 2);
  const NumberField mktC(summary.mktC, 2);
  const NumberField trend(summary.trendCPerMin, 3);
  const NumberField eta(summary.minutesToLimit ? std::optional<float>(static_cast<float>(*summary.minutesToLimit))
                                               : std::nullopt,
                        0);
  const NumberField etaSafe(
      summary.minutesToSafeRange ? std::optional<float>(static_cast<float>(*summary.minutesToSafeRange)) : std::nullopt,
      0);
  const int written = std::snprintf(
      buffer, capacity,
      "{\"v\":%d,\"ts\":%s,\"seq\":%lu,\"t_in\":%s,\"t_out\":%s,\"hum\":%s,\"dew_point\":%s,\"dist\":%s,"
      "\"dist_lower\":%s,\"occupancy\":%d,\"occupancy_upper\":%s,\"occupancy_lower\":%s,\"door_open\":%s,"
      "\"fan_on\":%s,\"locked\":%s,\"alarm\":%s,\"alarm_reason\":\"%s\","
      "\"sensor_error\":%s,\"t_min\":%s,\"t_max\":%s,\"mkt\":%s,\"trend\":%s,\"eta_min\":%s,\"eta_safe_min\":%s,"
      "\"in_range_pct\":%.1f,\"profile\":\"%s\",\"profile_name\":\"%s\",\"safe_min\":%.1f,\"safe_max\":%.1f,"
      "\"silenced\":%s,\"fan_mode\":\"%s\",\"locating\":%s,\"uptime\":%lu}",
      SCHEMA_VERSION, SERVER_TIMESTAMP, static_cast<unsigned long>(sequence), insideC.c_str(), ambientC.c_str(),
      humidity.c_str(), dewPoint.c_str(), distance.c_str(), lowerDistance.c_str(), state.occupancyPct,
      upperOccupancy.c_str(), lowerOccupancy.c_str(), state.lidOpen ? "true" : "false", state.fanOn ? "true" : "false", state.locked ? "true" : "false",
      state.alarmReason != AlarmReason::Ok ? "true" : "false", alarmReasonCode(state.alarmReason),
      state.insideSensorFault ? "true" : "false", minC.c_str(), maxC.c_str(), mktC.c_str(), trend.c_str(), eta.c_str(),
      etaSafe.c_str(),
      static_cast<double>(summary.timeInRangePct), state.profile.id, profileName,
      static_cast<double>(state.safeMinC), static_cast<double>(state.safeMaxC), state.buzzerSilenced ? "true" : "false",
      fanModeCode(state.fanMode), state.locating ? "true" : "false", static_cast<unsigned long>(state.uptimeS));
  return clampLength(written, capacity);
}

size_t serializeEvent(const Event& event, char* buffer, size_t capacity) {
  char detail[EVENT_DETAIL_SIZE * 2];
  escapeJson(event.detail, detail, sizeof(detail));
  const int written = std::snprintf(buffer, capacity, "{\"v\":%d,\"ts\":%s,\"type\":\"%s\",\"detail\":\"%s\"}",
                                    SCHEMA_VERSION, SERVER_TIMESTAMP, eventTypeCode(event.type), detail);
  return clampLength(written, capacity);
}

}
