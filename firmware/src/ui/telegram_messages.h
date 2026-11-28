#pragma once

#include <cstddef>

#include "contract.h"
#include "thermo_controller.h"

namespace ui {

constexpr size_t TELEGRAM_MESSAGE_SIZE = 448;

bool telegramNotification(const thermo::Event& event, const thermo::ThermoState& state, char* buffer, size_t capacity);
void telegramStatus(const thermo::ThermoState& state, char* buffer, size_t capacity);

}
