#pragma once

#include <Arduino.h>

class DoorController {
 public:
  explicit DoorController(uint8_t relayPin);
  void begin();
  void unlockFor(uint32_t durationMs, uint32_t nowMs);
  void setFireMode(bool fireActive);
  void update(uint32_t nowMs);
  bool isUnlocked() const;

 private:
  uint8_t relayPin_;
  bool fireMode_;
  bool unlocked_;
  uint32_t unlockUntilMs_;
};
