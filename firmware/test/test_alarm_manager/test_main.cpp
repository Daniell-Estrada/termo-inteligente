#include <unity.h>

#include "../support/recording_sink.h"
#include "alarm_manager.h"

using thermo::AlarmInputs;
using thermo::AlarmManager;
using thermo::AlarmReason;
using thermo::AlarmSettings;
using thermo::EventType;
using thermo::TemperatureSettings;

static TemperatureSettings temperature;
static AlarmSettings alarm;

constexpr uint32_t AFTER_PRECOOLING_MS = 3600001;

static AlarmInputs closedLidAt(float insideC) { return AlarmInputs{insideC, false, false, false, 0}; }

void setUp() {
  temperature = TemperatureSettings{};
  alarm = AlarmSettings{};
}
void tearDown() {}

void test_no_temp_high_alarm_while_precooling() {
  RecordingSink sink;
  AlarmManager alarms(temperature, alarm, sink);
  TEST_ASSERT_EQUAL(AlarmReason::Ok, alarms.update(closedLidAt(24.0f), 1000));
  TEST_ASSERT_TRUE(alarms.preCooling());
}

void test_temp_high_after_precooling_timeout() {
  RecordingSink sink;
  AlarmManager alarms(temperature, alarm, sink);
  TEST_ASSERT_EQUAL(AlarmReason::TempHigh, alarms.update(closedLidAt(24.0f), AFTER_PRECOOLING_MS));
}

void test_temp_high_once_safe_range_was_reached() {
  RecordingSink sink;
  AlarmManager alarms(temperature, alarm, sink);
  alarms.update(closedLidAt(5.0f), 1000);
  TEST_ASSERT_FALSE(alarms.preCooling());
  TEST_ASSERT_EQUAL(AlarmReason::TempHigh, alarms.update(closedLidAt(8.5f), 2000));
}

void test_temp_low_is_not_masked_by_precooling() {
  RecordingSink sink;
  AlarmManager alarms(temperature, alarm, sink);
  TEST_ASSERT_EQUAL(AlarmReason::TempLow, alarms.update(closedLidAt(1.5f), 1000));
}

void test_sensor_fault_has_priority_over_temperature() {
  RecordingSink sink;
  AlarmManager alarms(temperature, alarm, sink);
  TEST_ASSERT_EQUAL(AlarmReason::SensorFault, alarms.update(AlarmInputs{std::nullopt, true, false, false, 0}, 1000));
}

void test_forced_door_has_highest_priority() {
  RecordingSink sink;
  AlarmManager alarms(temperature, alarm, sink);
  TEST_ASSERT_EQUAL(AlarmReason::DoorForced, alarms.update(AlarmInputs{std::nullopt, true, true, true, 0}, 1000));
}

void test_door_open_too_long() {
  RecordingSink sink;
  AlarmManager alarms(temperature, alarm, sink);
  TEST_ASSERT_EQUAL(AlarmReason::Ok, alarms.update(AlarmInputs{5.0f, false, true, false, 60000}, 70000));
  TEST_ASSERT_EQUAL(AlarmReason::DoorOpenTooLong, alarms.update(AlarmInputs{5.0f, false, true, false, 60001}, 70001));
}

void test_alarm_event_requires_confirmation_window() {
  RecordingSink sink;
  AlarmManager alarms(temperature, alarm, sink);
  alarms.update(closedLidAt(1.0f), 1000);
  alarms.update(closedLidAt(1.0f), 4000);
  TEST_ASSERT_EQUAL(0, sink.count(EventType::AlarmRaised));
  alarms.update(closedLidAt(1.0f), 4001);
  TEST_ASSERT_TRUE(sink.contains(EventType::AlarmRaised, "TEMP_LOW"));
}

void test_short_glitch_is_not_notified() {
  RecordingSink sink;
  AlarmManager alarms(temperature, alarm, sink);
  alarms.update(closedLidAt(1.0f), 1000);
  alarms.update(closedLidAt(5.0f), 2000);
  alarms.update(closedLidAt(5.0f), 9000);
  TEST_ASSERT_EQUAL(0, sink.events.size());
}

void test_cleared_event_carries_previous_reason() {
  RecordingSink sink;
  AlarmManager alarms(temperature, alarm, sink);
  alarms.update(closedLidAt(1.0f), 1000);
  alarms.update(closedLidAt(1.0f), 5000);
  alarms.update(closedLidAt(5.0f), 6000);
  alarms.update(closedLidAt(5.0f), 9001);
  TEST_ASSERT_TRUE(sink.contains(EventType::AlarmCleared, "TEMP_LOW"));
}

void test_silence_lasts_configured_time() {
  RecordingSink sink;
  AlarmManager alarms(temperature, alarm, sink);
  TEST_ASSERT_FALSE(alarms.silenced(1000));
  alarms.silence(1000);
  TEST_ASSERT_TRUE(alarms.silenced(300999));
  TEST_ASSERT_FALSE(alarms.silenced(301000));
}

void test_buzzer_beeps_during_alarm() {
  TEST_ASSERT_EQUAL_UINT16(2000, thermo::buzzerToneHz(true, false, std::nullopt, 0, alarm));
  TEST_ASSERT_EQUAL_UINT16(0, thermo::buzzerToneHz(true, false, std::nullopt, 500, alarm));
}

void test_buzzer_quiet_when_silenced() {
  TEST_ASSERT_EQUAL_UINT16(0, thermo::buzzerToneHz(true, true, std::nullopt, 0, alarm));
}

void test_buzzer_low_tone_after_denied_card() {
  TEST_ASSERT_EQUAL_UINT16(400, thermo::buzzerToneHz(false, false, 100u, 0, alarm));
  TEST_ASSERT_EQUAL_UINT16(0, thermo::buzzerToneHz(false, false, 600u, 0, alarm));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_no_temp_high_alarm_while_precooling);
  RUN_TEST(test_temp_high_after_precooling_timeout);
  RUN_TEST(test_temp_high_once_safe_range_was_reached);
  RUN_TEST(test_temp_low_is_not_masked_by_precooling);
  RUN_TEST(test_sensor_fault_has_priority_over_temperature);
  RUN_TEST(test_forced_door_has_highest_priority);
  RUN_TEST(test_door_open_too_long);
  RUN_TEST(test_alarm_event_requires_confirmation_window);
  RUN_TEST(test_short_glitch_is_not_notified);
  RUN_TEST(test_cleared_event_carries_previous_reason);
  RUN_TEST(test_silence_lasts_configured_time);
  RUN_TEST(test_buzzer_beeps_during_alarm);
  RUN_TEST(test_buzzer_quiet_when_silenced);
  RUN_TEST(test_buzzer_low_tone_after_denied_card);
  return UNITY_END();
}
