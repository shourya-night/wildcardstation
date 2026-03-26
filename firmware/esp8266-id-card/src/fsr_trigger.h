#pragma once

#include <Arduino.h>

struct FsrConfig {
  uint8_t analogPin;
  uint16_t triggerThreshold;
  uint16_t releaseThreshold;
  uint32_t holdMs;
  bool doubleSqueezeEnabled;
  uint32_t doubleSqueezeWindowMs;
};

class FsrTrigger {
 public:
  enum class State : uint8_t { IDLE, HOLDING, WAIT_SECOND_PRESS, WAIT_SECOND_RELEASE };

  void begin(const FsrConfig& cfg);
  void poll(uint32_t nowMs);

  bool consumePanicEvent();
  bool isPressed() const;
  bool isArmed() const;
  uint16_t raw() const;

 private:

  FsrConfig cfg_ = {};
  State state_ = State::IDLE;
  uint16_t raw_ = 0;
  uint32_t holdStartMs_ = 0;
  uint32_t windowStartMs_ = 0;
  bool armed_ = true;
  bool panicEvent_ = false;

  void setState(State next);
};
