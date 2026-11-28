#pragma once

#include <cstddef>
#include <cstdint>

#include "contract.h"
#include "thermo_controller.h"

namespace thermo {

constexpr size_t READING_JSON_SIZE = 640;
constexpr size_t EVENT_JSON_SIZE = 160;

size_t serializeReading(const ThermoState& state, uint32_t sequence, char* buffer, size_t capacity);
size_t serializeEvent(const Event& event, char* buffer, size_t capacity);
size_t escapeJson(const char* text, char* buffer, size_t capacity);

}
