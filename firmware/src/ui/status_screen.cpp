#include "status_screen.h"

#include <cstdio>

#include "labels.h"
#include "strings_es.h"
#include "text.h"

namespace ui {

namespace {
constexpr uint32_t BLINK_HALF_PERIOD_MS = 500;
constexpr size_t LINE_SIZE = 24;
}

StatusScreen::StatusScreen(hw::OledDisplay& display, const thermo::TemperatureSettings& temperature,
                           uint32_t messageMs)
    : display_(display), temperature_(temperature), messageMs_(messageMs) {}

void StatusScreen::showBoot() { display_.drawMessage(es::oled::BOOT_TITLE, es::oled::BOOT_SUBTITLE); }

void StatusScreen::showMessage(const char* line1, const char* line2) {
  thermo::copyText(messageLine1_, sizeof(messageLine1_), line1);
  thermo::copyText(messageLine2_, sizeof(messageLine2_), line2);
  messagePending_ = true;
}

void StatusScreen::publish(const thermo::Event& event) {
  switch (event.type) {
    case thermo::EventType::AccessGranted:
      showMessage(es::oled::ACCESS_GRANTED, event.detail);
      break;
    case thermo::EventType::AccessDenied:
      showMessage(es::oled::ACCESS_DENIED, event.detail);
      break;
    case thermo::EventType::RemoteUnlock:
      showMessage(es::oled::REMOTE_UNLOCK, event.detail);
      break;
    case thermo::EventType::BuzzerSilenced:
      showMessage(es::oled::BUZZER_SILENCED, event.detail);
      break;
    default:
      break;
  }
}

void StatusScreen::render(const thermo::ThermoState& state, uint32_t nowMs) {
  if (messagePending_) {
    display_.drawMessage(messageLine1_, messageLine2_);
    messagePending_ = false;
    messageVisible_ = true;
    messageShownAtMs_ = nowMs;
    return;
  }
  if (messageVisible_ && nowMs - messageShownAtMs_ < messageMs_) return;
  messageVisible_ = false;

  const bool alarm = state.alarmReason != thermo::AlarmReason::Ok;
  char headline[LINE_SIZE];
  if (alarm && (nowMs / BLINK_HALF_PERIOD_MS) % 2 == 0) {
    thermo::copyText(headline, sizeof(headline), es::oled::ALARM_BANNER);
  } else if (state.insideC && !state.insideSensorFault) {
    std::snprintf(headline, sizeof(headline), es::oled::INSIDE_FORMAT, static_cast<double>(*state.insideC));
  } else {
    thermo::copyText(headline, sizeof(headline), es::oled::INSIDE_UNKNOWN);
  }

  char ambient[LINE_SIZE];
  if (state.ambient) {
    std::snprintf(ambient, sizeof(ambient), es::oled::AMBIENT_FORMAT, static_cast<double>(state.ambient->temperatureC),
                  static_cast<double>(state.ambient->humidityPct));
  } else {
    thermo::copyText(ambient, sizeof(ambient), es::oled::AMBIENT_UNKNOWN);
  }

  char lidFan[LINE_SIZE];
  std::snprintf(lidFan, sizeof(lidFan), es::oled::LID_FAN_FORMAT,
                state.lidOpen ? es::oled::LID_OPEN : es::oled::LID_CLOSED,
                state.fanOn ? es::oled::FAN_ON : es::oled::FAN_OFF);

  char footer[LINE_SIZE];
  const bool warm = state.insideC && *state.insideC > temperature_.safeMaxC;
  if (alarm) {
    std::snprintf(footer, sizeof(footer), es::oled::ALARM_LINE_FORMAT, alarmLabel(state.alarmReason));
  } else if (state.unlockRemainingMs > 0) {
    std::snprintf(footer, sizeof(footer), es::oled::UNLOCK_COUNTDOWN_FORMAT,
                  static_cast<unsigned long>(state.unlockRemainingMs / 1000 + 1));
  } else if (state.preCooling && warm) {
    std::snprintf(footer, sizeof(footer), es::oled::PRECOOLING_FORMAT, static_cast<double>(temperature_.safeMaxC));
  } else {
    std::snprintf(footer, sizeof(footer), es::oled::OCCUPANCY_FORMAT, state.occupancyPct,
                  state.locked ? es::oled::LOCKED : es::oled::UNLOCKED);
  }
  display_.drawStatus(headline, ambient, lidFan, footer);
}

}
