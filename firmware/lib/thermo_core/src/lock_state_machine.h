#pragma once

#include <cstdint>

#include "contract.h"
#include "event_sink.h"
#include "settings.h"

namespace thermo {

class LockStateMachine {
 public:
  LockStateMachine(const AccessSettings& settings, EventSink& events);

  void unlock(const char* user, uint32_t nowMs);
  bool lockBy(const char* user);
  void updateLid(bool lidOpen, uint32_t nowMs);
  void assumeLid(bool lidOpen, uint32_t nowMs);

  bool locked() const { return !unlocked_; }
  bool lidOpen() const { return lidOpen_; }
  bool openedWithoutPermission() const { return lidOpen_ && !authorizedOpening_; }
  uint32_t lidOpenForMs(uint32_t nowMs) const { return lidOpen_ ? nowMs - lidOpenedAtMs_ : 0; }
  uint32_t unlockRemainingMs(uint32_t nowMs) const;
  const char* lastUser() const { return lastUser_; }

 private:
  void lock();

  const AccessSettings& settings_;
  EventSink& events_;
  bool unlocked_ = false;
  bool lidOpen_ = false;
  bool authorizedOpening_ = false;
  uint32_t unlockedAtMs_ = 0;
  uint32_t lidOpenedAtMs_ = 0;
  char lastUser_[COMMAND_SOURCE_SIZE] = "-";
};

}
