#include "net_queue.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>

#include "config.h"

NetQueue::NetQueue(size_t capacity)
    : capacity_(capacity > kMaxEvents ? kMaxEvents : capacity),
      head_(0),
      tail_(0),
      count_(0),
      failCount_(0),
      nextAttemptMs_(0) {}

bool NetQueue::begin() {
  if (Config::DEV_INSECURE_TLS) {
    secureClient_.setInsecure();
  }
  return true;
}

bool NetQueue::enqueue(const StationEvent& event) {
  if (count_ >= capacity_) {
    return false;
  }
  events_[tail_] = event;
  tail_ = (tail_ + 1) % capacity_;
  ++count_;
  return true;
}

void NetQueue::process(uint32_t nowMs, bool wifiConnected) {
  if (count_ == 0 || !wifiConnected || (int32_t)(nowMs - nextAttemptMs_) < 0) {
    return;
  }

  const StationEvent& ev = events_[head_];
  if (postEvent(ev)) {
    head_ = (head_ + 1) % capacity_;
    --count_;
    failCount_ = 0;
    nextAttemptMs_ = nowMs;
    return;
  }

  if (failCount_ < 10) {
    ++failCount_;
  }
  const uint32_t backoff = min(Config::NET_BACKOFF_MAX_MS, Config::NET_BACKOFF_BASE_MS << failCount_);
  nextAttemptMs_ = nowMs + backoff;
}

size_t NetQueue::size() const { return count_; }

bool NetQueue::isFull() const { return count_ >= capacity_; }

bool NetQueue::postEvent(const StationEvent& event) {
  HTTPClient http;
  if (!http.begin(secureClient_, Config::INGEST_URL)) {
    return false;
  }

  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-station-key", Config::STATION_KEY);

  StaticJsonDocument<512> doc;
  doc["stationCode"] = Config::STATION_CODE;
  doc["idempotencyKey"] = event.idempotencyKey;
  doc["occurredAt"] = event.occurredAtMs;

  JsonObject evt = doc.createNestedObject("event");
  evt["type"] = eventTypeToStr(event.type);
  if (event.rfidUid[0] != '\0') {
    evt["rfidUid"] = event.rfidUid;
  }
  if (event.result != EventResult::NONE) {
    evt["result"] = eventResultToStr(event.result);
  }
  if (event.smoke > 0) {
    evt["smoke"] = event.smoke;
  }
  if (event.extra[0] != '\0') {
    JsonObject extra = evt.createNestedObject("extra");
    extra["message"] = event.extra;
  }

  char payload[512];
  const size_t n = serializeJson(doc, payload, sizeof(payload));
  const int code = http.POST((uint8_t*)payload, n);
  http.end();
  return code >= 200 && code < 300;
}

const char* NetQueue::eventTypeToStr(EventType type) {
  switch (type) {
    case EventType::ATTENDANCE_SCAN:
      return "ATTENDANCE_SCAN";
    case EventType::PIN_UNLOCK:
      return "PIN_UNLOCK";
    case EventType::TAILGATING_ALERT:
      return "TAILGATING_ALERT";
    case EventType::FIRE_ALERT:
      return "FIRE_ALERT";
  }
  return "ATTENDANCE_SCAN";
}

const char* NetQueue::eventResultToStr(EventResult result) {
  switch (result) {
    case EventResult::AUTHORIZED:
      return "AUTHORIZED";
    case EventResult::UNAUTHORIZED:
      return "UNAUTHORIZED";
    case EventResult::NONE:
      return "";
  }
  return "";
}
