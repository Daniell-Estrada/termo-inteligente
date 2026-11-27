#pragma once

#include <cstring>
#include <vector>

#include "event_sink.h"
#include "settings.h"

class RecordingSink : public thermo::EventSink {
 public:
  void publish(const thermo::Event& event) override { events.push_back(event); }

  size_t count(thermo::EventType type) const {
    size_t total = 0;
    for (const auto& event : events) total += event.type == type ? 1 : 0;
    return total;
  }

  bool contains(thermo::EventType type, const char* detail) const {
    for (const auto& event : events) {
      if (event.type == type && std::strcmp(event.detail, detail) == 0) return true;
    }
    return false;
  }

  std::vector<thermo::Event> events;
};

inline thermo::ThermoSettings testSettings() {
  thermo::ThermoSettings settings{};
  settings.occupancy.emptyDistanceCm = 10.4f;
  settings.occupancy.fullDistanceCm = 4.0f;
  return settings;
}
