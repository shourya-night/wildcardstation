#include "buzzer.h"

namespace {
constexpr uint8_t BUZZER_CHANNEL = 0;
constexpr uint8_t BUZZER_RESOLUTION = 8;
constexpr uint16_t DENIED_HZ = 1400;
constexpr uint16_t ALERT_HZ = 2200;
constexpr uint16_t FIRE_HZ_A = 1200;
constexpr uint16_t FIRE_HZ_B = 1800;
}  // namespace

BuzzerController::BuzzerController(uint8_t pin) : pin_(pin), mode_(BuzzerMode::SILENT), modeUntilMs_(0) {}

void BuzzerController::begin() {
  ledcSetup(BUZZER_CHANNEL, 2000, BUZZER_RESOLUTION);
  ledcAttachPin(pin_, BUZZER_CHANNEL);
  stopTone();
}

void BuzzerController::setMode(BuzzerMode mode) {
  mode_ = mode;
  if (mode_ == BuzzerMode::SILENT) {
    stopTone();
  }
}

void BuzzerController::triggerDeniedBeep(uint32_t nowMs) {
  mode_ = BuzzerMode::ACCESS_DENIED_BEEP;
  modeUntilMs_ = nowMs + 300;
}

void BuzzerController::triggerTailgateAlert(uint32_t nowMs) {
  mode_ = BuzzerMode::TAILGATE_ALERT;
  modeUntilMs_ = nowMs + 1500;
}

void BuzzerController::update(uint32_t nowMs) {
  switch (mode_) {
    case BuzzerMode::SILENT:
      stopTone();
      return;

    case BuzzerMode::ACCESS_DENIED_BEEP:
      if ((int32_t)(nowMs - modeUntilMs_) >= 0) {
        mode_ = BuzzerMode::SILENT;
        stopTone();
      } else {
        playTone(DENIED_HZ, 128);
      }
      return;

    case BuzzerMode::TAILGATE_ALERT:
      if ((int32_t)(nowMs - modeUntilMs_) >= 0) {
        mode_ = BuzzerMode::SILENT;
        stopTone();
      } else {
        const bool on = ((nowMs / 150) % 2) == 0;
        if (on) {
          playTone(ALERT_HZ, 180);
        } else {
          stopTone();
        }
      }
      return;

    case BuzzerMode::FIRE_ALARM: {
      const bool phase = ((nowMs / 350) % 2) == 0;
      playTone(phase ? FIRE_HZ_A : FIRE_HZ_B, 180);
      return;
    }
  }
}

void BuzzerController::playTone(uint16_t frequencyHz, uint8_t duty) {
  ledcWriteTone(BUZZER_CHANNEL, frequencyHz);
  ledcWrite(BUZZER_CHANNEL, duty);
}

void BuzzerController::stopTone() { ledcWrite(BUZZER_CHANNEL, 0); }
