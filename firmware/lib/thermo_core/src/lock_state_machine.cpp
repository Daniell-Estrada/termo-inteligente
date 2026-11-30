#include "lock_state_machine.h"

#include "text.h"

namespace thermo {

LockStateMachine::LockStateMachine(const AccessSettings& settings, EventSink& events)
    : settings_(settings), events_(events) {}

void LockStateMachine::unlock(const char* user, uint32_t nowMs) {
  copyText(lastUser_, sizeof(lastUser_), user);
  unlocked_ = true;
  unlockedAtMs_ = nowMs;
}

bool LockStateMachine::lockBy(const char* user) {
  if (!unlocked_) return false;
  unlocked_ = false;
  copyText(lastUser_, sizeof(lastUser_), user);
  events_.publish(makeEvent(EventType::Locked, user));
  return true;
}

void LockStateMachine::lock() {
  if (!unlocked_) return;
  unlocked_ = false;
  events_.publish(makeEvent(EventType::Locked));
}

void LockStateMachine::updateLid(bool lidOpen, uint32_t nowMs) {
  if (lidOpen && !lidOpen_) {
    lidOpen_ = true;
    lidOpenedAtMs_ = nowMs;
    authorizedOpening_ = unlocked_;
    events_.publish(authorizedOpening_ ? makeEvent(EventType::DoorOpened, lastUser_) : makeEvent(EventType::DoorForced));
  } else if (!lidOpen && lidOpen_) {
    lidOpen_ = false;
    events_.publish(makeEvent(EventType::DoorClosed));
    lock();
  }
  if (unlocked_ && !lidOpen_ && nowMs - unlockedAtMs_ > settings_.unlockWindowMs) lock();
}

void LockStateMachine::assumeLid(bool lidOpen, uint32_t nowMs) {
  lidOpen_ = lidOpen;
  authorizedOpening_ = true;
  lidOpenedAtMs_ = nowMs;
}

uint32_t LockStateMachine::unlockRemainingMs(uint32_t nowMs) const {
  if (!unlocked_ || lidOpen_) return 0;
  const uint32_t elapsed = nowMs - unlockedAtMs_;
  return elapsed >= settings_.unlockWindowMs ? 0 : settings_.unlockWindowMs - elapsed;
}

}
