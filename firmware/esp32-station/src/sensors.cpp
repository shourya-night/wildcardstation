#include "sensors.h"

#include "config.h"

Sensors::Sensors(uint8_t irPin, uint8_t smokePin) : irPin_(irPin), smokePin_(smokePin) {}

void Sensors::begin() {
  pinMode(irPin_, INPUT);
  analogReadResolution(12);
}

bool Sensors::isDoorBlocked() const {
  return digitalRead(irPin_) == Config::IR_BLOCKED_LEVEL;
}

uint16_t Sensors::readSmokeRaw() const {
  return analogRead(smokePin_);
}
