#pragma once

#include <Arduino.h>

enum class BuzzerMode {
  SILENT,
  ACCESS_DENIED_BEEP,
  TAILGATE_ALERT,
  FIRE_ALARM,
};

class BuzzerController {
 public:
  explicit BuzzerController(uint8_t pin);
  void begin();
  void setMode(BuzzerMode mode);
  void triggerDeniedBeep(uint32_t nowMs);
  void triggerTailgateAlert(uint32_t nowMs);
  void update(uint32_t nowMs);

 private:
  void playTone(uint16_t frequencyHz, uint8_t duty);
  void stopTone();

  uint8_t pin_;
  BuzzerMode mode_;
  uint32_t modeUntilMs_;
};
