#include "profiles.h"

#include <cstring>

namespace thermo {

namespace {
constexpr const char* COLD_CHAIN_CODE = "COLD_CHAIN";
constexpr const char* CONTROLLED_ROOM_CODE = "CONTROLLED_ROOM";
}

TemperatureSettings settingsFor(TemperatureProfile profile) {
  TemperatureSettings settings{};
  if (profile == TemperatureProfile::ControlledRoom) {
    settings.safeMinC = 15.0f;
    settings.safeMaxC = 25.0f;
    settings.fanOnC = 22.0f;
    settings.fanOffC = 20.0f;
    settings.fanOnWhenHotAmbientC = 21.5f;
  }
  return settings;
}

const char* profileCode(TemperatureProfile profile) {
  return profile == TemperatureProfile::ColdChain ? COLD_CHAIN_CODE : CONTROLLED_ROOM_CODE;
}

std::optional<TemperatureProfile> parseProfile(const char* code) {
  if (code == nullptr) return std::nullopt;
  if (std::strcmp(code, COLD_CHAIN_CODE) == 0) return TemperatureProfile::ColdChain;
  if (std::strcmp(code, CONTROLLED_ROOM_CODE) == 0) return TemperatureProfile::ControlledRoom;
  return std::nullopt;
}

}
