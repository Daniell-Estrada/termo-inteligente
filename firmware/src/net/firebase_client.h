#pragma once

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include <cstdint>

#include "rtos.h"

namespace net {

class FirebaseClient {
 public:
  FirebaseClient(const char* baseUrl, const char* secret, uint16_t timeoutMs, LogQueue& log);

  void begin();
  bool configured() const;
  bool put(const char* path, const char* json);
  bool post(const char* path, const char* json);
  bool get(const char* path, const char* query, String& body);
  bool remove(const char* path);
  void resetConnection();
  uint32_t consecutiveFailures() const { return consecutiveFailures_; }
  uint32_t lastSuccessMs() const { return lastSuccessMs_; }

 private:
  String urlFor(const char* path, const char* query) const;
  bool send(const char* method, const char* path, const char* json, String* body, const char* query = "");

  const char* baseUrl_;
  const char* secret_;
  uint16_t timeoutMs_;
  LogQueue& log_;
  WiFiClientSecure client_;
  HTTPClient http_;
  uint32_t consecutiveFailures_ = 0;
  uint32_t lastSuccessMs_ = 0;
};

}
