#pragma once

#include <Arduino.h>

#include <cstddef>

#include "event_sink.h"
#include "net/rtos.h"
#include "thermo_controller.h"

namespace app {

enum class SerialInputKind { None, Command, CardUid };

struct SerialInput {
  SerialInputKind kind = SerialInputKind::None;
  thermo::CommandType command = thermo::CommandType::Silence;
  char text[thermo::EVENT_DETAIL_SIZE] = "";
};

class SerialConsole : public thermo::EventSink {
 public:
  SerialConsole(Stream& stream, net::LogQueue& log);

  void publish(const thermo::Event& event) override;
  void printCsvHeader();
  void printCsv(const thermo::ThermoState& state);
  void printLogs();
  SerialInput readInput();

  template <typename... Args>
  void info(const char* format, Args... args) {
    stream_.printf(format, args...);
    stream_.println();
  }

 private:
  Stream& stream_;
  net::LogQueue& log_;
};

}
