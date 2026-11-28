#include "command_parser.h"

#include <ArduinoJson.h>

#include "text.h"

namespace thermo {

size_t parsePendingCommands(const char* json, PendingCommand* output, size_t capacity) {
  if (json == nullptr || capacity == 0) return 0;
  JsonDocument document;
  if (deserializeJson(document, json) != DeserializationError::Ok) return 0;
  JsonObjectConst commands = document.as<JsonObjectConst>();
  if (commands.isNull()) return 0;
  size_t count = 0;
  for (JsonPairConst entry : commands) {
    if (count >= capacity) break;
    PendingCommand& pending = output[count++];
    copyText(pending.id, sizeof(pending.id), entry.key().c_str());
    pending.command.reset();
    pending.issuedAtMs.reset();
    JsonObjectConst body = entry.value().as<JsonObjectConst>();
    if (body.isNull()) continue;
    if (body["ts"].is<uint64_t>()) pending.issuedAtMs = body["ts"].as<uint64_t>();
    const std::optional<CommandType> type = parseCommandType(body["type"].as<const char*>());
    const char* by = body["by"].as<const char*>();
    if (!type || by == nullptr || *by == '\0') continue;
    pending.command = makeCommand(*type, by);
  }
  return count;
}

bool isFreshCommand(std::optional<uint64_t> issuedAtMs, std::optional<uint64_t> nowEpochMs, uint32_t maxAgeMs) {
  if (!issuedAtMs || !nowEpochMs) return false;
  if (*issuedAtMs > *nowEpochMs) return *issuedAtMs - *nowEpochMs <= maxAgeMs;
  return *nowEpochMs - *issuedAtMs <= maxAgeMs;
}

}
