#include "dashboard.h"

#include <Arduino.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "icons.h"
#include "labels.h"
#include "strings_es.h"
#include "text.h"

namespace ui {

namespace {

namespace s = es::oled;
constexpr int16_t ITEM_TEXT_X = 40;
constexpr size_t ITEM_NAME_CHARS = 14;
using icons::OFF;
using icons::ON;

constexpr int PAGE_COUNT = 5;
constexpr int16_t CHAR_WIDTH_PX = 6;
constexpr int16_t HEADER_LINE_Y = 10;
constexpr float GAUGE_MARGIN_BELOW_C = 4.0f;
constexpr float GAUGE_MARGIN_ABOVE_C = 6.0f;
constexpr uint32_t FRAME_MS = 100;
constexpr uint32_t BLINK_MS = 400;
constexpr float RAD_PER_FRAME = 0.45f;
constexpr size_t LINE = 48;
constexpr size_t TEMPERATURE_TEXT = 12;
constexpr int16_t PADLOCK_TOP = 26;
constexpr int16_t PADLOCK_LIFT = 5;

bool blinkOn(uint32_t nowMs) { return (nowMs / BLINK_MS) % 2 == 0; }

float frameAngle(uint32_t nowMs) { return static_cast<float>(nowMs / FRAME_MS) * RAD_PER_FRAME; }

void formatTemperature(char* buffer, size_t capacity, const thermo::ThermoState& state) {
  if (state.insideC && !state.insideSensorFault) {
    std::snprintf(buffer, capacity, s::TEMPERATURE_FORMAT, static_cast<double>(*state.insideC));
  } else {
    thermo::copyText(buffer, capacity, s::TEMPERATURE_UNKNOWN);
  }
}

Dashboard::ItemChange parseItemChange(const char* detail) {
  Dashboard::ItemChange change{};
  change.compartment = thermo::Compartment::Upper;
  char text[thermo::EVENT_DETAIL_SIZE];
  thermo::copyText(text, sizeof(text), detail);
  char* last = std::strrchr(text, ' ');
  if (last != nullptr && std::strcmp(last + 1, thermo::compartmentCode(thermo::Compartment::Lower)) == 0) {
    change.compartment = thermo::Compartment::Lower;
    *last = '\0';
  } else if (last != nullptr && std::strcmp(last + 1, thermo::compartmentCode(thermo::Compartment::Upper)) == 0) {
    *last = '\0';
  }
  char* amount = std::strrchr(text, ' ');
  if (amount != nullptr) {
    change.deltaPct = std::atoi(amount + 1);
    *amount = '\0';
  }
  thermo::copyText(change.who, sizeof(change.who), std::strcmp(text, "?") == 0 ? s::ITEM_UNKNOWN_PERSON : text);
  return change;
}

void asciiFold(const char* text, char* buffer, size_t capacity) {
  struct Fold {
    const char* utf8;
    char ascii;
  };
  static constexpr Fold FOLDS[] = {{"á", 'a'}, {"é", 'e'}, {"í", 'i'}, {"ó", 'o'}, {"ú", 'u'}, {"ü", 'u'},
                                   {"ñ", 'n'}, {"Á", 'A'}, {"É", 'E'}, {"Í", 'I'}, {"Ó", 'O'}, {"Ú", 'U'},
                                   {"Ñ", 'N'}, {"°", 'o'}};
  size_t length = 0;
  for (const char* c = text; *c != '\0' && length + 1 < capacity;) {
    const unsigned char current = static_cast<unsigned char>(*c);
    if (current < 0x80) {
      buffer[length++] = *c++;
      continue;
    }
    char replacement = '?';
    size_t skip = 1;
    for (const Fold& fold : FOLDS) {
      const size_t size = std::strlen(fold.utf8);
      if (std::strncmp(c, fold.utf8, size) == 0) {
        replacement = fold.ascii;
        skip = size;
        break;
      }
    }
    if (skip == 1) {
      while ((static_cast<unsigned char>(c[skip]) & 0xC0) == 0x80) ++skip;
    }
    buffer[length++] = replacement;
    c += skip;
  }
  buffer[length] = '\0';
}

const char* fanModeLabel(const char* detail) {
  if (std::strncmp(detail, "ON", 2) == 0) return s::FAN_ON;
  if (std::strncmp(detail, "OFF", 3) == 0) return s::FAN_OFF;
  return s::FAN_AUTO;
}

void formatCalibration(const char* detail, char* buffer, size_t capacity) {
  char text[thermo::EVENT_DETAIL_SIZE];
  thermo::copyText(text, sizeof(text), detail);
  char* context = nullptr;
  const char* upper = strtok_r(text, " ", &context);
  const char* lower = strtok_r(nullptr, " ", &context);
  if (upper == nullptr || lower == nullptr || (std::strcmp(upper, "?") == 0 && std::strcmp(lower, "?") == 0)) {
    thermo::copyText(buffer, capacity, s::CALIBRATION_FAILED);
    return;
  }
  std::snprintf(buffer, capacity, s::CALIBRATED_FORMAT, upper, lower);
}

void formatCompartment(char* buffer, size_t capacity, std::optional<int> percent) {
  if (percent) {
    std::snprintf(buffer, capacity, s::COMPARTMENT_PERCENT_FORMAT, *percent);
  } else {
    thermo::copyText(buffer, capacity, s::COMPARTMENT_UNKNOWN);
  }
}

}

Dashboard::Dashboard(hw::OledDisplay& display, const thermo::ThermoSettings& settings,
                     const thermo::TemperatureStats& stats, const DashboardTiming& timing)
    : display_(display), settings_(settings), stats_(stats), timing_(timing) {}

void Dashboard::showOverlay(Overlay overlay, const char* detail) {
  overlay_ = overlay;
  overlayStartedAtMs_ = millis();
  thermo::copyText(overlayDetail_, sizeof(overlayDetail_), detail);
}

void Dashboard::publish(const thermo::Event& event) {
  using thermo::EventType;
  switch (event.type) {
    case EventType::AccessGranted:
      showOverlay(Overlay::AccessGranted, event.detail);
      break;
    case EventType::AccessDenied:
      showOverlay(Overlay::AccessDenied, event.detail);
      break;
    case EventType::RemoteUnlock:
      showOverlay(Overlay::RemoteUnlock, event.detail);
      break;
    case EventType::BuzzerSilenced:
      showOverlay(Overlay::Silenced, event.detail);
      break;
    case EventType::SafeRangeReached:
      showOverlay(Overlay::SafeRange, event.detail);
      break;
    case EventType::ItemRemoved:
    case EventType::ItemAdded: {
      const Overlay overlay = event.type == EventType::ItemAdded ? Overlay::ItemAdded : Overlay::ItemRemoved;
      const bool itemShowing = (overlay_ == Overlay::ItemAdded || overlay_ == Overlay::ItemRemoved) &&
                               millis() - overlayStartedAtMs_ < timing_.overlayMs;
      if (itemShowing) {
        pendingItemOverlay_ = overlay;
        pendingItem_ = parseItemChange(event.detail);
      } else {
        showOverlay(overlay, event.detail);
        item_ = parseItemChange(event.detail);
      }
      break;
    }
    case EventType::ProfileChanged:
      showOverlay(Overlay::Profile, "");
      break;
    case EventType::FanModeChanged:
      showNotice(s::FAN_TITLE, fanModeLabel(event.detail));
      break;
    case EventType::SensorsCalibrated: {
      char line[thermo::EVENT_DETAIL_SIZE];
      formatCalibration(event.detail, line, sizeof(line));
      showNotice(s::CALIBRATED_TITLE, line);
      break;
    }
    case EventType::StatsReset:
      showNotice(s::STATS_RESET_TITLE, s::STATS_RESET_HINT);
      break;
    case EventType::BuzzerResumed:
      showNotice(s::SOUND_BACK_TITLE, event.detail);
      break;
    case EventType::RebootRequested:
      showNotice(s::REBOOT_TITLE, event.detail);
      break;
    case EventType::Locked:
      if (event.detail[0] != '\0') showOverlay(Overlay::LockedBy, event.detail);
      break;
    default:
      break;
  }
}

void Dashboard::printAt(int16_t x, int16_t y, uint8_t size, const char* text) {
  Adafruit_GFX& g = display_.canvas();
  g.setTextSize(size);
  g.setCursor(x, y);
  g.print(text);
}

void Dashboard::printCentered(int16_t y, uint8_t size, const char* text) {
  const int16_t width = static_cast<int16_t>(std::strlen(text)) * CHAR_WIDTH_PX * size;
  printAt(std::max<int16_t>(0, (hw::OledDisplay::WIDTH - width) / 2), y, size, text);
}

float Dashboard::gaugeFraction(float celsius) const {
  const float low = settings_.temperature.safeMinC - GAUGE_MARGIN_BELOW_C;
  const float high = settings_.temperature.safeMaxC + GAUGE_MARGIN_ABOVE_C;
  return (celsius - low) / (high - low);
}

void Dashboard::drawHeader(const char* title, int page) {
  Adafruit_GFX& g = display_.canvas();
  printAt(0, 0, 1, title);
  for (int i = 0; i < PAGE_COUNT; ++i) {
    const int16_t x = hw::OledDisplay::WIDTH - (PAGE_COUNT - i) * 6;
    if (i == page) {
      g.fillCircle(x, 3, 2, ON);
    } else {
      g.drawPixel(x, 3, ON);
    }
  }
  g.drawFastHLine(0, HEADER_LINE_Y, hw::OledDisplay::WIDTH, ON);
}

void Dashboard::render(const thermo::ThermoState& state, const net::NetworkSnapshot& network, uint32_t nowMs) {
  if (!display_.ready()) return;
  display_.clear();
  if (pendingItemOverlay_ != Overlay::None && nowMs - overlayStartedAtMs_ >= timing_.overlayMs) {
    showOverlay(pendingItemOverlay_, "");
    item_ = pendingItem_;
    pendingItemOverlay_ = Overlay::None;
  }
  const uint32_t overlayElapsed = nowMs - overlayStartedAtMs_;
  profileShown_ = state.profile;
  if (state.locating) {
    drawLocate(nowMs);
  } else if (overlay_ != Overlay::None && overlayElapsed < timing_.overlayMs) {
    startItemOverlay(state);
    drawOverlay(overlayElapsed);
  } else if (state.alarmReason != thermo::AlarmReason::Ok) {
    overlay_ = Overlay::None;
    drawAlarm(state, nowMs);
  } else if (state.lidOpen) {
    drawLidOpen(state, nowMs);
  } else if (state.unlockRemainingMs > 0) {
    drawUnlockWindow(state);
  } else if (state.preCooling && state.insideC && *state.insideC > settings_.temperature.safeMaxC) {
    drawPreCooling(state, nowMs);
  } else {
    overlay_ = Overlay::None;
    drawPage(static_cast<int>((nowMs / timing_.pageMs) % PAGE_COUNT), state, network, nowMs);
  }
  display_.present();
}

void Dashboard::drawOverlay(uint32_t elapsedMs) {
  Adafruit_GFX& g = display_.canvas();
  const float progress = std::min(1.0f, static_cast<float>(elapsedMs) / 600.0f);
  char line[LINE];
  switch (overlay_) {
    case Overlay::AccessGranted: {
      icons::padlock(g, 64, PADLOCK_TOP, static_cast<int16_t>(PADLOCK_LIFT * progress));
      std::snprintf(line, sizeof(line), s::WELCOME_FORMAT, overlayDetail_);
      printCentered(0, 1, s::ACCESS_GRANTED);
      printCentered(48, 1, line);
      printCentered(57, 1, s::WELCOME_HINT);
      break;
    }
    case Overlay::AccessDenied: {
      const float decay = std::max(0.0f, 1.0f - static_cast<float>(elapsedMs) / 1200.0f);
      const int16_t shake = static_cast<int16_t>(std::sin(elapsedMs / 35.0f) * 6.0f * decay);
      icons::cross(g, 64 + shake, 26, 11);
      printCentered(0, 1, s::ACCESS_DENIED);
      printCentered(44, 1, overlayDetail_);
      printCentered(55, 1, s::DENIED_HINT);
      break;
    }
    case Overlay::RemoteUnlock: {
      icons::phone(g, 20, 20);
      const int waves = static_cast<int>(elapsedMs / 200) % 4;
      for (int i = 1; i <= waves; ++i) g.drawCircleHelper(30, 28, 5 * i, 2 | 4, ON);
      icons::lock(g, 96, 22, progress >= 1.0f);
      printCentered(0, 1, s::REMOTE_UNLOCK);
      printCentered(46, 1, s::REMOTE_HINT);
      printCentered(56, 1, overlayDetail_);
      break;
    }
    case Overlay::Silenced: {
      g.fillRect(48, 24, 8, 12, ON);
      g.fillTriangle(56, 24, 66, 16, 66, 44, ON);
      g.fillTriangle(56, 36, 66, 44, 56, 24, ON);
      g.drawLine(72, 18, 86, 42, ON);
      g.drawLine(73, 18, 87, 42, ON);
      printCentered(0, 1, s::SILENCED_TITLE);
      printCentered(54, 1, overlayDetail_);
      break;
    }
    case Overlay::SafeRange: {
      printCentered(0, 2, s::SAFE_RANGE_TITLE);
      icons::snowflake(g, 64, 32, 11, elapsedMs / 300.0f);
      std::snprintf(line, sizeof(line), s::SAFE_RANGE_HINT_FORMAT,
                    static_cast<double>(settings_.temperature.safeMinC),
                    static_cast<double>(settings_.temperature.safeMaxC));
      printCentered(48, 1, line);
      printCentered(57, 1, s::SAFE_RANGE_STORE_HINT);
      for (int i = 0; i < 6; ++i) {
        const uint32_t seed = (elapsedMs / 150 + i * 37) * 2654435761u;
        g.drawPixel(static_cast<int16_t>(seed % 128), static_cast<int16_t>((seed >> 8) % 64), ON);
      }
      break;
    }
    case Overlay::ItemRemoved:
    case Overlay::ItemAdded:
      drawItemOverlay(progress);
      break;
    case Overlay::LockedBy: {
      icons::padlock(g, 64, PADLOCK_TOP, static_cast<int16_t>(PADLOCK_LIFT * (1.0f - progress)));
      std::snprintf(line, sizeof(line), s::LOCKED_BY_FORMAT, overlayDetail_);
      printCentered(0, 1, s::LOCKED_BY_TITLE);
      printCentered(54, 1, line);
      break;
    }
    case Overlay::Profile: {
      icons::thermometer(g, 14, 14, 44, progress, 0.3f, 0.7f);
      printAt(36, 16, 2, s::PROFILE_TITLE);
      char name[thermo::PROFILE_NAME_SIZE];
      asciiFold(profileShown_.name, name, sizeof(name));
      printCentered(40, 1, name);
      std::snprintf(line, sizeof(line), s::PROFILE_RANGE_FORMAT, static_cast<double>(profileShown_.minC),
                    static_cast<double>(profileShown_.maxC));
      printCentered(52, 1, line);
      break;
    }
    case Overlay::Notice: {
      icons::check(g, 58, 6, 12);
      printCentered(28, 1, noticeTitle_);
      printCentered(44, 1, noticeLine_);
      break;
    }
    case Overlay::None:
      break;
  }
}

void Dashboard::showNotice(const char* title, const char* line) {
  showOverlay(Overlay::Notice, "");
  asciiFold(title, noticeTitle_, sizeof(noticeTitle_));
  asciiFold(line, noticeLine_, sizeof(noticeLine_));
}

void Dashboard::drawLocate(uint32_t nowMs) {
  Adafruit_GFX& g = display_.canvas();
  const bool inverted = blinkOn(nowMs);
  if (inverted) g.fillRect(0, 0, hw::OledDisplay::WIDTH, hw::OledDisplay::HEIGHT, ON);
  g.setTextColor(inverted ? OFF : ON);
  printCentered(18, 2, s::LOCATE_TITLE);
  printCentered(46, 1, s::LOCATE_HINT);
  g.setTextColor(ON);
}

void Dashboard::startItemOverlay(const thermo::ThermoState& state) {
  if ((overlay_ != Overlay::ItemAdded && overlay_ != Overlay::ItemRemoved) || item_.resolved) return;
  const std::optional<int> current =
      item_.compartment == thermo::Compartment::Upper ? state.upperOccupancyPct : state.lowerOccupancyPct;
  item_.toPct = current.value_or(0);
  item_.fromPct = std::clamp(item_.toPct - item_.deltaPct, 0, 100);
  item_.resolved = true;
}

void Dashboard::drawItemOverlay(float progress) {
  Adafruit_GFX& g = display_.canvas();
  const bool removed = overlay_ == Overlay::ItemRemoved;
  const float level = static_cast<float>(item_.fromPct) + static_cast<float>(item_.toPct - item_.fromPct) * progress;
  icons::box(g, 4, 28, 26, 30, static_cast<int>(level + 0.5f));
  const int16_t travel = static_cast<int16_t>(18 * progress);
  const int16_t y = removed ? 26 - travel : 4 + travel;
  if (removed || progress < 1.0f) g.fillRect(12, y, 10, 7, ON);
  printAt(ITEM_TEXT_X, 4, 2, removed ? s::ITEM_REMOVED_TITLE : s::ITEM_ADDED_TITLE);
  printAt(ITEM_TEXT_X, 26, 1, item_.compartment == thermo::Compartment::Upper ? s::ITEM_UPPER_LABEL : s::ITEM_LOWER_LABEL);
  char line[LINE];
  std::snprintf(line, sizeof(line), s::ITEM_CHANGE_FORMAT, item_.fromPct, item_.toPct);
  printAt(ITEM_TEXT_X, 38, 1, line);
  char who[ITEM_NAME_CHARS + 1];
  thermo::copyText(who, sizeof(who), item_.who);
  printAt(ITEM_TEXT_X, 52, 1, who);
}

void Dashboard::drawAlarm(const thermo::ThermoState& state, uint32_t nowMs) {
  Adafruit_GFX& g = display_.canvas();
  const bool on = blinkOn(nowMs);
  if (on) g.fillRect(0, 0, hw::OledDisplay::WIDTH, 16, ON);
  g.setTextColor(on ? OFF : ON);
  icons::warning(g, 10, 2, 12, on ? OFF : ON);
  printAt(26, 1, 2, s::ALARM_TITLE);
  g.setTextColor(ON);
  printCentered(22, 1, alarmLabel(state.alarmReason));
  char temperature[TEMPERATURE_TEXT];
  formatTemperature(temperature, sizeof(temperature), state);
  char line[LINE];
  std::snprintf(line, sizeof(line), "%s%cC", temperature, icons::DEGREE);
  printCentered(33, 2, line);
  printCentered(55, 1, state.buzzerSilenced ? s::ALARM_SILENCED : s::ALARM_HINT);
}

void Dashboard::drawLidOpen(const thermo::ThermoState& state, uint32_t nowMs) {
  Adafruit_GFX& g = display_.canvas();
  const uint32_t limitMs = settings_.alarm.doorOpenMaxMs;
  const float fraction = static_cast<float>(state.lidOpenForMs) / static_cast<float>(limitMs);
  const int16_t swing = static_cast<int16_t>(6 + 4 * std::sin(nowMs / 300.0f));
  g.drawRect(6, 18, 22, 30, ON);
  g.fillTriangle(28, 18, 28 + swing, 22, 28, 48, ON);
  printAt(40, 16, 1, s::LID_OPEN_TITLE);
  char line[LINE];
  const unsigned long openS = state.lidOpenForMs / 1000;
  const unsigned long limitS = limitMs / 1000;
  std::snprintf(line, sizeof(line), s::LID_TIMER_FORMAT, openS / 60, openS % 60, limitS / 60, limitS % 60);
  printAt(40, 28, 1, line);
  icons::progressBar(g, 40, 40, 84, 8, fraction);
  if (state.lidOpenForMs >= settings_.alarm.doorReminderAfterMs && blinkOn(nowMs)) {
    printAt(40, 54, 1, s::LID_CLOSE_HINT);
  }
}

void Dashboard::drawUnlockWindow(const thermo::ThermoState& state) {
  Adafruit_GFX& g = display_.canvas();
  const float fraction =
      static_cast<float>(state.unlockRemainingMs) / static_cast<float>(settings_.access.unlockWindowMs);
  printCentered(0, 1, s::UNLOCK_TITLE);
  icons::ring(g, 64, 32, 17, fraction);
  char seconds[8];
  std::snprintf(seconds, sizeof(seconds), "%lu", static_cast<unsigned long>(state.unlockRemainingMs / 1000 + 1));
  printCentered(25, 2, seconds);
  printCentered(55, 1, s::WELCOME_HINT);
  icons::lock(g, 110, 26, true);
}

void Dashboard::drawPreCooling(const thermo::ThermoState& state, uint32_t nowMs) {
  Adafruit_GFX& g = display_.canvas();
  icons::snowflake(g, 20, 34, 15, frameAngle(nowMs) / 3.0f);
  printAt(42, 2, 1, s::PRECOOLING_TITLE);
  char temperature[TEMPERATURE_TEXT];
  formatTemperature(temperature, sizeof(temperature), state);
  char line[LINE];
  std::snprintf(line, sizeof(line), "%s%cC", temperature, icons::DEGREE);
  printAt(42, 16, 2, line);
  if (state.temperature.trendCPerMin) icons::trendArrow(g, 112, 20, *state.temperature.trendCPerMin);
  if (state.temperature.minutesToSafeRange) {
    std::snprintf(line, sizeof(line), s::PRECOOLING_ETA_FORMAT, static_cast<double>(settings_.temperature.safeMaxC),
                  static_cast<unsigned long>(*state.temperature.minutesToSafeRange));
    printAt(0, 56, 1, line);
  } else {
    printAt(0, 56, 1, s::PRECOOLING_WAIT);
  }
  if (state.fanOn) icons::fan(g, 112, 42, 8, frameAngle(nowMs));
}

void Dashboard::drawPage(int page, const thermo::ThermoState& state, const net::NetworkSnapshot& network,
                         uint32_t nowMs) {
  switch (page) {
    case 0:
      drawInsidePage(state, nowMs);
      break;
    case 1:
      drawTrendPage();
      break;
    case 2:
      drawAmbientPage(state);
      break;
    case 3:
      drawQualityPage(state);
      break;
    default:
      drawNetworkPage(state, network);
      break;
  }
}

void Dashboard::drawInsidePage(const thermo::ThermoState& state, uint32_t nowMs) {
  Adafruit_GFX& g = display_.canvas();
  char title[LINE];
  std::snprintf(title, sizeof(title), s::PAGE_INSIDE_FORMAT, static_cast<double>(state.safeMinC),
                static_cast<double>(state.safeMaxC));
  drawHeader(title, 0);
  const float fill = state.insideC ? gaugeFraction(*state.insideC) : 0.0f;
  icons::thermometer(g, 2, 14, 48, fill, gaugeFraction(settings_.temperature.safeMinC),
                     gaugeFraction(settings_.temperature.safeMaxC));
  char temperature[TEMPERATURE_TEXT];
  formatTemperature(temperature, sizeof(temperature), state);
  printAt(20, 17, 3, temperature);
  char unit[4] = {icons::DEGREE, 'C', '\0'};
  printAt(20 + static_cast<int16_t>(std::strlen(temperature)) * 18, 17, 1, unit);
  char line[LINE];
  if (state.temperature.trendCPerMin) {
    icons::trendArrow(g, 20, 45, *state.temperature.trendCPerMin);
    std::snprintf(line, sizeof(line), s::TREND_FORMAT, static_cast<double>(*state.temperature.trendCPerMin));
    printAt(34, 46, 1, line);
  } else {
    printAt(20, 46, 1, s::TREND_UNKNOWN);
  }
  icons::fan(g, 114, 23, 9, state.fanOn ? frameAngle(nowMs) : 0.0f);
  icons::lock(g, 108, 42, !state.locked);
}

void Dashboard::drawTrendPage() {
  Adafruit_GFX& g = display_.canvas();
  drawHeader(s::PAGE_TREND, 1);
  const size_t count = stats_.historySize();
  if (count < 2) {
    printCentered(34, 1, s::TREND_UNKNOWN);
    return;
  }
  float low = settings_.temperature.safeMinC;
  float high = settings_.temperature.safeMaxC;
  for (size_t i = 0; i < count; ++i) {
    low = std::min(low, stats_.historyAt(i));
    high = std::max(high, stats_.historyAt(i));
  }
  low -= 0.5f;
  high += 0.5f;
  constexpr int16_t left = 22, right = 126, top = 13, bottom = 62;
  auto yOf = [&](float c) { return static_cast<int16_t>(bottom - (c - low) / (high - low) * (bottom - top)); };
  char label[8];
  for (float band : {settings_.temperature.safeMinC, settings_.temperature.safeMaxC}) {
    const int16_t y = yOf(band);
    for (int16_t x = left; x < right; x += 3) g.drawPixel(x, y, ON);
    std::snprintf(label, sizeof(label), "%.0f", static_cast<double>(band));
    printAt(0, y - 3, 1, label);
  }
  const float step = static_cast<float>(right - left) / static_cast<float>(thermo::TemperatureStats::TREND_SAMPLES - 1);
  int16_t previousX = left, previousY = yOf(stats_.historyAt(0));
  for (size_t i = 1; i < count; ++i) {
    const int16_t x = static_cast<int16_t>(left + step * i);
    const int16_t y = yOf(stats_.historyAt(i));
    g.drawLine(previousX, previousY, x, y, ON);
    previousX = x;
    previousY = y;
  }
  g.fillCircle(previousX, previousY, 2, ON);
}

void Dashboard::drawAmbientPage(const thermo::ThermoState& state) {
  Adafruit_GFX& g = display_.canvas();
  drawHeader(s::PAGE_AMBIENT, 2);
  char line[LINE];
  if (state.ambient) {
    std::snprintf(line, sizeof(line), s::AMBIENT_TEMP_FORMAT, static_cast<double>(state.ambient->temperatureC));
    printAt(0, 15, 1, line);
    icons::drop(g, 3, 29);
    std::snprintf(line, sizeof(line), s::AMBIENT_HUMIDITY_FORMAT, static_cast<double>(state.ambient->humidityPct));
    printAt(10, 27, 1, line);
    if (state.dewPointC) {
      std::snprintf(line, sizeof(line), s::AMBIENT_DEW_FORMAT, static_cast<double>(*state.dewPointC));
      printAt(0, 39, 1, line);
    }
  } else {
    printAt(0, 27, 1, s::AMBIENT_NO_DATA);
  }
  icons::box(g, 96, 20, 26, 28, state.occupancyPct);
  std::snprintf(line, sizeof(line), s::OCCUPANCY_LABEL_FORMAT, state.occupancyPct);
  printAt(0, 47, 1, line);
  char upper[8];
  char lower[8];
  formatCompartment(upper, sizeof(upper), state.upperOccupancyPct);
  formatCompartment(lower, sizeof(lower), state.lowerOccupancyPct);
  std::snprintf(line, sizeof(line), s::COMPARTMENTS_FORMAT, upper, lower);
  printAt(0, 56, 1, line);
}

void Dashboard::drawQualityPage(const thermo::ThermoState& state) {
  Adafruit_GFX& g = display_.canvas();
  drawHeader(s::PAGE_QUALITY, 3);
  const thermo::TemperatureSummary& summary = state.temperature;
  char line[LINE];
  if (summary.mktC) {
    std::snprintf(line, sizeof(line), s::MKT_FORMAT, static_cast<double>(*summary.mktC));
    printAt(0, 14, 1, line);
  }
  std::snprintf(line, sizeof(line), s::IN_RANGE_FORMAT, static_cast<double>(summary.timeInRangePct));
  printAt(0, 25, 1, line);
  icons::progressBar(g, 0, 35, 128, 6, summary.timeInRangePct / 100.0f);
  if (summary.minC && summary.maxC) {
    std::snprintf(line, sizeof(line), s::MIN_MAX_FORMAT, static_cast<double>(*summary.minC),
                  static_cast<double>(*summary.maxC));
    printAt(0, 45, 1, line);
  }
  if (summary.minutesToLimit) {
    const unsigned long minutes = *summary.minutesToLimit;
    std::snprintf(line, sizeof(line), s::AUTONOMY_FORMAT, minutes / 60, minutes % 60);
    printAt(0, 56, 1, line);
  } else {
    printAt(0, 56, 1, s::AUTONOMY_STABLE);
  }
}

void Dashboard::drawNetworkPage(const thermo::ThermoState& state, const net::NetworkSnapshot& network) {
  Adafruit_GFX& g = display_.canvas();
  drawHeader(s::PAGE_NETWORK, 4);
  char line[LINE];
  const int bars = !network.wifiConnected ? 0 : network.rssiDbm > -60 ? 3 : network.rssiDbm > -72 ? 2 : 1;
  icons::wifi(g, 0, 12, bars);
  if (!network.wifiConfigured) {
    printAt(16, 15, 1, s::WIFI_DISABLED);
  } else if (network.wifiConnected) {
    std::snprintf(line, sizeof(line), s::WIFI_ONLINE_FORMAT, network.rssiDbm);
    printAt(16, 15, 1, line);
  } else {
    printAt(16, 15, 1, s::WIFI_OFFLINE);
  }
  icons::cloud(g, 0, 25, network.cloudOk);
  printAt(16, 28, 1,
          !network.cloudConfigured ? s::CLOUD_DISABLED : network.cloudOk ? s::CLOUD_OK : s::CLOUD_ERROR);
  icons::plane(g, 2, 38);
  printAt(16, 40, 1, network.telegramEnabled ? s::TELEGRAM_ON : s::TELEGRAM_OFF);
  const unsigned long minutes = state.uptimeS / 60;
  std::snprintf(line, sizeof(line), s::UPTIME_FORMAT, minutes / 60, minutes % 60);
  printAt(0, 55, 1, line);
}

}
