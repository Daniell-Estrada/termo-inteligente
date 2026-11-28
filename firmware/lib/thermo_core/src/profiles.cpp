#include "profiles.h"

#include <cctype>
#include <cmath>
#include <cstring>

#include "text.h"

namespace thermo {

namespace {
constexpr const char* COLD_CHAIN_CODE = "COLD_CHAIN";
constexpr const char* CONTROLLED_ROOM_CODE = "CONTROLLED_ROOM";
constexpr const char* COLD_CHAIN_NAME = "Refrigerado";
constexpr const char* CONTROLLED_ROOM_NAME = "Ambiente controlado";
constexpr float CUSTOM_FAN_ON_FRACTION = 0.7f;
constexpr float CUSTOM_FAN_OFF_FRACTION = 0.5f;
constexpr float HOT_AMBIENT_FAN_ADVANCE_C = 0.5f;

bool validId(const char* id) {
  if (id == nullptr || *id == '\0' || std::strlen(id) >= PROFILE_ID_SIZE) return false;
  for (const char* c = id; *c != '\0'; ++c) {
    if (!std::isalnum(static_cast<unsigned char>(*c)) && *c != '_') return false;
  }
  return true;
}

bool validName(const char* name) {
  return name != nullptr && *name != '\0' && std::strlen(name) < PROFILE_NAME_SIZE;
}
}

const char* profileCode(TemperatureProfile profile) {
  return profile == TemperatureProfile::ColdChain ? COLD_CHAIN_CODE : CONTROLLED_ROOM_CODE;
}

Profile builtinProfile(TemperatureProfile profile) {
  Profile result{};
  const bool coldChain = profile == TemperatureProfile::ColdChain;
  copyText(result.id, sizeof(result.id), profileCode(profile));
  copyText(result.name, sizeof(result.name), coldChain ? COLD_CHAIN_NAME : CONTROLLED_ROOM_NAME);
  result.minC = coldChain ? 2.0f : 15.0f;
  result.maxC = coldChain ? 8.0f : 25.0f;
  return result;
}

std::optional<Profile> findBuiltinProfile(const char* id) {
  if (id == nullptr) return std::nullopt;
  for (TemperatureProfile profile : {TemperatureProfile::ColdChain, TemperatureProfile::ControlledRoom}) {
    if (std::strcmp(id, profileCode(profile)) == 0) return builtinProfile(profile);
  }
  return std::nullopt;
}

bool isBuiltinProfile(const char* id) { return findBuiltinProfile(id).has_value(); }

std::optional<Profile> makeProfile(const char* id, const char* name, float minC, float maxC) {
  if (const std::optional<Profile> builtin = findBuiltinProfile(id)) return builtin;
  if (!validId(id) || !validName(name) || std::isnan(minC) || std::isnan(maxC)) return std::nullopt;
  if (minC < PROFILE_MIN_C || maxC > PROFILE_MAX_C || maxC - minC < PROFILE_MIN_SPAN_C) return std::nullopt;
  Profile profile{};
  copyText(profile.id, sizeof(profile.id), id);
  copyText(profile.name, sizeof(profile.name), name);
  profile.minC = minC;
  profile.maxC = maxC;
  return profile;
}

TemperatureSettings settingsFor(const Profile& profile) {
  TemperatureSettings settings{};
  if (std::strcmp(profile.id, COLD_CHAIN_CODE) == 0) return settings;
  if (std::strcmp(profile.id, CONTROLLED_ROOM_CODE) == 0) {
    settings.safeMinC = 15.0f;
    settings.safeMaxC = 25.0f;
    settings.fanOnC = 22.0f;
    settings.fanOffC = 20.0f;
    settings.fanOnWhenHotAmbientC = 21.5f;
    return settings;
  }
  const float span = profile.maxC - profile.minC;
  settings.safeMinC = profile.minC;
  settings.safeMaxC = profile.maxC;
  settings.fanOnC = profile.minC + span * CUSTOM_FAN_ON_FRACTION;
  settings.fanOffC = profile.minC + span * CUSTOM_FAN_OFF_FRACTION;
  settings.fanOnWhenHotAmbientC = settings.fanOnC - HOT_AMBIENT_FAN_ADVANCE_C;
  return settings;
}

}
