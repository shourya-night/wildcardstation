#include "fsr_trigger.h"

namespace {
const char* stateName(FsrTrigger::State s) {
  switch (s) {
    case FsrTrigger::State::IDLE:
      return "IDLE";
    case FsrTrigger::State::HOLDING:
      return "HOLDING";
    case FsrTrigger::State::WAIT_SECOND_PRESS:
      return "WAIT_SECOND_PRESS";
    case FsrTrigger::State::WAIT_SECOND_RELEASE:
      return "WAIT_SECOND_RELEASE";
    default:
      return "?";
  }
}
}  // namespace

void FsrTrigger::begin(const FsrConfig& cfg) {
  cfg_ = cfg;
  pinMode(cfg_.analogPin, INPUT);
  state_ = State::IDLE;
  armed_ = true;
  panicEvent_ = false;
  holdStartMs_ = 0;
  windowStartMs_ = 0;
}

void FsrTrigger::setState(State next) {
  if (state_ != next) {
    Serial.print(F("[FSR] state "));
    Serial.print(stateName(state_));
    Serial.print(F(" -> "));
    Serial.println(stateName(next));
    state_ = next;
  }
}

void FsrTrigger::poll(uint32_t nowMs) {
  raw_ = static_cast<uint16_t>(analogRead(cfg_.analogPin));
  const bool aboveTrigger = raw_ >= cfg_.triggerThreshold;
  const bool belowRelease = raw_ <= cfg_.releaseThreshold;

  if (!armed_) {
    if (belowRelease) {
      armed_ = true;
      Serial.println(F("[FSR] re-armed"));
    }
    return;
  }

  switch (state_) {
    case State::IDLE:
      if (aboveTrigger) {
        holdStartMs_ = nowMs;
        setState(State::HOLDING);
      }
      break;

    case State::HOLDING:
      if (!aboveTrigger) {
        setState(State::IDLE);
      } else if (nowMs - holdStartMs_ >= cfg_.holdMs) {
        if (!cfg_.doubleSqueezeEnabled) {
          panicEvent_ = true;
          armed_ = false;
          Serial.println(F("[FSR] panic triggered (single squeeze)"));
          setState(State::IDLE);
        } else {
          windowStartMs_ = nowMs;
          setState(State::WAIT_SECOND_PRESS);
          Serial.println(F("[FSR] first squeeze accepted, waiting for second"));
        }
      }
      break;

    case State::WAIT_SECOND_PRESS:
      if (nowMs - windowStartMs_ > cfg_.doubleSqueezeWindowMs) {
        Serial.println(F("[FSR] double-squeeze timeout"));
        setState(State::IDLE);
      } else if (belowRelease) {
        setState(State::WAIT_SECOND_RELEASE);
      }
      break;

    case State::WAIT_SECOND_RELEASE:
      if (nowMs - windowStartMs_ > cfg_.doubleSqueezeWindowMs) {
        Serial.println(F("[FSR] double-squeeze timeout"));
        setState(State::IDLE);
      } else if (aboveTrigger) {
        panicEvent_ = true;
        armed_ = false;
        Serial.println(F("[FSR] panic triggered (double squeeze)"));
        setState(State::IDLE);
      }
      break;
  }
}

bool FsrTrigger::consumePanicEvent() {
  const bool fired = panicEvent_;
  panicEvent_ = false;
  return fired;
}

bool FsrTrigger::isPressed() const { return raw_ >= cfg_.triggerThreshold; }

bool FsrTrigger::isArmed() const { return armed_; }

uint16_t FsrTrigger::raw() const { return raw_; }
