#pragma once

#include <cstdint>
#include <optional>

#include "settings.h"

namespace thermo {

enum class TemperatureProfile : uint8_t {
  ColdChain,
  ControlledRoom,
};

TemperatureSettings settingsFor(TemperatureProfile profile);
const char* profileCode(TemperatureProfile profile);
std::optional<TemperatureProfile> parseProfile(const char* code);

}
