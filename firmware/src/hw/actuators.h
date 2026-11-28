#pragma once

#include <ESP32Servo.h>

#include <cstdint>

namespace hw {

struct LockServoConfig {
  uint8_t pin;
  uint16_t minUs;
  uint16_t maxUs;
  uint16_t lockedUs;
  uint16_t unlockedUs;
  uint32_t travelMs;
  uint32_t releaseDelayMs;
  bool releaseWhenUnlocked;
  uint16_t nudgeUs;
  uint32_t nudgeStepMs;
};

class LockServo {
 public:
  explicit LockServo(const LockServoConfig& config);
  void begin();
  void setLocked(bool locked, uint32_t nowMs);
  void moveToBlocking(uint16_t targetUs);
  void release();
  void update(uint32_t nowMs);
  void nudge(uint32_t nowMs);
  bool moving() const { return moving_; }

 private:
  void attachIfNeeded();
  static float easeInOut(float progress);

  LockServoConfig config_;
  Servo servo_;
  uint16_t fromUs_;
  uint16_t toUs_;
  uint32_t startedAtMs_ = 0;
  bool moving_ = false;
  bool releasePending_ = false;
  uint32_t arrivedAtMs_ = 0;
  bool nudging_ = false;
  uint32_t nudgeStartedAtMs_ = 0;
};

class Fan {
 public:
  explicit Fan(uint8_t pin) : pin_(pin) {}
  void begin();
  void set(bool on);

 private:
  uint8_t pin_;
};

enum class BuzzerDrive { Level, Tone };

class Buzzer {
 public:
  Buzzer(uint8_t pin, BuzzerDrive drive) : pin_(pin), active_(drive == BuzzerDrive::Level) {}
  void begin();
  void play(uint16_t toneHz);

 private:
  uint8_t pin_;
  bool active_;
  ESP32PWM pwm_;
  int32_t currentHz_ = -1;
};

}
