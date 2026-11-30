#include <unity.h>

#include "sound.h"
#include "temperature_stats.h"

using thermo::AlarmReason;
using thermo::MelodyPlayer;
using thermo::Note;
using thermo::TemperatureSettings;
using thermo::TemperatureStats;

static TemperatureSettings temperature;

void setUp() { temperature = TemperatureSettings{}; }
void tearDown() {}

void test_melody_plays_notes_in_sequence_and_stops() {
  static const Note notes[] = {{1000, 100}, {0, 50}, {2000, 100}};
  MelodyPlayer player;
  player.play(thermo::melodyOf(notes), 1000);
  TEST_ASSERT_EQUAL_UINT16(1000, player.toneAt(1050));
  TEST_ASSERT_EQUAL_UINT16(0, player.toneAt(1120));
  TEST_ASSERT_EQUAL_UINT16(2000, player.toneAt(1200));
  TEST_ASSERT_TRUE(player.playing());
  TEST_ASSERT_EQUAL_UINT16(0, player.toneAt(1300));
  TEST_ASSERT_FALSE(player.playing());
}

void test_each_alarm_has_a_pattern() {
  TEST_ASSERT_EQUAL_UINT16(0, thermo::alarmPatternHz(AlarmReason::Ok, 0));
  TEST_ASSERT_NOT_EQUAL(thermo::alarmPatternHz(AlarmReason::DoorForced, 0),
                        thermo::alarmPatternHz(AlarmReason::DoorForced, 250));
  TEST_ASSERT_NOT_EQUAL(0, thermo::alarmPatternHz(AlarmReason::TempHigh, 50));
  TEST_ASSERT_EQUAL_UINT16(0, thermo::alarmPatternHz(AlarmReason::TempHigh, 150));
  TEST_ASSERT_NOT_EQUAL(0, thermo::alarmPatternHz(AlarmReason::TempLow, 100));
  TEST_ASSERT_EQUAL_UINT16(0, thermo::alarmPatternHz(AlarmReason::TempLow, 1000));
  TEST_ASSERT_NOT_EQUAL(0, thermo::alarmPatternHz(AlarmReason::SensorFault, 450));
  TEST_ASSERT_NOT_EQUAL(0, thermo::alarmPatternHz(AlarmReason::AmbientHot, 200));
  TEST_ASSERT_EQUAL_UINT16(0, thermo::alarmPatternHz(AlarmReason::AmbientHot, 1000));
}

void test_door_reminder_chirps_after_threshold() {
  TEST_ASSERT_EQUAL_UINT16(0, thermo::doorReminderHz(29000, 30000, 10000));
  TEST_ASSERT_NOT_EQUAL(0, thermo::doorReminderHz(30010, 30000, 10000));
  TEST_ASSERT_EQUAL_UINT16(0, thermo::doorReminderHz(35000, 30000, 10000));
  TEST_ASSERT_NOT_EQUAL(0, thermo::doorReminderHz(40020, 30000, 10000));
}

void test_mkt_of_constant_temperature_equals_temperature() {
  TemperatureStats stats(temperature);
  for (uint32_t t = 0; t < 10; ++t) stats.add(5.0f, t * 1000);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 5.0f, *stats.summary().mktC);
}

void test_mkt_weights_warm_excursions_more_than_mean() {
  TemperatureStats stats(temperature);
  stats.add(2.0f, 0);
  stats.add(12.0f, 1000);
  TEST_ASSERT_TRUE(*stats.summary().mktC > 7.0f);
}

void test_slope_and_forecast() {
  const float rising[] = {5.0f, 5.1f, 5.2f, 5.3f};
  const auto slope = TemperatureStats::slopePerMinute(rising, 4, 20000);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.3f, *slope);
  TEST_ASSERT_EQUAL_UINT32(10, *TemperatureStats::minutesUntil(5.0f, 0.3f, 2.0f, 8.0f));
  TEST_ASSERT_EQUAL_UINT32(15, *TemperatureStats::minutesUntil(5.0f, -0.2f, 2.0f, 8.0f));
  TEST_ASSERT_FALSE(TemperatureStats::minutesUntil(5.0f, 0.001f, 2.0f, 8.0f).has_value());
}

void test_minutes_to_enter_safe_range() {
  TEST_ASSERT_EQUAL_UINT32(30, *TemperatureStats::minutesToEnter(20.0f, -0.4f, 2.0f, 8.0f));
  TEST_ASSERT_FALSE(TemperatureStats::minutesToEnter(20.0f, 0.4f, 2.0f, 8.0f).has_value());
  TEST_ASSERT_FALSE(TemperatureStats::minutesToEnter(5.0f, -0.4f, 2.0f, 8.0f).has_value());
}

void test_time_in_range_percent() {
  TemperatureStats stats(temperature);
  stats.add(5.0f, 0);
  stats.add(9.0f, 30000);
  stats.add(5.0f, 40000);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 75.0f, stats.summary().timeInRangePct);
}

void test_history_keeps_one_sample_per_period() {
  TemperatureStats stats(temperature);
  for (uint32_t t = 0; t <= 60000; t += 1000) stats.add(5.0f, t);
  TEST_ASSERT_EQUAL(4, stats.historySize());
}

void test_dew_point_reference_value() {
  TEST_ASSERT_FLOAT_WITHIN(0.2f, 13.9f, *thermo::dewPointC(25.0f, 50.0f));
  TEST_ASSERT_FALSE(thermo::dewPointC(25.0f, 0.0f).has_value());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_melody_plays_notes_in_sequence_and_stops);
  RUN_TEST(test_each_alarm_has_a_pattern);
  RUN_TEST(test_door_reminder_chirps_after_threshold);
  RUN_TEST(test_mkt_of_constant_temperature_equals_temperature);
  RUN_TEST(test_mkt_weights_warm_excursions_more_than_mean);
  RUN_TEST(test_slope_and_forecast);
  RUN_TEST(test_minutes_to_enter_safe_range);
  RUN_TEST(test_time_in_range_percent);
  RUN_TEST(test_history_keeps_one_sample_per_period);
  RUN_TEST(test_dew_point_reference_value);
  return UNITY_END();
}
