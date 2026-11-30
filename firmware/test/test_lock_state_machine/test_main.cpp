#include <unity.h>

#include "../support/recording_sink.h"
#include "lock_state_machine.h"

using thermo::AccessSettings;
using thermo::EventType;
using thermo::LockStateMachine;

static AccessSettings settings;

void setUp() { settings = AccessSettings{}; }
void tearDown() {}

void test_starts_locked_and_closed() {
  RecordingSink sink;
  LockStateMachine lock(settings, sink);
  TEST_ASSERT_TRUE(lock.locked());
  TEST_ASSERT_FALSE(lock.lidOpen());
}

void test_opening_without_unlock_is_forced() {
  RecordingSink sink;
  LockStateMachine lock(settings, sink);
  lock.updateLid(true, 100);
  TEST_ASSERT_TRUE(lock.openedWithoutPermission());
  TEST_ASSERT_EQUAL(1, sink.count(EventType::DoorForced));
}

void test_authorized_opening_records_user() {
  RecordingSink sink;
  LockStateMachine lock(settings, sink);
  lock.unlock("Daniel", 0);
  lock.updateLid(true, 2000);
  TEST_ASSERT_FALSE(lock.openedWithoutPermission());
  TEST_ASSERT_TRUE(sink.contains(EventType::DoorOpened, "Daniel"));
}

void test_unlock_expires_when_lid_stays_closed() {
  RecordingSink sink;
  LockStateMachine lock(settings, sink);
  lock.unlock("Daniel", 0);
  lock.updateLid(false, 10000);
  TEST_ASSERT_FALSE(lock.locked());
  lock.updateLid(false, 10001);
  TEST_ASSERT_TRUE(lock.locked());
  TEST_ASSERT_EQUAL(1, sink.count(EventType::Locked));
}

void test_unlock_does_not_expire_while_lid_open() {
  RecordingSink sink;
  LockStateMachine lock(settings, sink);
  lock.unlock("Daniel", 0);
  lock.updateLid(true, 1000);
  lock.updateLid(true, 50000);
  TEST_ASSERT_FALSE(lock.locked());
}

void test_closing_lid_locks_again() {
  RecordingSink sink;
  LockStateMachine lock(settings, sink);
  lock.unlock("Daniel", 0);
  lock.updateLid(true, 1000);
  lock.updateLid(false, 5000);
  TEST_ASSERT_TRUE(lock.locked());
  TEST_ASSERT_EQUAL(1, sink.count(EventType::DoorClosed));
  TEST_ASSERT_EQUAL(1, sink.count(EventType::Locked));
}

void test_remaining_unlock_time() {
  RecordingSink sink;
  LockStateMachine lock(settings, sink);
  lock.unlock("Daniel", 0);
  TEST_ASSERT_EQUAL_UINT32(7000, lock.unlockRemainingMs(3000));
  TEST_ASSERT_EQUAL_UINT32(0, lock.unlockRemainingMs(20000));
}

void test_lid_open_duration() {
  RecordingSink sink;
  LockStateMachine lock(settings, sink);
  lock.updateLid(true, 1000);
  TEST_ASSERT_EQUAL_UINT32(4000, lock.lidOpenForMs(5000));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_starts_locked_and_closed);
  RUN_TEST(test_opening_without_unlock_is_forced);
  RUN_TEST(test_authorized_opening_records_user);
  RUN_TEST(test_unlock_expires_when_lid_stays_closed);
  RUN_TEST(test_unlock_does_not_expire_while_lid_open);
  RUN_TEST(test_closing_lid_locks_again);
  RUN_TEST(test_remaining_unlock_time);
  RUN_TEST(test_lid_open_duration);
  return UNITY_END();
}
