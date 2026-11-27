#pragma once

#include <UniversalTelegramBot.h>
#include <WiFiClientSecure.h>

#include <cstddef>

#include "contract.h"
#include "firebase_client.h"
#include "rtos.h"

namespace net {

class CommandSource {
 public:
  virtual ~CommandSource() = default;
  virtual bool enabled() const = 0;
  virtual size_t poll(thermo::Command* output, size_t capacity) = 0;
};

class TelegramChannel : public CommandSource {
 public:
  TelegramChannel(const char* token, const char* chatId, SharedState& state, LogQueue& log);

  void begin();
  bool enabled() const override;
  size_t poll(thermo::Command* output, size_t capacity) override;
  void notify(const char* text);
  void announceOnlineOnce();

 private:
  bool handle(const telegramMessage& message, thermo::Command& command);

  const char* chatId_;
  SharedState& state_;
  LogQueue& log_;
  bool enabled_;
  bool announced_ = false;
  WiFiClientSecure client_;
  UniversalTelegramBot bot_;
};

class AppCommandChannel : public CommandSource {
 public:
  AppCommandChannel(FirebaseClient& firebase, LogQueue& log);

  bool enabled() const override;
  size_t poll(thermo::Command* output, size_t capacity) override;

 private:
  FirebaseClient& firebase_;
  LogQueue& log_;
};

}
