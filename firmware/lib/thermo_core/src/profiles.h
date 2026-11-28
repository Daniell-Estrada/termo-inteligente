#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "settings.h"

namespace thermo {

enum class TemperatureProfile : uint8_t {
  ColdChain,
  ControlledRoom,
};

constexpr size_t PROFILE_ID_SIZE = 16;
constexpr size_t PROFILE_NAME_SIZE = 48;
constexpr float PROFILE_MIN_C = -10.0f;
constexpr float PROFILE_MAX_C = 40.0f;
constexpr float PROFILE_MIN_SPAN_C = 2.0f;

struct Profile {
  char id[PROFILE_ID_SIZE];
  char name[PROFILE_NAME_SIZE];
  float minC;
  float maxC;
};

Profile builtinProfile(TemperatureProfile profile);
std::optional<Profile> makeProfile(const char* id, const char* name, float minC, float maxC);
std::optional<Profile> findBuiltinProfile(const char* id);
bool isBuiltinProfile(const char* id);
TemperatureSettings settingsFor(const Profile& profile);
const char* profileCode(TemperatureProfile profile);

}
