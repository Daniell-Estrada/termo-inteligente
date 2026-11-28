#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "contract.h"

namespace thermo {

constexpr size_t COMMAND_ID_SIZE = 32;
constexpr size_t MAX_PENDING_COMMANDS = 4;

struct PendingCommand {
  char id[COMMAND_ID_SIZE];
  std::optional<Command> command;
  std::optional<uint64_t> issuedAtMs;
};

size_t parsePendingCommands(const char* json, PendingCommand* output, size_t capacity);
bool isFreshCommand(std::optional<uint64_t> issuedAtMs, std::optional<uint64_t> nowEpochMs, uint32_t maxAgeMs);

}
