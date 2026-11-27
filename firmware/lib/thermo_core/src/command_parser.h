#pragma once

#include <cstddef>
#include <optional>

#include "contract.h"

namespace thermo {

constexpr size_t COMMAND_ID_SIZE = 32;
constexpr size_t MAX_PENDING_COMMANDS = 4;

struct PendingCommand {
  char id[COMMAND_ID_SIZE];
  std::optional<Command> command;
};

size_t parsePendingCommands(const char* json, PendingCommand* output, size_t capacity);

}
