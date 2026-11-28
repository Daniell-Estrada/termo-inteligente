#include <ArduinoJson.h>
#include <unity.h>

#include <cstdio>
#include <string>

#include "../support/recording_sink.h"
#include "json_serializer.h"

using thermo::AlarmReason;
using thermo::EventType;
using thermo::ThermoState;

#ifndef CONTRACT_FIXTURES_DIR
#define CONTRACT_FIXTURES_DIR "../packages/contract/fixtures"
#endif

static ThermoState sampleState() {
  ThermoState state{};
  state.insideC = 5.12f;
  state.ambient = thermo::AmbientReading{24.0f, 61.0f};
  state.distanceCm = 8.9f;
  state.lowerDistanceCm = 12.4f;
  state.upperOccupancyPct = 30;
  state.lowerOccupancyPct = 16;
  state.occupancyPct = 23;
  state.locked = true;
  state.alarmReason = AlarmReason::Ok;
  state.uptimeS = 3605;
  state.profile = thermo::builtinProfile(thermo::TemperatureProfile::ColdChain);
  state.fanMode = thermo::FanMode::On;
  state.buzzerSilenced = true;
  state.safeMinC = 2.0f;
  state.safeMaxC = 8.0f;
  return state;
}

static void writeFixture(const char* name, const char* content) {
  const std::string path = std::string(CONTRACT_FIXTURES_DIR) + "/" + name;
  if (FILE* file = std::fopen(path.c_str(), "w")) {
    std::fputs(content, file);
    std::fputs("\n", file);
    std::fclose(file);
  }
}

void setUp() {}
void tearDown() {}

void test_reading_has_contract_fields() {
  char json[thermo::READING_JSON_SIZE];
  const size_t length = thermo::serializeReading(sampleState(), 7, json, sizeof(json));
  TEST_ASSERT_TRUE(length > 0 && length < sizeof(json) - 1);
  JsonDocument document;
  TEST_ASSERT_EQUAL(DeserializationError::Ok, deserializeJson(document, json).code());
  TEST_ASSERT_EQUAL(thermo::SCHEMA_VERSION, document["v"].as<int>());
  TEST_ASSERT_EQUAL_STRING("timestamp", document["ts"][".sv"].as<const char*>());
  TEST_ASSERT_EQUAL(7, document["seq"].as<int>());
  TEST_ASSERT_EQUAL_FLOAT(5.12f, document["t_in"].as<float>());
  TEST_ASSERT_EQUAL(61, document["hum"].as<int>());
  TEST_ASSERT_EQUAL_FLOAT(12.4f, document["dist_lower"].as<float>());
  TEST_ASSERT_EQUAL(23, document["occupancy"].as<int>());
  TEST_ASSERT_EQUAL(30, document["occupancy_upper"].as<int>());
  TEST_ASSERT_EQUAL(16, document["occupancy_lower"].as<int>());
  TEST_ASSERT_TRUE(document["locked"].as<bool>());
  TEST_ASSERT_EQUAL_STRING("OK", document["alarm_reason"].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("COLD_CHAIN", document["profile"].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("Refrigerado", document["profile_name"].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("ON", document["fan_mode"].as<const char*>());
  TEST_ASSERT_TRUE(document["silenced"].as<bool>());
  TEST_ASSERT_FALSE(document["locating"].as<bool>());
  TEST_ASSERT_EQUAL_FLOAT(8.0f, document["safe_max"].as<float>());
  writeFixture("reading.json", json);
}

void test_reading_uses_null_for_missing_sensors() {
  ThermoState state = sampleState();
  state.insideSensorFault = true;
  state.ambient.reset();
  state.distanceCm.reset();
  state.lowerDistanceCm.reset();
  state.lowerOccupancyPct.reset();
  state.alarmReason = AlarmReason::SensorFault;
  char json[thermo::READING_JSON_SIZE];
  thermo::serializeReading(state, 8, json, sizeof(json));
  JsonDocument document;
  deserializeJson(document, json);
  TEST_ASSERT_TRUE(document["t_in"].isNull());
  TEST_ASSERT_TRUE(document["t_out"].isNull());
  TEST_ASSERT_TRUE(document["dist"].isNull());
  TEST_ASSERT_TRUE(document["dist_lower"].isNull());
  TEST_ASSERT_TRUE(document["occupancy_lower"].isNull());
  TEST_ASSERT_TRUE(document["alarm"].as<bool>());
  TEST_ASSERT_EQUAL_STRING("SENSOR_FAULT", document["alarm_reason"].as<const char*>());
  writeFixture("reading_sensor_fault.json", json);
}

void test_event_escapes_detail() {
  char json[thermo::EVENT_JSON_SIZE];
  thermo::serializeEvent(thermo::makeEvent(EventType::AccessGranted, "Dan \"el\" admin"), json, sizeof(json));
  JsonDocument document;
  TEST_ASSERT_EQUAL(DeserializationError::Ok, deserializeJson(document, json).code());
  TEST_ASSERT_EQUAL_STRING("ACCESS_GRANTED", document["type"].as<const char*>());
  TEST_ASSERT_EQUAL_STRING("Dan \"el\" admin", document["detail"].as<const char*>());
  writeFixture("event.json", json);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_reading_has_contract_fields);
  RUN_TEST(test_reading_uses_null_for_missing_sensors);
  RUN_TEST(test_event_escapes_detail);
  return UNITY_END();
}
