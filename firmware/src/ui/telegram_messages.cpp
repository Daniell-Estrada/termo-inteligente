#include "telegram_messages.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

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

struct Compact {
  explicit Compact(float value) {
    std::snprintf(text, sizeof(text), "%.1f", static_cast<double>(value));
    const size_t length = std::strlen(text);
    if (length > 2 && std::strcmp(text + length - 2, ".0") == 0) text[length - 2] = '\0';
  }
  char text[12];
};

void formatProfileLabel(const thermo::Profile& profile, char* buffer, size_t capacity) {
  std::snprintf(buffer, capacity, es::telegram::PROFILE_LABEL_FORMAT, profile.name, Compact(profile.minC).text,
                Compact(profile.maxC).text);
}

std::optional<float> insideOf(const thermo::ThermoState& state) {
  return state.insideSensorFault ? std::nullopt : state.insideC;
}

void formatCompartment(char* buffer, size_t capacity, std::optional<int> percent) {
  if (percent) {
    std::snprintf(buffer, capacity, es::telegram::STATUS_COMPARTMENT_FORMAT, *percent);
  } else {
    thermo::copyText(buffer, capacity, es::telegram::STATUS_COMPARTMENT_UNKNOWN);
  }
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

namespace {

constexpr const char* APP_SOURCE_PREFIX = "App/";
constexpr const char* SERIAL_SOURCE = "Serial";

bool fromTelegram(const char* source) { return std::strcmp(source, es::telegram::SOURCE_NAME) == 0; }

void describeSource(const char* source, char* buffer, size_t capacity) {
  const size_t prefixLength = std::strlen(APP_SOURCE_PREFIX);
  if (std::strncmp(source, APP_SOURCE_PREFIX, prefixLength) == 0) {
    std::snprintf(buffer, capacity, es::telegram::SOURCE_APP_FORMAT, source + prefixLength);
  } else if (std::strcmp(source, SERIAL_SOURCE) == 0) {
    thermo::copyText(buffer, capacity, es::telegram::SOURCE_SERIAL);
  } else {
    thermo::copyText(buffer, capacity, source);
  }
}

const char* compartmentPhrase(const char* code, bool added) {
  namespace t = es::telegram;
  if (std::strcmp(code, thermo::compartmentCode(thermo::Compartment::Upper)) == 0) {
    return added ? t::ITEM_INTO_UPPER : t::ITEM_IN_UPPER;
  }
  if (std::strcmp(code, thermo::compartmentCode(thermo::Compartment::Lower)) == 0) {
    return added ? t::ITEM_INTO_LOWER : t::ITEM_IN_LOWER;
  }
  return nullptr;
}

bool describeItemChange(const char* rawDetail, bool added, char* buffer, size_t capacity) {
  char detail[thermo::EVENT_DETAIL_SIZE];
  thermo::copyText(detail, sizeof(detail), rawDetail);
  const char* where = "";
  if (char* last = std::strrchr(detail, ' ')) {
    if (const char* phrase = compartmentPhrase(last + 1, added)) {
      where = phrase;
      *last = '\0';
    }
  }
  const char* space = std::strrchr(detail, ' ');
  if (space == nullptr) return false;
  char person[thermo::EVENT_DETAIL_SIZE];
  thermo::copyText(person, std::min(sizeof(person), static_cast<size_t>(space - detail) + 1), detail);
  const int amount = std::abs(std::atoi(space + 1));
  const char* who = std::strcmp(person, "?") == 0 ? es::telegram::UNKNOWN_PERSON : person;
  std::snprintf(buffer, capacity, added ? es::telegram::ITEM_ADDED_BY_FORMAT : es::telegram::ITEM_REMOVED_BY_FORMAT, who,
                where, amount);
  return true;
}

bool splitSource(const char* detail, char* head, size_t capacity, const char** source) {
  const char* space = std::strchr(detail, ' ');
  thermo::copyText(head, space ? std::min(capacity, static_cast<size_t>(space - detail) + 1) : capacity, detail);
  *source = space ? space + 1 : "";
  return !fromTelegram(*source);
}

bool describeProfileChange(const char* detail, const thermo::ThermoState& state, char* buffer, size_t capacity) {
  char id[thermo::EVENT_DETAIL_SIZE];
  const char* source = "";
  if (!splitSource(detail, id, sizeof(id), &source)) return false;
  char who[thermo::EVENT_DETAIL_SIZE * 2];
  describeSource(source, who, sizeof(who));
  char label[thermo::PROFILE_NAME_SIZE + 32];
  if (std::strcmp(id, state.profile.id) == 0) {
    formatProfileLabel(state.profile, label, sizeof(label));
  } else {
    thermo::copyText(label, sizeof(label), id);
  }
  std::snprintf(buffer, capacity, es::telegram::PROFILE_CHANGED_BY_FORMAT, label, who);
  return true;
}

bool describeFanMode(const char* detail, char* buffer, size_t capacity) {
  namespace t = es::telegram;
  char mode[thermo::EVENT_DETAIL_SIZE];
  const char* source = "";
  if (!splitSource(detail, mode, sizeof(mode), &source)) return false;
  if (*source == '\0') {
    thermo::copyText(buffer, capacity, t::FAN_MODE_EXPIRED);
    return true;
  }
  const char* label = std::strcmp(mode, "ON") == 0    ? t::FAN_MODE_ON
                      : std::strcmp(mode, "OFF") == 0 ? t::FAN_MODE_OFF
                                                      : t::FAN_MODE_AUTO;
  char who[thermo::EVENT_DETAIL_SIZE * 2];
  describeSource(source, who, sizeof(who));
  std::snprintf(buffer, capacity, t::FAN_MODE_FORMAT, label, who);
  return true;
}

bool describeCalibration(const char* detail, char* buffer, size_t capacity) {
  namespace t = es::telegram;
  char text[thermo::EVENT_DETAIL_SIZE];
  thermo::copyText(text, sizeof(text), detail);
  char* context = nullptr;
  const char* upper = strtok_r(text, " ", &context);
  const char* lower = strtok_r(nullptr, " ", &context);
  const char* source = strtok_r(nullptr, "", &context);
  if (upper == nullptr || lower == nullptr) return false;
  if (source == nullptr) source = "";
  char who[thermo::EVENT_DETAIL_SIZE * 2];
  describeSource(source, who, sizeof(who));
  const bool failed = std::strcmp(upper, "?") == 0 && std::strcmp(lower, "?") == 0;
  if (failed) {
    std::snprintf(buffer, capacity, t::CALIBRATION_FAILED_FORMAT, who);
    return true;
  }
  std::snprintf(buffer, capacity, t::CALIBRATED_FORMAT, who, std::strcmp(upper, "?") == 0 ? t::NOT_CALIBRATED : upper,
                std::strcmp(lower, "?") == 0 ? t::NOT_CALIBRATED : lower);
  return true;
}

bool describeFromSource(const char* format, const char* source, char* buffer, size_t capacity) {
  if (fromTelegram(source)) return false;
  char who[thermo::EVENT_DETAIL_SIZE * 2];
  describeSource(source, who, sizeof(who));
  std::snprintf(buffer, capacity, format, who);
  return true;
}

}

bool telegramNotification(const thermo::Event& event, const thermo::ThermoState& state, char* buffer,
                          size_t capacity) {
  namespace t = es::telegram;
  char who[thermo::EVENT_DETAIL_SIZE * 2];
  switch (event.type) {
    case thermo::EventType::AccessGranted:
      std::snprintf(buffer, capacity, t::ACCESS_GRANTED_FORMAT, event.detail);
      return true;
    case thermo::EventType::AccessDenied:
      std::snprintf(buffer, capacity, t::ACCESS_DENIED_FORMAT, event.detail);
      return true;
    case thermo::EventType::RemoteUnlock:
      if (fromTelegram(event.detail)) return false;
      describeSource(event.detail, who, sizeof(who));
      std::snprintf(buffer, capacity, t::REMOTE_UNLOCK_FORMAT, who);
      return true;
    case thermo::EventType::BuzzerSilenced:
      if (fromTelegram(event.detail)) return false;
      describeSource(event.detail, who, sizeof(who));
      std::snprintf(buffer, capacity, t::BUZZER_SILENCED_FORMAT, who);
      return true;
    case thermo::EventType::ProfileChanged:
      return describeProfileChange(event.detail, state, buffer, capacity);
    case thermo::EventType::FanModeChanged:
      return describeFanMode(event.detail, buffer, capacity);
    case thermo::EventType::SensorsCalibrated:
      return describeCalibration(event.detail, buffer, capacity);
    case thermo::EventType::BuzzerResumed:
      return describeFromSource(t::BUZZER_RESUMED_FORMAT, event.detail, buffer, capacity);
    case thermo::EventType::StatsReset:
      return describeFromSource(t::STATS_RESET_FORMAT, event.detail, buffer, capacity);
    case thermo::EventType::RebootRequested:
      return describeFromSource(t::REBOOT_FORMAT, event.detail, buffer, capacity);
    case thermo::EventType::DoorForced:
      thermo::copyText(buffer, capacity, t::DOOR_FORCED);
      return true;
    case thermo::EventType::SafeRangeReached:
      std::snprintf(buffer, capacity, t::SAFE_RANGE_REACHED, static_cast<double>(state.safeMinC),
                    static_cast<double>(state.safeMaxC));
      return true;
    case thermo::EventType::ItemRemoved:
      return describeItemChange(event.detail, false, buffer, capacity);
    case thermo::EventType::ItemAdded:
      return describeItemChange(event.detail, true, buffer, capacity);
    case thermo::EventType::SelfTest:
      std::snprintf(buffer, capacity, t::SELF_TEST_FORMAT, event.detail);
      return true;
    case thermo::EventType::CapacityHigh:
      std::snprintf(buffer, capacity, t::CAPACITY_HIGH_FORMAT, event.detail);
      return true;
    case thermo::EventType::AlarmRaised: {
      const Temperature inside(insideOf(state));
      const Temperature ambient(ambientOf(state));
      std::snprintf(buffer, capacity, t::ALARM_RAISED_FORMAT, alarmSentenceFromCode(event.detail), inside.text,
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
  char upper[16];
  char lower[16];
  formatCompartment(upper, sizeof(upper), state.upperOccupancyPct);
  formatCompartment(lower, sizeof(lower), state.lowerOccupancyPct);
  message.add(t::STATUS_OCCUPANCY_FORMAT, state.occupancyPct, upper, lower);
  message.add(t::STATUS_LID_FORMAT, state.lidOpen ? t::OPEN : t::CLOSED, state.locked ? t::LOCKED : t::UNLOCKED);
  message.add(state.fanMode == thermo::FanMode::Auto ? t::STATUS_FAN_FORMAT : t::STATUS_FAN_MANUAL_FORMAT,
              state.fanOn ? t::ON : t::OFF);
  char profile[thermo::PROFILE_NAME_SIZE + 32];
  formatProfileLabel(state.profile, profile, sizeof(profile));
  message.add(t::STATUS_PROFILE_FORMAT, profile);
  message.add(t::STATUS_IN_RANGE_FORMAT, static_cast<double>(state.temperature.timeInRangePct));
  if (state.alarmReason != thermo::AlarmReason::Ok) {
    message.add(t::STATUS_ALARM_FORMAT, alarmSentence(state.alarmReason));
  } else {
    message.add("%s", t::STATUS_NO_ALARM);
  }
}

}
