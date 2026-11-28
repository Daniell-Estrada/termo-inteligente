#include "network_service.h"

#include <WiFi.h>

#include <cstring>

#include "json_serializer.h"
#include "ui/telegram_messages.h"

namespace net {

namespace {
constexpr size_t COMMAND_BATCH = 4;
constexpr uint32_t EVENT_RETRY_MS = 2000;
constexpr uint32_t STATE_SYNC_MAX_WAIT_MS = 1500;
constexpr uint32_t STATE_SYNC_POLL_MS = 100;
constexpr const char* NTP_PRIMARY = "pool.ntp.org";
constexpr const char* NTP_SECONDARY = "time.google.com";
constexpr uint32_t HEALTH_LOG_PERIOD_MS = 30000;
constexpr uint32_t CONNECTION_RESET_AFTER_FAILURES = 3;
constexpr uint32_t FORCED_RECONNECT_AFTER_MS = 90000;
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
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.onEvent(
      [this](arduino_event_id_t, arduino_event_info_t info) {
        log_.printf("wifi disconnected, reason %u", info.wifi_sta_disconnected.reason);
      },
      ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.begin(wifi_.ssid, wifi_.password);
  configTime(0, 0, NTP_PRIMARY, NTP_SECONDARY);
  firebase_.begin();
  telegram_.begin();
  if (!telegram_.enabled()) log_.printf("telegram disabled: TELEGRAM_BOT_TOKEN is empty");
  if (!firebase_.configured()) log_.printf("firebase disabled: FIREBASE_URL is empty");
  for (;;) {
    const uint32_t now = millis();
    reportHealth(now);
    if (ensureWifi(now)) {
      recoverIfStalled(now);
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
  if (wasConnected_) {
    log_.printf("wifi lost, waiting for the driver to reconnect");
    disconnectedSinceMs_ = nowMs;
  }
  wasConnected_ = false;
  if (nowMs - disconnectedSinceMs_ > timing_.wifiRestartAfterMs) {
    disconnectedSinceMs_ = nowMs;
    if (!scanReported_) reportWifiScan();
    log_.printf("wifi still down, restarting the connection");
    WiFi.disconnect(true);
    WiFi.begin(wifi_.ssid, wifi_.password);
  }
  return false;
}

void NetworkService::reportHealth(uint32_t nowMs) {
  if (nowMs - lastHealthMs_ < HEALTH_LOG_PERIOD_MS) return;
  lastHealthMs_ = nowMs;
  log_.printf("net rssi %d heap free %u min %u block %u, firebase failures %u, last ok %lu s ago", WiFi.RSSI(),
              static_cast<unsigned>(ESP.getFreeHeap()), static_cast<unsigned>(ESP.getMinFreeHeap()),
              static_cast<unsigned>(ESP.getMaxAllocHeap()),
              static_cast<unsigned>(firebase_.consecutiveFailures()),
              static_cast<unsigned long>((nowMs - firebase_.lastSuccessMs()) / 1000));
}

void NetworkService::recoverIfStalled(uint32_t nowMs) {
  if (!firebase_.configured()) return;
  if (firebase_.consecutiveFailures() >= CONNECTION_RESET_AFTER_FAILURES) {
    log_.printf("firebase: resetting the HTTPS connection");
    firebase_.resetConnection();
  }
  const bool stalled = nowMs - firebase_.lastSuccessMs() > FORCED_RECONNECT_AFTER_MS;
  if (stalled && nowMs - lastForcedReconnectMs_ > FORCED_RECONNECT_AFTER_MS) {
    lastForcedReconnectMs_ = nowMs;
    log_.printf("firebase: no success for %lu s, reconnecting Wi-Fi",
                static_cast<unsigned long>((nowMs - firebase_.lastSuccessMs()) / 1000));
    firebase_.resetConnection();
    WiFi.disconnect();
    WiFi.begin(wifi_.ssid, wifi_.password);
  }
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

thermo::ThermoState NetworkService::stateFor(const thermo::Event& event) {
  thermo::ThermoState state = state_.load();
  if (event.type != thermo::EventType::ProfileChanged) return state;
  const size_t idLength = std::strcspn(event.detail, " ");
  for (uint32_t waited = 0; waited < STATE_SYNC_MAX_WAIT_MS; waited += STATE_SYNC_POLL_MS) {
    if (std::strlen(state.profile.id) == idLength && std::strncmp(state.profile.id, event.detail, idLength) == 0) break;
    vTaskDelay(pdMS_TO_TICKS(STATE_SYNC_POLL_MS));
    state = state_.load();
  }
  return state;
}

bool NetworkService::takeNextEvent() {
  thermo::Event event;
  if (!events_.tryReceive(event)) return false;
  pendingEvent_ = event;
  status_.setEventInFlight(true);
  char message[ui::TELEGRAM_MESSAGE_SIZE];
  if (telegram_.enabled() && ui::telegramNotification(event, stateFor(event), message, sizeof(message))) {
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
    status_.setEventInFlight(false);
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
