#pragma once

#include <ctime>

#include <cstdint>
#include <optional>

namespace net {

constexpr time_t EPOCH_VALID_AFTER_S = 1700000000;

inline std::optional<uint64_t> epochNowMs() {
  const time_t now = time(nullptr);
  if (now < EPOCH_VALID_AFTER_S) return std::nullopt;
  return static_cast<uint64_t>(now) * 1000ULL;
}

}
