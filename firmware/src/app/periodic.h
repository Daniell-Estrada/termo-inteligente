#pragma once

#include <cstdint>

namespace app {

class Periodic {
 public:
  explicit Periodic(uint32_t periodMs) : periodMs_(periodMs) {}

  bool due(uint32_t nowMs) {
    if (started_ && nowMs - lastMs_ < periodMs_) return false;
    started_ = true;
    lastMs_ = nowMs;
    return true;
  }

 private:
  uint32_t periodMs_;
  uint32_t lastMs_ = 0;
  bool started_ = false;
};

}
