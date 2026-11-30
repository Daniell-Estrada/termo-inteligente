#include <unity.h>

#include "hysteresis_controller.h"

using thermo::HysteresisController;
using thermo::TemperatureSettings;

static TemperatureSettings settings;

void setUp() { settings = TemperatureSettings{}; }
void tearDown() {}

void test_turns_on_at_upper_threshold() {
  HysteresisController fan(settings);
  TEST_ASSERT_FALSE(fan.update(5.9f, 24.0f));
  TEST_ASSERT_TRUE(fan.update(6.0f, 24.0f));
}

void test_keeps_state_inside_band() {
  HysteresisController fan(settings);
  fan.update(6.5f, 24.0f);
  TEST_ASSERT_TRUE(fan.update(5.0f, 24.0f));
  TEST_ASSERT_TRUE(fan.update(4.1f, 24.0f));
  TEST_ASSERT_FALSE(fan.update(4.0f, 24.0f));
  TEST_ASSERT_FALSE(fan.update(5.9f, 24.0f));
}

void test_hot_ambient_lowers_on_threshold() {
  HysteresisController fan(settings);
  TEST_ASSERT_TRUE(fan.update(5.6f, 30.0f));
}

void test_compensation_can_be_disabled() {
  settings.hotAmbientCompensation = false;
  HysteresisController fan(settings);
  TEST_ASSERT_FALSE(fan.update(5.6f, 30.0f));
}

void test_missing_ambient_uses_nominal_threshold() {
  HysteresisController fan(settings);
  TEST_ASSERT_FALSE(fan.update(5.6f, std::nullopt));
}

void test_missing_inside_reading_keeps_last_demand() {
  HysteresisController fan(settings);
  fan.update(7.0f, 24.0f);
  TEST_ASSERT_TRUE(fan.update(std::nullopt, 24.0f));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_turns_on_at_upper_threshold);
  RUN_TEST(test_keeps_state_inside_band);
  RUN_TEST(test_hot_ambient_lowers_on_threshold);
  RUN_TEST(test_compensation_can_be_disabled);
  RUN_TEST(test_missing_ambient_uses_nominal_threshold);
  RUN_TEST(test_missing_inside_reading_keeps_last_demand);
  return UNITY_END();
}
