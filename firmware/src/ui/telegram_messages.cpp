#include "telegram_messages.h"

#include <algorithm>
#include <cstdio>

#include "labels.h"
#include "strings_es.h"
#include "text.h"

namespace ui {

namespace {

struct Temperature {
  explicit Temperature(std::optional<float> celsius) {
    if (celsius) {
      std::snprintf(text, sizeof(text), "%.1f", static_cast<double>(*celsius));
    } else {
      thermo::copyText(text, sizeof(text), es::telegram::UNKNOWN_VALUE);
    }
  }
  char text[12];
};

std::optional<float> insideOf(const thermo::ThermoState& state) {
  return state.insideSensorFault ? std::nullopt : state.insideC;
}

std::optional<float> ambientOf(const thermo::ThermoState& state) {
  return state.ambient ? std::optional<float>(state.ambient->temperatureC) : std::nullopt;
}

class MessageBuilder {
 public:
  MessageBuilder(char* buffer, size_t capacity) : buffer_(buffer), capacity_(capacity) { buffer_[0] = '\0'; }

  template <typename... Args>
  void add(const char* format, Args... args) {
    if (length_ + 1 >= capacity_) return;
    const int written = std::snprintf(buffer_ + length_, capacity_ - length_, format, args...);
    if (written < 0) return;
    length_ = std::min(capacity_ - 1, length_ + static_cast<size_t>(written));
  }

 private:
  char* buffer_;
  size_t capacity_;
  size_t length_ = 0;
};

}

bool telegramNotification(const thermo::Event& event, const thermo::ThermoState& state, char* buffer,
                          size_t capacity) {
  namespace t = es::telegram;
  switch (event.type) {
    case thermo::EventType::AccessGranted:
      std::snprintf(buffer, capacity, t::ACCESS_GRANTED_FORMAT, event.detail);
      return true;
    case thermo::EventType::AccessDenied:
      std::snprintf(buffer, capacity, t::ACCESS_DENIED_FORMAT, event.detail);
      return true;
    case thermo::EventType::RemoteUnlock:
      std::snprintf(buffer, capacity, t::REMOTE_UNLOCK_FORMAT, event.detail);
      return true;
    case thermo::EventType::DoorForced:
      thermo::copyText(buffer, capacity, t::DOOR_FORCED);
      return true;
    case thermo::EventType::SafeRangeReached:
      std::snprintf(buffer, capacity, t::SAFE_RANGE_REACHED, static_cast<double>(state.safeMinC),
                    static_cast<double>(state.safeMaxC));
      return true;
    case thermo::EventType::ItemRemoved:
      std::snprintf(buffer, capacity, t::ITEM_REMOVED_FORMAT, event.detail);
      return true;
    case thermo::EventType::ItemAdded:
      std::snprintf(buffer, capacity, t::ITEM_ADDED_FORMAT, event.detail);
      return true;
    case thermo::EventType::ProfileChanged:
      std::snprintf(buffer, capacity, t::PROFILE_CHANGED_FORMAT, profileTelegramLabel(state.profile));
      return true;
    case thermo::EventType::SelfTest:
      std::snprintf(buffer, capacity, t::SELF_TEST_FORMAT, event.detail);
      return true;
    case thermo::EventType::CapacityHigh:
      std::snprintf(buffer, capacity, t::CAPACITY_HIGH_FORMAT, event.detail);
      return true;
    case thermo::EventType::AlarmRaised: {
      const Temperature inside(insideOf(state));
      const Temperature ambient(ambientOf(state));
      std::snprintf(buffer, capacity, t::ALARM_RAISED_FORMAT, alarmLabelFromCode(event.detail), inside.text,
                    ambient.text, state.lidOpen ? t::OPEN : t::CLOSED);
      return true;
    }
    case thermo::EventType::AlarmCleared: {
      const Temperature inside(insideOf(state));
      std::snprintf(buffer, capacity, t::ALARM_CLEARED_FORMAT, inside.text);
      return true;
    }
    default:
      return false;
  }
}

void telegramStatus(const thermo::ThermoState& state, char* buffer, size_t capacity) {
  namespace t = es::telegram;
  MessageBuilder message(buffer, capacity);
  if (const std::optional<float> inside = insideOf(state)) {
    message.add(t::STATUS_INSIDE_FORMAT, static_cast<double>(*inside), static_cast<double>(state.safeMinC),
                static_cast<double>(state.safeMaxC));
  } else {
    message.add(t::STATUS_INSIDE_UNKNOWN, static_cast<double>(state.safeMinC), static_cast<double>(state.safeMaxC));
  }
  if (state.ambient) {
    message.add(t::STATUS_AMBIENT_FORMAT, static_cast<double>(state.ambient->temperatureC),
                static_cast<double>(state.ambient->humidityPct));
  } else {
    message.add("%s", t::STATUS_AMBIENT_UNKNOWN);
  }
  message.add(t::STATUS_OCCUPANCY_FORMAT, state.occupancyPct);
  message.add(t::STATUS_LID_FORMAT, state.lidOpen ? t::OPEN : t::CLOSED, state.locked ? t::LOCKED : t::UNLOCKED);
  message.add(t::STATUS_FAN_FORMAT, state.fanOn ? t::ON : t::OFF);
  if (state.alarmReason != thermo::AlarmReason::Ok) {
    message.add(t::STATUS_ALARM_FORMAT, alarmLabel(state.alarmReason));
  } else {
    message.add("%s", t::STATUS_NO_ALARM);
  }
}

}
