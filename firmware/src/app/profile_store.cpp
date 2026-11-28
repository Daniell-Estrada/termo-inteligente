#include "profile_store.h"

#include <cstring>

#include "text.h"

namespace app {

namespace {
constexpr const char* NAMESPACE = "thermo";
constexpr const char* PROFILE_KEY = "profile";
constexpr size_t CODE_SIZE = 24;
}

thermo::TemperatureProfile ProfileStore::load() {
  preferences_.begin(NAMESPACE, true);
  const String stored = preferences_.getString(PROFILE_KEY, "");
  preferences_.end();
  return thermo::parseProfile(stored.c_str()).value_or(fallback_);
}

void ProfileStore::publish(const thermo::Event& event) {
  if (event.type != thermo::EventType::ProfileChanged) return;
  char code[CODE_SIZE];
  thermo::copyText(code, sizeof(code), event.detail);
  if (char* separator = std::strchr(code, ' ')) *separator = '\0';
  if (!thermo::parseProfile(code)) return;
  preferences_.begin(NAMESPACE, false);
  preferences_.putString(PROFILE_KEY, code);
  preferences_.end();
}

}
