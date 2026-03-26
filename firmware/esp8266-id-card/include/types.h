#pragma once

#include <Arduino.h>

enum class MsgType : uint8_t {
  LOCATION_PING = 1,
  PANIC_ALERT = 2,
  DISTANCE_ALERT = 3,
  LOW_BATTERY = 4,
  HEARTBEAT = 5,
};

struct TelemetryData {
  bool gpsFix;
  bool panicActive;
  bool lowBattery;
  int32_t latE7;
  int32_t lonE7;
  uint16_t speedCmps;
  uint16_t hdopX10;
  uint16_t batteryMv;
};
