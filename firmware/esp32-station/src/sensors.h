#pragma once

#include <Arduino.h>

class Sensors {
 public:
  Sensors(uint8_t irPin, uint8_t smokePin);
  void begin();
  bool isDoorBlocked() const;
  uint16_t readSmokeRaw() const;

 private:
  uint8_t irPin_;
  uint8_t smokePin_;
};
