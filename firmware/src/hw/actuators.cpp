#include "actuators.h"

#include <cmath>

namespace hw {

namespace {
constexpr int SERVO_PERIOD_HZ = 50;
constexpr uint32_t BUZZER_BASE_HZ = 2000;
constexpr uint8_t BUZZER_RESOLUTION_BITS = 10;
constexpr uint8_t BUZZER_LEDC_CHANNEL = 6;
constexpr uint32_t BLOCKING_STEP_MS = 20;
}

LockServo::LockServo(const LockServoConfig& config)
    : config_(config), fromUs_(config.lockedUs), toUs_(config.lockedUs) {}

void LockServo::begin() {
  for (int timer = 0; timer < 4; ++timer) ESP32PWM::allocateTimer(timer);
  servo_.setPeriodHertz(SERVO_PERIOD_HZ);
  attachIfNeeded();
  servo_.writeMicroseconds(config_.lockedUs);
  fromUs_ = toUs_ = config_.lockedUs;
}

void LockServo::attachIfNeeded() {
  if (!servo_.attached()) servo_.attach(config_.pin, config_.minUs, config_.maxUs);
}

float LockServo::easeInOut(float progress) { return (1.0f - std::cos(static_cast<float>(PI) * progress)) / 2.0f; }

void LockServo::setLocked(bool locked, uint32_t nowMs) {
  const uint16_t target = locked ? config_.lockedUs : config_.unlockedUs;
  if (target == toUs_ && !moving_) return;
  attachIfNeeded();
  fromUs_ = toUs_;
  toUs_ = target;
  startedAtMs_ = nowMs;
  moving_ = true;
  releasePending_ = false;
}

void LockServo::nudge(uint32_t nowMs) {
  if (moving_ || toUs_ != config_.lockedUs) return;
  attachIfNeeded();
  nudging_ = true;
  nudgeStartedAtMs_ = nowMs;
}

void LockServo::update(uint32_t nowMs) {
  if (nudging_) {
    const uint32_t step = (nowMs - nudgeStartedAtMs_) / config_.nudgeStepMs;
    if (step >= 4 || moving_) {
      nudging_ = false;
      servo_.writeMicroseconds(toUs_);
    } else {
      servo_.writeMicroseconds(step % 2 == 0 ? config_.lockedUs + config_.nudgeUs : config_.lockedUs);
    }
  }
  if (releasePending_ && nowMs - arrivedAtMs_ >= config_.releaseDelayMs) {
    release();
    releasePending_ = false;
  }
  if (!moving_) return;
  const uint32_t elapsed = nowMs - startedAtMs_;
  if (elapsed >= config_.travelMs) {
    servo_.writeMicroseconds(toUs_);
    moving_ = false;
    arrivedAtMs_ = nowMs;
    releasePending_ = config_.releaseWhenUnlocked && toUs_ == config_.unlockedUs;
    return;
  }
  const float progress = easeInOut(static_cast<float>(elapsed) / static_cast<float>(config_.travelMs));
  servo_.writeMicroseconds(fromUs_ + static_cast<int>((toUs_ - fromUs_) * progress));
}

void LockServo::moveToBlocking(uint16_t targetUs) {
  attachIfNeeded();
  const uint16_t startUs = toUs_;
  for (uint32_t elapsed = 0; elapsed <= config_.travelMs; elapsed += BLOCKING_STEP_MS) {
    const float progress = easeInOut(static_cast<float>(elapsed) / static_cast<float>(config_.travelMs));
    servo_.writeMicroseconds(startUs + static_cast<int>((targetUs - startUs) * progress));
    delay(BLOCKING_STEP_MS);
  }
  servo_.writeMicroseconds(targetUs);
  fromUs_ = toUs_ = targetUs;
  moving_ = false;
}

void LockServo::release() {
  if (servo_.attached()) servo_.detach();
}

void Fan::begin() {
  pinMode(pin_, OUTPUT);
  digitalWrite(pin_, LOW);
}

void Fan::set(bool on) { digitalWrite(pin_, on ? HIGH : LOW); }

void Buzzer::begin() {
  if (active_) {
    pinMode(pin_, OUTPUT);
    digitalWrite(pin_, LOW);
  } else {
    ledcAttachChannel(pin_, BUZZER_BASE_HZ, BUZZER_RESOLUTION_BITS, BUZZER_LEDC_CHANNEL);
    ledcWrite(pin_, 0);
  }
  play(0);
}

void Buzzer::play(uint16_t toneHz) {
  if (static_cast<int32_t>(toneHz) == currentHz_) return;
  currentHz_ = toneHz;
  if (active_) {
    digitalWrite(pin_, toneHz > 0 ? HIGH : LOW);
  } else if (toneHz == 0) {
    ledcWrite(pin_, 0);
  } else {
    ledcWriteTone(pin_, toneHz);
  }
}

}
