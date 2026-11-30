#pragma once

#include <array>
#include <cstddef>

#include "contract.h"

namespace thermo {

class EventSink {
 public:
  virtual ~EventSink() = default;
  virtual void publish(const Event& event) = 0;
};

template <size_t N>
class EventFanOut : public EventSink {
 public:
  explicit EventFanOut(std::array<EventSink*, N> sinks) : sinks_(sinks) {}

  void publish(const Event& event) override {
    for (EventSink* sink : sinks_) {
      if (sink != nullptr) sink->publish(event);
    }
  }

 private:
  std::array<EventSink*, N> sinks_;
};

}
