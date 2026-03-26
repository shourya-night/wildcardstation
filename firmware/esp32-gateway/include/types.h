#pragma once

#include <Arduino.h>

enum class EventType : uint8_t {
  LOCATION_PING = 1,
  PANIC_ALERT = 2,
  DISTANCE_ALERT = 3,
  LOW_BATTERY = 4,
  HEARTBEAT = 5,
  UNKNOWN = 255,
};

struct ParsedPacket {
  EventType type;
  uint32_t deviceId;
  uint16_t seq;
  uint8_t flags;
  int32_t latE7;
  int32_t lonE7;
  uint16_t speedCmps;
  uint16_t hdopX10;
  uint16_t batteryMv;
  uint32_t occurredAtMs;
  int rssi;
  float snr;
};

struct QueueItem {
  uint32_t receivedAtMs;
  uint32_t deviceId;
  uint16_t seq;
  EventType type;
  uint8_t flags;
  int32_t latE7;
  int32_t lonE7;
  uint16_t speedCmps;
  uint16_t hdopX10;
  uint16_t batteryMv;
  int rssi;
  float snr;
};

inline const char* eventTypeToString(EventType t) {
  switch (t) {
    case EventType::LOCATION_PING:
      return "LOCATION_PING";
    case EventType::PANIC_ALERT:
      return "PANIC_ALERT";
    case EventType::DISTANCE_ALERT:
      return "DISTANCE_ALERT";
    case EventType::LOW_BATTERY:
      return "LOW_BATTERY";
    case EventType::HEARTBEAT:
      return "HEARTBEAT";
    default:
      return "UNKNOWN";
  }
}
