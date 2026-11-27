#include <unity.h>

#include "../support/recording_sink.h"
#include "thermo_controller.h"

using thermo::AlarmReason;
using thermo::AuthorizedCard;
using thermo::CardAuthorizer;
using thermo::CommandType;
using thermo::EventType;
using thermo::ThermoController;
using thermo::ThermoSettings;

static const AuthorizedCard CARDS[] = {{"D4459509", "Daniel"}};
static ThermoSettings settings;
static CardAuthorizer authorizer(CARDS, 1);

void setUp() { settings = testSettings(); }
void tearDown() {}

void test_start_publishes_system_started() {
  RecordingSink sink;
  ThermoController controller(settings, authorizer, sink);
  controller.start(false, 0);
  TEST_ASSERT_EQUAL(1, sink.count(EventType::SystemStarted));
  TEST_ASSERT_TRUE(controller.state().locked);
}

void test_lid_open_at_boot_is_not_forced() {
  RecordingSink sink;
  ThermoController controller(settings, authorizer, sink);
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
  ThermoController controller(settings, authorizer, sink);
  controller.onInsideTemperature(7.0f);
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
  ThermoController controller(settings, authorizer, sink);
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

void test_unknown_card_is_denied_with_low_tone() {
  RecordingSink sink;
  ThermoController controller(settings, authorizer, sink);
  controller.onCard("FFFFFFFF", 1000);
  controller.update(false, 1100);
  TEST_ASSERT_TRUE(sink.contains(EventType::AccessDenied, "FFFFFFFF"));
  TEST_ASSERT_EQUAL_UINT16(settings.alarm.deniedToneHz, controller.state().buzzerToneHz);
}

void test_repeated_card_read_is_ignored() {
  RecordingSink sink;
  ThermoController controller(settings, authorizer, sink);
  controller.onCard("FFFFFFFF", 1000);
  controller.onCard("FFFFFFFF", 1500);
  controller.onCard("FFFFFFFF", 4000);
  TEST_ASSERT_EQUAL(2, sink.count(EventType::AccessDenied));
}

void test_remote_unlock_command() {
  RecordingSink sink;
  ThermoController controller(settings, authorizer, sink);
  controller.onCommand(thermo::makeCommand(CommandType::Unlock, "App: Daniel"), 0);
  controller.update(false, 10);
  TEST_ASSERT_FALSE(controller.state().locked);
  TEST_ASSERT_TRUE(sink.contains(EventType::RemoteUnlock, "App: Daniel"));
  TEST_ASSERT_EQUAL_STRING("App: Daniel", controller.state().lastUser);
}

void test_silence_command_mutes_active_alarm() {
  RecordingSink sink;
  ThermoController controller(settings, authorizer, sink);
  controller.onInsideTemperature(1.0f);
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
  ThermoController controller(settings, authorizer, sink);
  controller.onInsideTemperature(5.0f);
  controller.onInsideTemperature(std::nullopt);
  controller.update(false, 1000);
  TEST_ASSERT_EQUAL(AlarmReason::SensorFault, controller.state().alarmReason);
  TEST_ASSERT_TRUE(controller.state().insideSensorFault);
}

void test_distance_ignored_with_open_lid() {
  RecordingSink sink;
  ThermoController controller(settings, authorizer, sink);
  controller.onDistance(7.2f);
  TEST_ASSERT_EQUAL(0, controller.state().occupancyPct);
  controller.update(false, 100);
  TEST_ASSERT_EQUAL(50, controller.state().occupancyPct);
  controller.update(true, 200);
  controller.update(true, 300);
  controller.onDistance(4.0f);
  controller.update(true, 400);
  TEST_ASSERT_EQUAL(50, controller.state().occupancyPct);
}

void test_capacity_high_event() {
  RecordingSink sink;
  ThermoController controller(settings, authorizer, sink);
  controller.onDistance(4.2f);
  TEST_ASSERT_TRUE(sink.contains(EventType::CapacityHigh, "96%"));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_start_publishes_system_started);
  RUN_TEST(test_lid_open_at_boot_is_not_forced);
  RUN_TEST(test_fan_runs_while_warm_and_stops_with_open_lid);
  RUN_TEST(test_authorized_card_unlocks_and_lid_closing_relocks);
  RUN_TEST(test_unknown_card_is_denied_with_low_tone);
  RUN_TEST(test_repeated_card_read_is_ignored);
  RUN_TEST(test_remote_unlock_command);
  RUN_TEST(test_silence_command_mutes_active_alarm);
  RUN_TEST(test_missing_inside_reading_raises_sensor_fault);
  RUN_TEST(test_distance_ignored_with_open_lid);
  RUN_TEST(test_capacity_high_event);
  return UNITY_END();
}
