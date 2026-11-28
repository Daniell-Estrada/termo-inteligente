#pragma once

#include <Preferences.h>

#include "event_sink.h"
#include "profiles.h"

namespace app {

class ProfileStore : public thermo::EventSink {
 public:
  explicit ProfileStore(thermo::TemperatureProfile fallback) : fallback_(fallback) {}

  thermo::TemperatureProfile load();
  void publish(const thermo::Event& event) override;

 private:
  thermo::TemperatureProfile fallback_;
  Preferences preferences_;
};

}
