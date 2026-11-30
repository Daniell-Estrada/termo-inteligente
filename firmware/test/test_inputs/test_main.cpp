#include <unity.h>

#include "ambient_filter.h"
#include "card_authorizer.h"
#include "debouncer.h"
#include "occupancy_estimator.h"

using thermo::AmbientFilter;
using thermo::AuthorizedCard;
using thermo::CapacityChange;
using thermo::CapacityMonitor;
using thermo::CardAuthorizer;
using thermo::Compartment;
using thermo::Debouncer;
using thermo::OccupancyEstimator;
using thermo::OccupancySettings;

void setUp() {}
void tearDown() {}

void test_debouncer_ignores_short_bounce() {
  Debouncer lid(80);
  lid.update(true, 0);
  lid.update(false, 50);
  TEST_ASSERT_FALSE(lid.update(false, 60));
  TEST_ASSERT_FALSE(lid.update(true, 100));
  TEST_ASSERT_TRUE(lid.update(true, 181));
}

void test_ambient_filter_keeps_last_valid_reading() {
  AmbientFilter filter;
  filter.update(25.0f, 55.0f);
  filter.update(0.9f, 0.0f);
  TEST_ASSERT_TRUE(filter.current().has_value());
  TEST_ASSERT_EQUAL_FLOAT(25.0f, filter.current()->temperatureC);
}

void test_ambient_filter_accepts_very_dry_hot_air() {
  AmbientFilter filter;
  filter.update(25.0f, 55.0f);
  filter.update(41.0f, 3.0f);
  TEST_ASSERT_EQUAL_FLOAT(41.0f, filter.current()->temperatureC);
}

void test_ambient_filter_faults_after_five_failures() {
  AmbientFilter filter;
  filter.update(25.0f, 55.0f);
  for (int i = 0; i < 4; ++i) filter.update(std::nullopt, std::nullopt);
  TEST_ASSERT_FALSE(filter.faulty());
  filter.update(std::nullopt, std::nullopt);
  TEST_ASSERT_TRUE(filter.faulty());
  TEST_ASSERT_FALSE(filter.current().has_value());
  filter.update(26.0f, 50.0f);
  TEST_ASSERT_FALSE(filter.faulty());
}

void test_occupancy_percent_is_clamped() {
  TEST_ASSERT_EQUAL(0, OccupancyEstimator::toPercent(12.0f, 10.4f, 4.0f));
  TEST_ASSERT_EQUAL(100, OccupancyEstimator::toPercent(2.0f, 10.4f, 4.0f));
  TEST_ASSERT_EQUAL(50, OccupancyEstimator::toPercent(7.2f, 10.4f, 4.0f));
}

OccupancySettings occupancySettings() {
  OccupancySettings settings{};
  settings.upper = {10.4f, 4.0f};
  settings.lower = {20.0f, 5.0f};
  return settings;
}

void test_capacity_monitor_hysteresis() {
  const OccupancySettings settings = occupancySettings();
  CapacityMonitor capacity(settings);
  TEST_ASSERT_EQUAL(CapacityChange::BecameHigh, capacity.update(95));
  TEST_ASSERT_EQUAL(CapacityChange::None, capacity.update(85));
  TEST_ASSERT_EQUAL(CapacityChange::None, capacity.update(85));
  TEST_ASSERT_EQUAL(CapacityChange::BecameNormal, capacity.update(70));
}

void test_occupancy_has_no_percent_before_first_reading() {
  const OccupancySettings settings = occupancySettings();
  OccupancyEstimator occupancy(settings, Compartment::Upper);
  TEST_ASSERT_FALSE(occupancy.percent().has_value());
  occupancy.update(7.2f);
  TEST_ASSERT_TRUE(occupancy.percent().has_value());
}

void test_occupancy_uses_the_compartment_geometry() {
  const OccupancySettings settings = occupancySettings();
  OccupancyEstimator lower(settings, Compartment::Lower);
  lower.update(11.75f);
  TEST_ASSERT_EQUAL(50, *lower.percent());
}

void test_occupancy_ignores_echo_noise_near_empty() {
  const OccupancySettings settings = occupancySettings();
  OccupancyEstimator occupancy(settings, Compartment::Upper);
  for (float reading : {10.7f, 9.4f, 9.4f, 10.7f, 9.4f}) occupancy.update(reading);
  TEST_ASSERT_EQUAL(0, *occupancy.percent());
}

void test_occupancy_median_rejects_single_spike() {
  const OccupancySettings settings = occupancySettings();
  OccupancyEstimator occupancy(settings, Compartment::Upper);
  for (float reading : {10.4f, 10.4f, 4.0f, 10.4f, 10.4f}) occupancy.update(reading);
  TEST_ASSERT_EQUAL(0, *occupancy.percent());
  TEST_ASSERT_EQUAL_FLOAT(10.4f, *occupancy.distanceCm());
}

void test_card_authorizer_matches_ignoring_case() {
  const AuthorizedCard cards[] = {{"D4459509", "Daniel"}, {"A1B2C3D4", "Regente"}};
  CardAuthorizer authorizer(cards, 2);
  TEST_ASSERT_EQUAL_STRING("Daniel", authorizer.holderOf("d4459509"));
  TEST_ASSERT_NULL(authorizer.holderOf("FFFFFFFF"));
  TEST_ASSERT_NULL(authorizer.holderOf(""));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_debouncer_ignores_short_bounce);
  RUN_TEST(test_ambient_filter_keeps_last_valid_reading);
  RUN_TEST(test_ambient_filter_accepts_very_dry_hot_air);
  RUN_TEST(test_ambient_filter_faults_after_five_failures);
  RUN_TEST(test_occupancy_percent_is_clamped);
  RUN_TEST(test_capacity_monitor_hysteresis);
  RUN_TEST(test_occupancy_has_no_percent_before_first_reading);
  RUN_TEST(test_occupancy_uses_the_compartment_geometry);
  RUN_TEST(test_occupancy_ignores_echo_noise_near_empty);
  RUN_TEST(test_occupancy_median_rejects_single_spike);
  RUN_TEST(test_card_authorizer_matches_ignoring_case);
  return UNITY_END();
}
