#pragma once

#include <cstdint>

#include "event_sink.h"
#include "hw/oled_display.h"
#include "net/rtos.h"
#include "settings.h"
#include "temperature_stats.h"
#include "thermo_controller.h"

namespace ui {

struct DashboardTiming {
  uint32_t overlayMs;
  uint32_t pageMs;
};

class Dashboard : public thermo::EventSink {
 public:
  struct ItemChange {
    char who[thermo::EVENT_DETAIL_SIZE];
    thermo::Compartment compartment;
    int deltaPct;
    int fromPct;
    int toPct;
    bool resolved;
  };

  Dashboard(hw::OledDisplay& display, const thermo::ThermoSettings& settings, const thermo::TemperatureStats& stats,
            const DashboardTiming& timing);

  void publish(const thermo::Event& event) override;
  void render(const thermo::ThermoState& state, const net::NetworkSnapshot& network, uint32_t nowMs);

 private:
  enum class Overlay {
    None,
    AccessGranted,
    AccessDenied,
    RemoteUnlock,
    Silenced,
    SafeRange,
    ItemRemoved,
    ItemAdded,
    LockedBy,
    Profile,
    Notice,
  };

  void showOverlay(Overlay overlay, const char* detail);
  void drawOverlay(uint32_t elapsedMs);
  void showNotice(const char* title, const char* line);
  void drawLocate(uint32_t nowMs);
  void startItemOverlay(const thermo::ThermoState& state);
  void drawItemOverlay(float progress);
  void drawAlarm(const thermo::ThermoState& state, uint32_t nowMs);
  void drawLidOpen(const thermo::ThermoState& state, uint32_t nowMs);
  void drawUnlockWindow(const thermo::ThermoState& state);
  void drawPreCooling(const thermo::ThermoState& state, uint32_t nowMs);
  void drawPage(int page, const thermo::ThermoState& state, const net::NetworkSnapshot& network, uint32_t nowMs);
  void drawInsidePage(const thermo::ThermoState& state, uint32_t nowMs);
  void drawTrendPage();
  void drawAmbientPage(const thermo::ThermoState& state);
  void drawQualityPage(const thermo::ThermoState& state);
  void drawNetworkPage(const thermo::ThermoState& state, const net::NetworkSnapshot& network);
  void drawHeader(const char* title, int page);
  void printAt(int16_t x, int16_t y, uint8_t size, const char* text);
  void printCentered(int16_t y, uint8_t size, const char* text);
  float gaugeFraction(float celsius) const;

  hw::OledDisplay& display_;
  const thermo::ThermoSettings& settings_;
  const thermo::TemperatureStats& stats_;
  DashboardTiming timing_;
  Overlay overlay_ = Overlay::None;
  uint32_t overlayStartedAtMs_ = 0;
  char overlayDetail_[thermo::EVENT_DETAIL_SIZE] = "";
  ItemChange item_{};
  ItemChange pendingItem_{};
  Overlay pendingItemOverlay_ = Overlay::None;
  thermo::Profile profileShown_ = thermo::builtinProfile(thermo::TemperatureProfile::ControlledRoom);
  char noticeTitle_[thermo::EVENT_DETAIL_SIZE] = "";
  char noticeLine_[thermo::EVENT_DETAIL_SIZE] = "";
};

}
