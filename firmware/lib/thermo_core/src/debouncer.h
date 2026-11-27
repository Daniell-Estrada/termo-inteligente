#pragma once

#include <cstdint>

namespace thermo {

class Debouncer {
 public:
  explicit Debouncer(uint32_t stableMs) : stableMs_(stableMs) {}

  bool update(bool raw, uint32_t nowMs) {
    if (raw != candidate_) {
      candidate_ = raw;
      changedAtMs_ = nowMs;
    }
    if (nowMs - changedAtMs_ > stableMs_) stable_ = candidate_;
    return stable_;
  }

  void reset(bool value, uint32_t nowMs) {
    candidate_ = stable_ = value;
    changedAtMs_ = nowMs;
  }

  bool value() const { return stable_; }

 private:
  uint32_t stableMs_;
  bool candidate_ = false;
  bool stable_ = false;
  uint32_t changedAtMs_ = 0;
};

}
