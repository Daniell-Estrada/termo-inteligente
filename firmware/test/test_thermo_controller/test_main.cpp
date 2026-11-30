#include <unity.h>

#include "../support/recording_sink.h"
#include "thermo_controller.h"

using thermo::AlarmReason;
using thermo::AuthorizedCard;
using thermo::CardAuthorizer;
using thermo::CommandType;
using thermo::Compartment;
using thermo::EventType;
using thermo::ThermoController;
using thermo::TemperatureProfile;
using thermo::ThermoSettings;

static const AuthorizedCard CARDS[] = {{"D4459509", "Daniel"}};
static ThermoSettings settings;
static CardAuthorizer authorizer(CARDS, 1);

void setUp() { settings = testSettings(); }
void tearDown() {}

void test_start_publishes_system_started() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.start(false, 0);
  TEST_ASSERT_EQUAL(1, sink.count(EventType::SystemStarted));
  TEST_ASSERT_TRUE(controller.state().locked);
}

void test_lid_open_at_boot_is_not_forced() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.start(true, 0);
  controller.update(true, 100);
  controller.update(false, 200);
  controller.update(false, 300);
  TEST_ASSERT_EQUAL(0, sink.count(EventType::DoorForced));
  TEST_ASSERT_EQUAL(AlarmReason::Ok, controller.state().alarmReason);
  TEST_ASSERT_EQUAL(1, sink.count(EventType::DoorClosed));
}

void test_fan_runs_while_warm_and_stops_with_open_lid() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onInsideTemperature(7.0f, 0);
  controller.update(false, 1000);
  TEST_ASSERT_TRUE(controller.state().fanOn);
  controller.onCard("D4459509", 1100);
  controller.update(true, 1200);
  controller.update(true, 1300);
  TEST_ASSERT_TRUE(controller.state().lidOpen);
  TEST_ASSERT_FALSE(controller.state().fanOn);
}

void test_authorized_card_unlocks_and_lid_closing_relocks() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onCard("D4459509", 0);
  controller.update(false, 10);
  TEST_ASSERT_FALSE(controller.state().locked);
  TEST_ASSERT_TRUE(sink.contains(EventType::AccessGranted, "Daniel"));
  controller.update(true, 100);
  controller.update(true, 200);
  controller.update(false, 300);
  controller.update(false, 400);
  TEST_ASSERT_TRUE(controller.state().locked);
}

void test_unknown_card_is_denied() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onCard("FFFFFFFF", 1000);
  controller.update(false, 1100);
  TEST_ASSERT_TRUE(sink.contains(EventType::AccessDenied, "FFFFFFFF"));
  TEST_ASSERT_TRUE(controller.state().locked);
}

void test_repeated_card_read_is_ignored() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onCard("FFFFFFFF", 1000);
  controller.onCard("FFFFFFFF", 1500);
  controller.onCard("FFFFFFFF", 4000);
  TEST_ASSERT_EQUAL(2, sink.count(EventType::AccessDenied));
}

void test_remote_unlock_command() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onCommand(thermo::makeCommand(CommandType::Unlock, "App: Daniel"), 0);
  controller.update(false, 10);
  TEST_ASSERT_FALSE(controller.state().locked);
  TEST_ASSERT_TRUE(sink.contains(EventType::RemoteUnlock, "App: Daniel"));
  TEST_ASSERT_EQUAL_STRING("App: Daniel", controller.state().lastUser);
}

void test_silence_command_mutes_active_alarm() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onInsideTemperature(1.0f, 0);
  controller.update(false, 1000);
  TEST_ASSERT_EQUAL(AlarmReason::TempLow, controller.state().alarmReason);
  controller.onCommand(thermo::makeCommand(CommandType::Silence, "Telegram"), 1000);
  controller.update(false, 1000);
  TEST_ASSERT_TRUE(controller.state().buzzerSilenced);
  TEST_ASSERT_EQUAL_UINT16(0, controller.state().buzzerToneHz);
  TEST_ASSERT_TRUE(sink.contains(EventType::BuzzerSilenced, "Telegram"));
}

void test_missing_inside_reading_raises_sensor_fault() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onInsideTemperature(5.0f, 0);
  controller.onInsideTemperature(std::nullopt, 0);
  controller.update(false, 1000);
  TEST_ASSERT_EQUAL(AlarmReason::SensorFault, controller.state().alarmReason);
  TEST_ASSERT_TRUE(controller.state().insideSensorFault);
}

static void feedDistance(ThermoController& controller, Compartment compartment, float distanceCm, uint32_t fromMs,
                         int samples = 5) {
  for (int i = 0; i < samples; ++i) controller.onDistance(compartment, distanceCm, fromMs + i * 1000);
}

void test_distance_ignored_with_open_lid() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  feedDistance(controller, Compartment::Upper, 7.2f, 0);
  TEST_ASSERT_EQUAL(0, controller.state().occupancyPct);
  controller.update(false, 100);
  TEST_ASSERT_EQUAL(34, controller.state().occupancyPct);
  controller.update(true, 200);
  controller.update(true, 300);
  feedDistance(controller, Compartment::Upper, 4.0f, 0);
  controller.update(true, 400);
  TEST_ASSERT_EQUAL(34, controller.state().occupancyPct);
}

void test_capacity_high_event() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  feedDistance(controller, Compartment::Upper, 4.2f, 0);
  TEST_ASSERT_TRUE(sink.contains(EventType::CapacityHigh, "95%"));
}

void test_occupancy_averages_both_compartments() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  feedDistance(controller, Compartment::Upper, 7.2f, 0);
  feedDistance(controller, Compartment::Lower, 4.0f, 0);
  controller.update(false, 100);
  TEST_ASSERT_EQUAL(34, *controller.state().upperOccupancyPct);
  TEST_ASSERT_EQUAL(100, *controller.state().lowerOccupancyPct);
  TEST_ASSERT_EQUAL(67, controller.state().occupancyPct);
  TEST_ASSERT_EQUAL_FLOAT(4.0f, *controller.state().lowerDistanceCm);
}

void test_compartment_without_reading_is_left_out_of_the_average() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  feedDistance(controller, Compartment::Lower, 7.2f, 0);
  controller.onDistance(Compartment::Upper, std::nullopt, 0);
  controller.update(false, 100);
  TEST_ASSERT_FALSE(controller.state().upperOccupancyPct.has_value());
  TEST_ASSERT_EQUAL(34, controller.state().occupancyPct);
}

void test_second_card_read_closes_the_door() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onCard("D4459509", 0);
  controller.update(true, 100);
  controller.update(true, 300);
  TEST_ASSERT_FALSE(controller.state().locked);
  controller.onCard("D4459509", 3000);
  controller.update(true, 3100);
  TEST_ASSERT_TRUE(controller.state().locked);
  TEST_ASSERT_TRUE(sink.contains(EventType::Locked, "Daniel"));
  TEST_ASSERT_EQUAL(AlarmReason::Ok, controller.state().alarmReason);
  controller.update(false, 3500);
  controller.update(false, 3700);
  TEST_ASSERT_EQUAL(1, sink.count(EventType::Locked));
  TEST_ASSERT_EQUAL(1, sink.count(EventType::DoorClosed));
}

static void openAndClose(ThermoController& controller, uint32_t openAtMs, uint32_t closeAtMs) {
  controller.update(true, openAtMs);
  controller.update(true, openAtMs + 100);
  controller.update(false, closeAtMs);
  controller.update(false, closeAtMs + 100);
}

void test_item_removed_is_attributed_to_card_holder() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  feedDistance(controller, Compartment::Upper, 5.0f, 0);
  controller.update(false, 10);
  controller.onCard("D4459509", 20);
  openAndClose(controller, 100, 5000);
  feedDistance(controller, Compartment::Upper, 8.0f, 7200, 4);
  TEST_ASSERT_EQUAL(0, sink.count(EventType::ItemRemoved));
  feedDistance(controller, Compartment::Upper, 8.0f, 11200);
  TEST_ASSERT_TRUE(sink.contains(EventType::ItemRemoved, "Daniel -61% UPPER"));
}

void test_item_added_after_forced_opening_has_unknown_user() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  feedDistance(controller, Compartment::Upper, 10.4f, 0);
  controller.update(false, 10);
  openAndClose(controller, 100, 5000);
  feedDistance(controller, Compartment::Upper, 7.2f, 8000);
  TEST_ASSERT_TRUE(sink.contains(EventType::ItemAdded, "? +34% UPPER"));
}

void test_item_removed_from_lower_compartment_is_reported() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  feedDistance(controller, Compartment::Upper, 10.4f, 0);
  feedDistance(controller, Compartment::Lower, 5.0f, 0);
  controller.update(false, 10);
  controller.onCard("D4459509", 20);
  openAndClose(controller, 100, 5000);
  feedDistance(controller, Compartment::Upper, 10.4f, 7200);
  feedDistance(controller, Compartment::Lower, 8.0f, 7700);
  TEST_ASSERT_EQUAL(1, sink.count(EventType::ItemRemoved));
  TEST_ASSERT_TRUE(sink.contains(EventType::ItemRemoved, "Daniel -61% LOWER"));
}

void test_item_change_waits_for_a_full_median_window() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  feedDistance(controller, Compartment::Upper, 10.4f, 0);
  controller.update(false, 10);
  controller.onCard("D4459509", 20);
  openAndClose(controller, 100, 5000);
  controller.onDistance(Compartment::Upper, 4.0f, 7200);
  controller.onDistance(Compartment::Upper, 4.5f, 8200);
  TEST_ASSERT_EQUAL(0, sink.count(EventType::ItemAdded));
  feedDistance(controller, Compartment::Upper, 7.2f, 9200, 3);
  TEST_ASSERT_TRUE(sink.contains(EventType::ItemAdded, "Daniel +34% UPPER"));
}

void test_reopening_before_settle_keeps_the_original_baseline() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  feedDistance(controller, Compartment::Upper, 10.4f, 0);
  controller.onCard("D4459509", 20);
  openAndClose(controller, 100, 5000);
  feedDistance(controller, Compartment::Upper, 7.2f, 6000, 2);
  controller.onCard("D4459509", 7500);
  openAndClose(controller, 7600, 9000);
  feedDistance(controller, Compartment::Upper, 4.0f, 10000);
  TEST_ASSERT_EQUAL(1, sink.count(EventType::ItemAdded));
  TEST_ASSERT_TRUE(sink.contains(EventType::ItemAdded, "Daniel +100% UPPER"));
}

void test_partial_window_does_not_raise_capacity() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  feedDistance(controller, Compartment::Upper, 10.4f, 0);
  openAndClose(controller, 100, 5000);
  feedDistance(controller, Compartment::Upper, 4.0f, 6000, 2);
  TEST_ASSERT_EQUAL(0, sink.count(EventType::CapacityHigh));
  controller.update(false, 9000);
  TEST_ASSERT_EQUAL(0, controller.state().occupancyPct);
}

void test_small_occupancy_change_is_ignored() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onDistance(Compartment::Upper, 7.2f, 0);
  controller.onCard("D4459509", 20);
  openAndClose(controller, 100, 5000);
  feedDistance(controller, Compartment::Upper, 7.0f, 8000);
  TEST_ASSERT_EQUAL(0, sink.count(EventType::ItemAdded) + sink.count(EventType::ItemRemoved));
}

void test_alarm_sound_follows_reason_and_silence() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onInsideTemperature(1.0f, 0);
  controller.update(false, 0);
  TEST_ASSERT_NOT_EQUAL(0, controller.state().buzzerToneHz);
  controller.onCommand(thermo::makeCommand(CommandType::Silence, "Serial"), 0);
  controller.update(false, 0);
  TEST_ASSERT_EQUAL_UINT16(0, controller.state().buzzerToneHz);
}

void test_statistics_and_dew_point_are_exposed() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onAmbient(25.0f, 50.0f);
  controller.onInsideTemperature(5.0f, 0);
  controller.onInsideTemperature(6.0f, 60000);
  controller.update(false, 60000);
  TEST_ASSERT_TRUE(controller.state().dewPointC.has_value());
  TEST_ASSERT_FLOAT_WITHIN(0.3f, 13.9f, *controller.state().dewPointC);
  TEST_ASSERT_EQUAL_FLOAT(5.0f, *controller.state().temperature.minC);
  TEST_ASSERT_EQUAL_FLOAT(6.0f, *controller.state().temperature.maxC);
  TEST_ASSERT_EQUAL_FLOAT(100.0f, controller.state().temperature.timeInRangePct);
}

void test_controlled_room_profile_uses_its_own_band() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ControlledRoom), authorizer, sink);
  controller.onInsideTemperature(21.0f, 0);
  controller.update(false, 0);
  TEST_ASSERT_FALSE(controller.state().fanOn);
  TEST_ASSERT_EQUAL(AlarmReason::Ok, controller.state().alarmReason);
  controller.onInsideTemperature(22.0f, 1000);
  controller.update(false, 1000);
  TEST_ASSERT_TRUE(controller.state().fanOn);
  TEST_ASSERT_EQUAL_FLOAT(25.0f, controller.state().safeMaxC);
  controller.onInsideTemperature(14.0f, 2000);
  controller.update(false, 2000);
  TEST_ASSERT_EQUAL(AlarmReason::TempLow, controller.state().alarmReason);
}

void test_switching_profile_restarts_precooling_and_publishes_event() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ControlledRoom), authorizer, sink);
  controller.onInsideTemperature(20.0f, 0);
  controller.update(false, 0);
  TEST_ASSERT_EQUAL(1, sink.count(EventType::SafeRangeReached));
  controller.onCommand(thermo::makeCommand(CommandType::UseColdChain, "Serial"), 5000);
  TEST_ASSERT_TRUE(sink.contains(EventType::ProfileChanged, "COLD_CHAIN Serial"));
  controller.update(false, 5000);
  TEST_ASSERT_EQUAL(AlarmReason::Ok, controller.state().alarmReason);
  TEST_ASSERT_TRUE(controller.state().preCooling);
  TEST_ASSERT_TRUE(controller.state().fanOn);
  TEST_ASSERT_EQUAL_FLOAT(8.0f, controller.state().safeMaxC);
  controller.update(false, 5000 + 3600001);
  TEST_ASSERT_EQUAL(AlarmReason::TempHigh, controller.state().alarmReason);
}

void test_hot_ambient_raises_alarm_with_hysteresis() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ControlledRoom), authorizer, sink);
  controller.onInsideTemperature(20.0f, 0);
  controller.onAmbient(36.0f, 20.0f);
  controller.update(false, 0);
  TEST_ASSERT_EQUAL(AlarmReason::AmbientHot, controller.state().alarmReason);
  controller.onAmbient(34.0f, 20.0f);
  controller.update(false, 3500);
  TEST_ASSERT_EQUAL(AlarmReason::AmbientHot, controller.state().alarmReason);
  TEST_ASSERT_TRUE(sink.contains(EventType::AlarmRaised, "AMBIENT_HOT"));
  controller.onAmbient(32.0f, 20.0f);
  controller.update(false, 4000);
  TEST_ASSERT_EQUAL(AlarmReason::Ok, controller.state().alarmReason);
  controller.update(false, 7500);
  TEST_ASSERT_TRUE(sink.contains(EventType::AlarmCleared, "AMBIENT_HOT"));
}

void test_inside_temperature_alarm_outranks_hot_ambient() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ControlledRoom), authorizer, sink);
  controller.onInsideTemperature(14.0f, 0);
  controller.onAmbient(40.0f, 20.0f);
  controller.update(false, 0);
  TEST_ASSERT_EQUAL(AlarmReason::TempLow, controller.state().alarmReason);
}

void test_lock_command_locks_an_unlocked_door() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onCommand(thermo::makeCommand(CommandType::Unlock, "App/Ana"), 0);
  controller.update(false, 100);
  TEST_ASSERT_FALSE(controller.state().locked);
  controller.onCommand(thermo::makeCommand(CommandType::Lock, "App/Ana"), 200);
  controller.update(false, 300);
  TEST_ASSERT_TRUE(controller.state().locked);
  TEST_ASSERT_TRUE(sink.contains(EventType::Locked, "App/Ana"));
  controller.onCommand(thermo::makeCommand(CommandType::Lock, "App/Ana"), 400);
  TEST_ASSERT_EQUAL(2, sink.count(EventType::Locked));
}

void test_unsilence_brings_the_alarm_sound_back() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onInsideTemperature(1.0f, 0);
  controller.update(false, 5000);
  controller.onCommand(thermo::makeCommand(CommandType::Silence, "App/Ana"), 5000);
  controller.update(false, 5100);
  TEST_ASSERT_TRUE(controller.state().buzzerSilenced);
  controller.onCommand(thermo::makeCommand(CommandType::Unsilence, "App/Ana"), 6000);
  controller.update(false, 6100);
  TEST_ASSERT_FALSE(controller.state().buzzerSilenced);
  TEST_ASSERT_TRUE(sink.contains(EventType::BuzzerResumed, "App/Ana"));
}

void test_manual_fan_mode_overrides_and_expires() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onInsideTemperature(3.0f, 0);
  controller.update(false, 100);
  TEST_ASSERT_FALSE(controller.state().fanOn);
  controller.onCommand(thermo::makeCommand(CommandType::FanOn, "App/Ana"), 200);
  controller.update(false, 300);
  TEST_ASSERT_TRUE(controller.state().fanOn);
  TEST_ASSERT_EQUAL(thermo::FanMode::On, controller.state().fanMode);
  TEST_ASSERT_TRUE(sink.contains(EventType::FanModeChanged, "ON App/Ana"));
  controller.update(false, 200 + settings.control.manualFanMs);
  TEST_ASSERT_EQUAL(thermo::FanMode::Auto, controller.state().fanMode);
  TEST_ASSERT_FALSE(controller.state().fanOn);
}

void test_calibration_sets_the_empty_distance() {
  RecordingSink sink;
  ThermoSettings local = testSettings();
  ThermoController controller(local, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  feedDistance(controller, Compartment::Upper, 8.0f, 0);
  controller.update(false, 5000);
  TEST_ASSERT_TRUE(*controller.state().upperOccupancyPct > 0);
  controller.onCommand(thermo::makeCommand(CommandType::Calibrate, "App/Ana"), 5100);
  controller.update(false, 5200);
  TEST_ASSERT_EQUAL_FLOAT(8.0f, local.occupancy.upper.emptyDistanceCm);
  TEST_ASSERT_EQUAL(0, *controller.state().upperOccupancyPct);
  TEST_ASSERT_TRUE(sink.contains(EventType::SensorsCalibrated, "8.0 ? App/Ana"));
}

void test_calibration_rejects_a_reading_too_close() {
  RecordingSink sink;
  ThermoSettings local = testSettings();
  ThermoController controller(local, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  feedDistance(controller, Compartment::Upper, 5.0f, 0);
  controller.onCommand(thermo::makeCommand(CommandType::Calibrate, "App/Ana"), 5100);
  TEST_ASSERT_EQUAL_FLOAT(10.4f, local.occupancy.upper.emptyDistanceCm);
  TEST_ASSERT_TRUE(sink.contains(EventType::SensorsCalibrated, "? ? App/Ana"));
}

void test_custom_profile_sets_band_and_fan_thresholds() {
  RecordingSink sink;
  ThermoSettings local = testSettings();
  ThermoController controller(local, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  const auto insulin = thermo::makeProfile("p7k2", "Insulina", 2.0f, 12.0f);
  TEST_ASSERT_TRUE(insulin.has_value());
  controller.onCommand(thermo::makeProfileCommand(*insulin, "App/Ana"), 0);
  controller.update(false, 100);
  TEST_ASSERT_EQUAL_STRING("p7k2", controller.state().profile.id);
  TEST_ASSERT_EQUAL_FLOAT(12.0f, controller.state().safeMaxC);
  TEST_ASSERT_EQUAL_FLOAT(9.0f, local.temperature.fanOnC);
  TEST_ASSERT_EQUAL_FLOAT(7.0f, local.temperature.fanOffC);
  TEST_ASSERT_TRUE(sink.contains(EventType::ProfileChanged, "p7k2 App/Ana"));
}

void test_locate_beeps_for_a_while_and_reset_stats_clears_them() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  controller.onInsideTemperature(5.0f, 0);
  controller.onInsideTemperature(6.0f, 60000);
  controller.onCommand(thermo::makeCommand(CommandType::Locate, "App/Ana"), 60000);
  controller.update(false, 60000);
  TEST_ASSERT_TRUE(controller.state().locating);
  TEST_ASSERT_TRUE(controller.state().buzzerToneHz > 0);
  controller.update(false, 60000 + settings.control.locateMs);
  TEST_ASSERT_FALSE(controller.state().locating);
  controller.onCommand(thermo::makeCommand(CommandType::ResetStats, "App/Ana"), 61000);
  controller.update(false, 61000 + settings.control.locateMs);
  TEST_ASSERT_TRUE(sink.contains(EventType::StatsReset, "App/Ana"));
  TEST_ASSERT_EQUAL_FLOAT(6.0f, *controller.state().temperature.minC);
}

void test_invalid_profile_command_is_ignored() {
  RecordingSink sink;
  ThermoController controller(settings, thermo::builtinProfile(TemperatureProfile::ColdChain), authorizer, sink);
  thermo::Command command = thermo::makeCommand(CommandType::UseProfile, "App/Ana");
  controller.onCommand(command, 0);
  controller.update(false, 100);
  TEST_ASSERT_EQUAL_STRING("COLD_CHAIN", controller.state().profile.id);
  TEST_ASSERT_EQUAL(0, sink.count(EventType::ProfileChanged));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_start_publishes_system_started);
  RUN_TEST(test_lid_open_at_boot_is_not_forced);
  RUN_TEST(test_fan_runs_while_warm_and_stops_with_open_lid);
  RUN_TEST(test_authorized_card_unlocks_and_lid_closing_relocks);
  RUN_TEST(test_unknown_card_is_denied);
  RUN_TEST(test_repeated_card_read_is_ignored);
  RUN_TEST(test_remote_unlock_command);
  RUN_TEST(test_silence_command_mutes_active_alarm);
  RUN_TEST(test_missing_inside_reading_raises_sensor_fault);
  RUN_TEST(test_distance_ignored_with_open_lid);
  RUN_TEST(test_capacity_high_event);
  RUN_TEST(test_second_card_read_closes_the_door);
  RUN_TEST(test_item_removed_is_attributed_to_card_holder);
  RUN_TEST(test_item_added_after_forced_opening_has_unknown_user);
  RUN_TEST(test_small_occupancy_change_is_ignored);
  RUN_TEST(test_occupancy_averages_both_compartments);
  RUN_TEST(test_compartment_without_reading_is_left_out_of_the_average);
  RUN_TEST(test_item_removed_from_lower_compartment_is_reported);
  RUN_TEST(test_item_change_waits_for_a_full_median_window);
  RUN_TEST(test_reopening_before_settle_keeps_the_original_baseline);
  RUN_TEST(test_partial_window_does_not_raise_capacity);
  RUN_TEST(test_lock_command_locks_an_unlocked_door);
  RUN_TEST(test_unsilence_brings_the_alarm_sound_back);
  RUN_TEST(test_manual_fan_mode_overrides_and_expires);
  RUN_TEST(test_calibration_sets_the_empty_distance);
  RUN_TEST(test_calibration_rejects_a_reading_too_close);
  RUN_TEST(test_custom_profile_sets_band_and_fan_thresholds);
  RUN_TEST(test_invalid_profile_command_is_ignored);
  RUN_TEST(test_locate_beeps_for_a_while_and_reset_stats_clears_them);
  RUN_TEST(test_alarm_sound_follows_reason_and_silence);
  RUN_TEST(test_statistics_and_dew_point_are_exposed);
  RUN_TEST(test_controlled_room_profile_uses_its_own_band);
  RUN_TEST(test_switching_profile_restarts_precooling_and_publishes_event);
  RUN_TEST(test_hot_ambient_raises_alarm_with_hysteresis);
  RUN_TEST(test_inside_temperature_alarm_outranks_hot_ambient);
  return UNITY_END();
}
