#pragma once

#include "actuators.h"
#include "config.h"

namespace hw {

constexpr BuzzerDrive BUZZER_DRIVE = BuzzerDrive::Tone;

inline LockServoConfig lockServoConfig() {
  return LockServoConfig{config::pin::SERVO,         config::SERVO_MIN_US,           config::SERVO_MAX_US,
                         config::SERVO_LOCKED_US,    config::SERVO_UNLOCKED_US,      config::SERVO_TRAVEL_MS,
                         config::SERVO_RELEASE_DELAY_MS, config::SERVO_RELEASE_WHEN_UNLOCKED, config::SERVO_NUDGE_US,
                         config::SERVO_NUDGE_STEP_MS};
}

}
