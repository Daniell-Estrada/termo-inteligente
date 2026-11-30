#pragma once

#include <Preferences.h>

#include "event_sink.h"
#include "profiles.h"
#include "settings.h"

namespace app {

class ProfileStore : public thermo::EventSink {
 public:
  explicit ProfileStore(thermo::TemperatureProfile fallback) : fallback_(fallback) {}

  thermo::Profile load();
  void publish(const thermo::Event& event) override;
  void saveIfChanged(const thermo::Profile& profile);

 private:
  thermo::TemperatureProfile fallback_;
  Preferences preferences_;
  bool dirty_ = false;
};

class CalibrationStore : public thermo::EventSink {
 public:
  void apply(thermo::OccupancySettings& occupancy);
  void publish(const thermo::Event& event) override;

 private:
  Preferences preferences_;
};

}
