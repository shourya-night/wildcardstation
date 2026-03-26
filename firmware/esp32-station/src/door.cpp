#include "door.h"

DoorController::DoorController(uint8_t relayPin)
    : relayPin_(relayPin), fireMode_(false), unlocked_(false), unlockUntilMs_(0) {}

void DoorController::begin() {
  pinMode(relayPin_, OUTPUT);
  digitalWrite(relayPin_, LOW);
}

void DoorController::unlockFor(uint32_t durationMs, uint32_t nowMs) {
  unlocked_ = true;
  unlockUntilMs_ = nowMs + durationMs;
  digitalWrite(relayPin_, HIGH);
}

void DoorController::setFireMode(bool fireActive) {
  fireMode_ = fireActive;
  if (fireMode_) {
    unlocked_ = true;
    digitalWrite(relayPin_, HIGH);
  }
}

void DoorController::update(uint32_t nowMs) {
  if (fireMode_) {
    digitalWrite(relayPin_, HIGH);
    return;
  }

  if (unlocked_ && (int32_t)(nowMs - unlockUntilMs_) >= 0) {
    unlocked_ = false;
    digitalWrite(relayPin_, LOW);
  }
}

bool DoorController::isUnlocked() const { return fireMode_ || unlocked_; }
