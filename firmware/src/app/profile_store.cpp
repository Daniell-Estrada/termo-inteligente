#include "profile_store.h"

#include <cstdlib>
#include <cstring>

#include "contract.h"
#include "text.h"

namespace app {

namespace {
constexpr const char* NAMESPACE = "thermo";
constexpr const char* LEGACY_PROFILE_KEY = "profile";
constexpr const char* PROFILE_KEY = "profile_v2";
constexpr const char* UPPER_EMPTY_KEY = "cal_upper";
constexpr const char* LOWER_EMPTY_KEY = "cal_lower";
constexpr const char* UNKNOWN_DISTANCE = "?";

std::optional<float> parseDistance(const char* token) {
  if (token == nullptr || std::strcmp(token, UNKNOWN_DISTANCE) == 0) return std::nullopt;
  char* end = nullptr;
  const float value = std::strtof(token, &end);
  if (end == token) return std::nullopt;
  return value;
}
}

thermo::Profile ProfileStore::load() {
  preferences_.begin(NAMESPACE, true);
  thermo::Profile stored{};
  const size_t read = preferences_.getBytes(PROFILE_KEY, &stored, sizeof(stored));
  const String legacy = preferences_.getString(LEGACY_PROFILE_KEY, "");
  preferences_.end();
  if (read == sizeof(stored)) {
    stored.id[sizeof(stored.id) - 1] = '\0';
    stored.name[sizeof(stored.name) - 1] = '\0';
    if (const std::optional<thermo::Profile> valid = thermo::makeProfile(stored.id, stored.name, stored.minC, stored.maxC)) {
      return *valid;
    }
  }
  if (const std::optional<thermo::Profile> builtin = thermo::findBuiltinProfile(legacy.c_str())) return *builtin;
  return thermo::builtinProfile(fallback_);
}

void ProfileStore::publish(const thermo::Event& event) {
  if (event.type == thermo::EventType::ProfileChanged) dirty_ = true;
}

void ProfileStore::saveIfChanged(const thermo::Profile& profile) {
  if (!dirty_) return;
  dirty_ = false;
  preferences_.begin(NAMESPACE, false);
  preferences_.putBytes(PROFILE_KEY, &profile, sizeof(profile));
  preferences_.end();
}

void CalibrationStore::apply(thermo::OccupancySettings& occupancy) {
  preferences_.begin(NAMESPACE, true);
  occupancy.upper.emptyDistanceCm = preferences_.getFloat(UPPER_EMPTY_KEY, occupancy.upper.emptyDistanceCm);
  occupancy.lower.emptyDistanceCm = preferences_.getFloat(LOWER_EMPTY_KEY, occupancy.lower.emptyDistanceCm);
  preferences_.end();
}

void CalibrationStore::publish(const thermo::Event& event) {
  if (event.type != thermo::EventType::SensorsCalibrated) return;
  char detail[thermo::EVENT_DETAIL_SIZE];
  thermo::copyText(detail, sizeof(detail), event.detail);
  char* context = nullptr;
  const std::optional<float> upper = parseDistance(strtok_r(detail, " ", &context));
  const std::optional<float> lower = parseDistance(strtok_r(nullptr, " ", &context));
  if (!upper && !lower) return;
  preferences_.begin(NAMESPACE, false);
  if (upper) preferences_.putFloat(UPPER_EMPTY_KEY, *upper);
  if (lower) preferences_.putFloat(LOWER_EMPTY_KEY, *lower);
  preferences_.end();
}

}
