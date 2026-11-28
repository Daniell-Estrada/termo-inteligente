#include "network_service.h"

#include <WiFi.h>

#include "json_serializer.h"
#include "ui/telegram_messages.h"

namespace net {

namespace {
constexpr size_t COMMAND_BATCH = 4;
constexpr uint32_t EVENT_RETRY_MS = 2000;
}

NetworkService::NetworkService(const WifiCredentials& wifi, const NetworkTiming& timing, SharedState& state,
                               NetworkStatus& status, EventQueue& events, CommandQueue& commands, LogQueue& log,
                               FirebaseClient& firebase, TelegramChannel& telegram, AppCommandChannel& appCommands)
    : wifi_(wifi),
      timing_(timing),
      state_(state),
      status_(status),
      events_(events),
      commands_(commands),
      log_(log),
      firebase_(firebase),
      telegram_(telegram),
      appCommands_(appCommands) {}

void NetworkService::start(uint32_t stackBytes, uint8_t core) {
  const bool wifiConfigured = wifi_.ssid != nullptr && *wifi_.ssid != '\0';
  status_.setConfigured(wifiConfigured, firebase_.configured(), telegram_.enabled());
  if (!wifiConfigured) {
    log_.printf("network disabled: WIFI_SSID is empty in secrets.h");
    return;
  }
  xTaskCreatePinnedToCore(&NetworkService::taskEntry, "network", stackBytes, this, 1, nullptr, core);
}

void NetworkService::taskEntry(void* self) { static_cast<NetworkService*>(self)->run(); }

void NetworkService::run() {
  WiFi.mode(WIFI_STA);
  WiFi.onEvent(
      [this](arduino_event_id_t, arduino_event_info_t info) {
        log_.printf("wifi disconnected, reason %u", info.wifi_sta_disconnected.reason);
      },
      ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.begin(wifi_.ssid, wifi_.password);
  firebase_.begin();
  telegram_.begin();
  if (!telegram_.enabled()) log_.printf("telegram disabled: TELEGRAM_BOT_TOKEN is empty");
  if (!firebase_.configured()) log_.printf("firebase disabled: FIREBASE_URL is empty");
  for (;;) {
    const uint32_t now = millis();
    if (ensureWifi(now)) {
      telegram_.announceOnlineOnce();
      forwardEvents(now);
      publishReadings(now);
      pollSource(telegram_, lastTelegramPollMs_, timing_.telegramPollPeriodMs, now);
      pollSource(appCommands_, lastAppPollMs_, timing_.appCommandPollPeriodMs, now);
    }
    vTaskDelay(pdMS_TO_TICKS(timing_.idleMs));
  }
}

bool NetworkService::ensureWifi(uint32_t nowMs) {
  const bool connected = WiFi.status() == WL_CONNECTED;
  status_.setWifi(connected, connected ? WiFi.RSSI() : 0);
  if (connected) {
    if (!wasConnected_) log_.printf("wifi connected, ip %s", WiFi.localIP().toString().c_str());
    wasConnected_ = true;
    return true;
  }
  if (wasConnected_) log_.printf("wifi lost, retrying");
  wasConnected_ = false;
  if (nowMs - lastWifiAttemptMs_ > timing_.wifiRetryPeriodMs) {
    lastWifiAttemptMs_ = nowMs;
    if (!scanReported_) reportWifiScan();
    WiFi.disconnect();
    WiFi.begin(wifi_.ssid, wifi_.password);
  }
  return false;
}

void NetworkService::reportWifiScan() {
  const int found = WiFi.scanNetworks();
  if (found < 0) return;
  scanReported_ = true;
  for (int i = 0; i < found; ++i) {
    if (WiFi.SSID(i) == wifi_.ssid) {
      log_.printf("wifi target visible: channel %ld, rssi %ld dBm, auth %d", static_cast<long>(WiFi.channel(i)),
                  static_cast<long>(WiFi.RSSI(i)), static_cast<int>(WiFi.encryptionType(i)));
      WiFi.scanDelete();
      return;
    }
  }
  log_.printf("wifi target not visible among %d networks (is it 2.4 GHz?)", found);
  WiFi.scanDelete();
}

bool NetworkService::takeNextEvent() {
  thermo::Event event;
  if (!events_.tryReceive(event)) return false;
  pendingEvent_ = event;
  char message[ui::TELEGRAM_MESSAGE_SIZE];
  if (telegram_.enabled() && ui::telegramNotification(event, state_.load(), message, sizeof(message))) {
    telegram_.notify(message);
  }
  return true;
}

void NetworkService::forwardEvents(uint32_t nowMs) {
  if (pendingEvent_ && nowMs - lastEventAttemptMs_ < EVENT_RETRY_MS) return;
  while (pendingEvent_ || takeNextEvent()) {
    if (firebase_.configured()) {
      char json[thermo::EVENT_JSON_SIZE];
      thermo::serializeEvent(*pendingEvent_, json, sizeof(json));
      lastEventAttemptMs_ = nowMs;
      const bool delivered = firebase_.post(thermo::paths::EVENTS, json);
      status_.setCloudOk(delivered);
      if (!delivered) return;
    }
    pendingEvent_.reset();
  }
}

void NetworkService::publishReadings(uint32_t nowMs) {
  if (!firebase_.configured()) return;
  char json[thermo::READING_JSON_SIZE];
  if (nowMs - lastCurrentMs_ > timing_.currentPeriodMs) {
    lastCurrentMs_ = nowMs;
    thermo::serializeReading(state_.load(), historySequence_, json, sizeof(json));
    status_.setCloudOk(firebase_.put(thermo::paths::CURRENT, json));
  }
  if (nowMs - lastHistoryMs_ > timing_.historyPeriodMs) {
    lastHistoryMs_ = nowMs;
    thermo::serializeReading(state_.load(), ++historySequence_, json, sizeof(json));
    status_.setCloudOk(firebase_.post(thermo::paths::HISTORY, json));
  }
}

void NetworkService::pollSource(CommandSource& source, uint32_t& lastPollMs, uint32_t periodMs, uint32_t nowMs) {
  if (!source.enabled() || nowMs - lastPollMs <= periodMs) return;
  lastPollMs = nowMs;
  thermo::Command batch[COMMAND_BATCH];
  const size_t count = source.poll(batch, COMMAND_BATCH);
  for (size_t i = 0; i < count; ++i) {
    if (!commands_.trySend(batch[i])) log_.printf("command queue full, dropped %s", thermo::commandTypeCode(batch[i].type));
  }
}

}
