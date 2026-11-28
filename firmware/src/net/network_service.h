#pragma once

#include <cstdint>
#include <optional>

#include "command_sources.h"
#include "firebase_client.h"
#include "rtos.h"

namespace net {

struct NetworkTiming {
  uint32_t currentPeriodMs;
  uint32_t historyPeriodMs;
  uint32_t telegramPollPeriodMs;
  uint32_t appCommandPollPeriodMs;
  uint32_t wifiRestartAfterMs;
  uint32_t idleMs;
};

struct WifiCredentials {
  const char* ssid;
  const char* password;
};

class NetworkService {
 public:
  NetworkService(const WifiCredentials& wifi, const NetworkTiming& timing, SharedState& state, NetworkStatus& status,
                 EventQueue& events, CommandQueue& commands, LogQueue& log, FirebaseClient& firebase,
                 TelegramChannel& telegram, AppCommandChannel& appCommands);

  void start(uint32_t stackBytes, uint8_t core);

 private:
  static void taskEntry(void* self);
  void run();
  bool ensureWifi(uint32_t nowMs);
  void reportWifiScan();
  void reportHealth(uint32_t nowMs);
  void recoverIfStalled(uint32_t nowMs);
  void forwardEvents(uint32_t nowMs);
  bool takeNextEvent();
  thermo::ThermoState stateFor(const thermo::Event& event);
  void publishReadings(uint32_t nowMs);
  void pollSource(CommandSource& source, uint32_t& lastPollMs, uint32_t periodMs, uint32_t nowMs);

  WifiCredentials wifi_;
  NetworkTiming timing_;
  SharedState& state_;
  NetworkStatus& status_;
  EventQueue& events_;
  CommandQueue& commands_;
  LogQueue& log_;
  FirebaseClient& firebase_;
  TelegramChannel& telegram_;
  AppCommandChannel& appCommands_;
  bool wasConnected_ = false;
  bool scanReported_ = false;
  uint32_t disconnectedSinceMs_ = 0;
  uint32_t lastCurrentMs_ = 0;
  uint32_t lastHistoryMs_ = 0;
  uint32_t lastTelegramPollMs_ = 0;
  uint32_t lastAppPollMs_ = 0;
  uint32_t historySequence_ = 0;
  std::optional<thermo::Event> pendingEvent_;
  uint32_t lastEventAttemptMs_ = 0;
  uint32_t lastHealthMs_ = 0;
  uint32_t lastForcedReconnectMs_ = 0;
};

}
