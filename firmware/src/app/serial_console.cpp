#include "serial_console.h"

#include "text.h"

namespace app {

namespace {
struct SerialKeyword {
  const char* text;
  thermo::CommandType command;
};

constexpr SerialKeyword KEYWORDS[] = {
    {"SILENCE", thermo::CommandType::Silence},
    {"COLD_CHAIN", thermo::CommandType::UseColdChain},
    {"CONTROLLED_ROOM", thermo::CommandType::UseControlledRoom},
    {"LOCK", thermo::CommandType::Lock},
    {"UNSILENCE", thermo::CommandType::Unsilence},
    {"CALIBRATE", thermo::CommandType::Calibrate},
    {"FAN_AUTO", thermo::CommandType::FanAuto},
    {"FAN_ON", thermo::CommandType::FanOn},
    {"FAN_OFF", thermo::CommandType::FanOff},
    {"LOCATE", thermo::CommandType::Locate},
    {"SELF_TEST", thermo::CommandType::RunSelfTest},
    {"REBOOT", thermo::CommandType::Reboot},
    {"RESET_STATS", thermo::CommandType::ResetStats},
};
constexpr const char* CSV_HEADER =
    "t_s,t_in_c,t_out_c,hum_pct,dist_cm,occupancy_pct,door_open,fan_on,locked,alarm,alarm_reason,safe_min_c,"
    "safe_max_c,dist_lower_cm,occupancy_upper_pct,occupancy_lower_pct";

void printOptional(Stream& stream, std::optional<float> value, int decimals) {
  if (value) {
    stream.print(*value, decimals);
  } else {
    stream.print("");
  }
  stream.print(',');
}

void printOptionalPercent(Stream& stream, std::optional<int> value, bool last = false) {
  if (value) stream.print(*value);
  if (!last) stream.print(',');
}
}

SerialConsole::SerialConsole(Stream& stream, net::LogQueue& log) : stream_(stream), log_(log) {}

void SerialConsole::publish(const thermo::Event& event) {
  stream_.printf("EVENT,%lu,%s,%s\n", static_cast<unsigned long>(millis() / 1000), thermo::eventTypeCode(event.type),
                 event.detail);
}

void SerialConsole::printCsvHeader() { stream_.println(CSV_HEADER); }

void SerialConsole::printCsv(const thermo::ThermoState& state) {
  stream_.print(state.uptimeS);
  stream_.print(',');
  printOptional(stream_, state.insideSensorFault ? std::nullopt : state.insideC, 2);
  printOptional(stream_, state.ambient ? std::optional<float>(state.ambient->temperatureC) : std::nullopt, 1);
  printOptional(stream_, state.ambient ? std::optional<float>(state.ambient->humidityPct) : std::nullopt, 0);
  printOptional(stream_, state.distanceCm, 1);
  stream_.printf("%d,%d,%d,%d,%d,%s,%.1f,%.1f,", state.occupancyPct, state.lidOpen, state.fanOn, state.locked,
                 state.alarmReason != thermo::AlarmReason::Ok, thermo::alarmReasonCode(state.alarmReason),
                 static_cast<double>(state.safeMinC), static_cast<double>(state.safeMaxC));
  printOptional(stream_, state.lowerDistanceCm, 1);
  printOptionalPercent(stream_, state.upperOccupancyPct);
  printOptionalPercent(stream_, state.lowerOccupancyPct, true);
  stream_.println();
}

void SerialConsole::printLogs() {
  net::LogLine line;
  while (log_.tryReceive(line)) {
    stream_.print("LOG,");
    stream_.println(line.text);
  }
}

SerialInput SerialConsole::readInput() {
  SerialInput input;
  if (!stream_.available()) return input;
  String line = stream_.readStringUntil('\n');
  line.trim();
  line.toUpperCase();
  if (line.isEmpty()) return input;
  thermo::copyText(input.text, sizeof(input.text), line.c_str());
  input.kind = SerialInputKind::CardUid;
  for (const SerialKeyword& keyword : KEYWORDS) {
    if (line == keyword.text) {
      input.kind = SerialInputKind::Command;
      input.command = keyword.command;
    }
  }
  return input;
}

}
