#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

#include <atomic>
#include <cstdarg>
#include <cstddef>
#include <cstdio>

#include "thermo_controller.h"

namespace net {

template <typename T>
class RtosQueue {
 public:
  explicit RtosQueue(size_t length) : handle_(xQueueCreate(length, sizeof(T))) {}
  bool trySend(const T& item) { return xQueueSend(handle_, &item, 0) == pdTRUE; }
  bool tryReceive(T& item) { return xQueueReceive(handle_, &item, 0) == pdTRUE; }
  size_t waiting() const { return uxQueueMessagesWaiting(handle_); }

 private:
  QueueHandle_t handle_;
};

struct LogLine {
  char text[120];
};

class LogQueue {
 public:
  explicit LogQueue(size_t length) : queue_(length) {}

  void printf(const char* format, ...) __attribute__((format(printf, 2, 3))) {
    LogLine line;
    va_list arguments;
    va_start(arguments, format);
    std::vsnprintf(line.text, sizeof(line.text), format, arguments);
    va_end(arguments);
    queue_.trySend(line);
  }

  bool tryReceive(LogLine& line) { return queue_.tryReceive(line); }

 private:
  RtosQueue<LogLine> queue_;
};

class SharedState {
 public:
  SharedState() : mutex_(xSemaphoreCreateMutex()) {}

  void store(const thermo::ThermoState& state) {
    xSemaphoreTake(mutex_, portMAX_DELAY);
    state_ = state;
    xSemaphoreGive(mutex_);
  }

  thermo::ThermoState load() {
    xSemaphoreTake(mutex_, portMAX_DELAY);
    const thermo::ThermoState copy = state_;
    xSemaphoreGive(mutex_);
    return copy;
  }

 private:
  SemaphoreHandle_t mutex_;
  thermo::ThermoState state_{};
};

struct NetworkSnapshot {
  bool wifiConfigured;
  bool wifiConnected;
  int rssiDbm;
  bool cloudConfigured;
  bool cloudOk;
  bool telegramEnabled;
};

class NetworkStatus {
 public:
  void setConfigured(bool wifi, bool cloud, bool telegram) {
    wifiConfigured_ = wifi;
    cloudConfigured_ = cloud;
    telegramEnabled_ = telegram;
  }
  void setWifi(bool connected, int rssiDbm) {
    wifiConnected_ = connected;
    rssiDbm_ = rssiDbm;
  }
  void setCloudOk(bool ok) { cloudOk_ = ok; }
  void setEventInFlight(bool inFlight) { eventInFlight_ = inFlight; }
  bool eventInFlight() const { return eventInFlight_; }

  NetworkSnapshot snapshot() const {
    return NetworkSnapshot{wifiConfigured_, wifiConnected_, rssiDbm_, cloudConfigured_, cloudOk_, telegramEnabled_};
  }

 private:
  std::atomic<bool> wifiConfigured_{false};
  std::atomic<bool> wifiConnected_{false};
  std::atomic<int> rssiDbm_{0};
  std::atomic<bool> cloudConfigured_{false};
  std::atomic<bool> cloudOk_{false};
  std::atomic<bool> telegramEnabled_{false};
  std::atomic<bool> eventInFlight_{false};
};

using EventQueue = RtosQueue<thermo::Event>;
using CommandQueue = RtosQueue<thermo::Command>;

class QueueEventSink : public thermo::EventSink {
 public:
  explicit QueueEventSink(EventQueue& queue) : queue_(queue) {}
  void publish(const thermo::Event& event) override { queue_.trySend(event); }

 private:
  EventQueue& queue_;
};

}
