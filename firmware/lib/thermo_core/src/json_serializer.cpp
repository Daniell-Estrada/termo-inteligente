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
  const int written = std::snprintf(
      buffer, capacity,
      "{\"v\":%d,\"ts\":%s,\"seq\":%lu,\"t_in\":%s,\"t_out\":%s,\"hum\":%s,\"dist\":%s,\"occupancy\":%d,"
      "\"door_open\":%s,\"fan_on\":%s,\"locked\":%s,\"alarm\":%s,\"alarm_reason\":\"%s\",\"sensor_error\":%s,"
      "\"uptime\":%lu}",
      SCHEMA_VERSION, SERVER_TIMESTAMP, static_cast<unsigned long>(sequence), insideC.c_str(), ambientC.c_str(),
      humidity.c_str(), distance.c_str(), state.occupancyPct, state.lidOpen ? "true" : "false",
      state.fanOn ? "true" : "false", state.locked ? "true" : "false",
      state.alarmReason != AlarmReason::Ok ? "true" : "false", alarmReasonCode(state.alarmReason),
      state.insideSensorFault ? "true" : "false", static_cast<unsigned long>(state.uptimeS));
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
