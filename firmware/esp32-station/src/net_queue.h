#pragma once

#include <Arduino.h>

#include <WiFiClientSecure.h>

enum class EventType {
  ATTENDANCE_SCAN,
  PIN_UNLOCK,
  TAILGATING_ALERT,
  FIRE_ALERT,
};

enum class EventResult {
  NONE,
  AUTHORIZED,
  UNAUTHORIZED,
};

struct StationEvent {
  EventType type;
  EventResult result;
  uint64_t occurredAtMs;
  uint16_t smoke;
  char rfidUid[16];
  char extra[64];
  char idempotencyKey[40];
};

class NetQueue {
 public:
  explicit NetQueue(size_t capacity = 32);
  bool begin();
  bool enqueue(const StationEvent& event);
  void process(uint32_t nowMs, bool wifiConnected);
  size_t size() const;
  bool isFull() const;

 private:
  bool postEvent(const StationEvent& event);
  static const char* eventTypeToStr(EventType type);
  static const char* eventResultToStr(EventResult result);

  static constexpr size_t kMaxEvents = 40;
  StationEvent events_[kMaxEvents];
  size_t capacity_;
  size_t head_;
  size_t tail_;
  size_t count_;

  uint8_t failCount_;
  uint32_t nextAttemptMs_;
  WiFiClientSecure secureClient_;
};
