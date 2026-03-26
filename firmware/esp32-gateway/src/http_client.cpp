#include "http_client.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include "config.h"
#include "diagnostics.h"

static WiFiClientSecure sClient;

static String buildDeviceId(uint32_t deviceId) {
  char buf[16];
  snprintf(buf, sizeof(buf), "%lu", static_cast<unsigned long>(deviceId));
  return String(buf);
}

static String buildIdempotencyKey(const QueueItem& item) {
  String base = String(GATEWAY_CODE) + "-" + buildDeviceId(item.deviceId) + "-";
  if (item.seq > 0) {
    return base + String(item.seq);
  }
  return base + String(item.receivedAtMs);
}

void httpInit() {
  if (DEV_INSECURE_TLS) {
    sClient.setInsecure();
  }
}

bool postEvent(const QueueItem& item, int& outHttpCode) {
  HTTPClient http;
  if (!http.begin(sClient, API_URL)) {
    outHttpCode = -1;
    return false;
  }

  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-gateway-key", GATEWAY_KEY);

  StaticJsonDocument<512> doc;
  doc["gatewayCode"] = GATEWAY_CODE;
  doc["idempotencyKey"] = buildIdempotencyKey(item);
  doc["occurredAt"] = item.receivedAtMs;
  doc["deviceId"] = buildDeviceId(item.deviceId);

  JsonObject event = doc.createNestedObject("event");
  event["type"] = eventTypeToString(item.type);

  if (item.latE7 == 0 || item.lonE7 == 0) {
    event["lat"] = nullptr;
    event["lon"] = nullptr;
    event["gpsFix"] = 0;
  } else {
    event["lat"] = item.latE7 / 1e7;
    event["lon"] = item.lonE7 / 1e7;
    event["gpsFix"] = 1;
  }

  if (item.hdopX10 == 0) {
    event["hdop"] = nullptr;
  } else {
    event["hdop"] = item.hdopX10 / 10.0;
  }

  if (item.speedCmps == 0) {
    event["speed"] = nullptr;
  } else {
    event["speed"] = item.speedCmps / 100.0;
  }

  if (item.batteryMv == 0) {
    event["batteryMv"] = nullptr;
  } else {
    event["batteryMv"] = item.batteryMv;
  }

  event["rssi"] = item.rssi;
  event["snr"] = item.snr;
  event["seq"] = item.seq;
  event["flags"] = item.flags;

  String body;
  serializeJson(doc, body);
  outHttpCode = http.POST(body);
  http.end();
  return outHttpCode >= 200 && outHttpCode < 300;
}

void httpOnPostSuccess(HttpWorkerState& state, uint32_t nowMs) {
  state.backoffMs = HTTP_INITIAL_BACKOFF_MS;
  state.nextAttemptAtMs = nowMs;
}

void httpOnPostFailure(HttpWorkerState& state, uint32_t nowMs) {
  state.nextAttemptAtMs = nowMs + state.backoffMs;
  state.backoffMs = min<uint32_t>(state.backoffMs * 2, HTTP_MAX_BACKOFF_MS);
}
