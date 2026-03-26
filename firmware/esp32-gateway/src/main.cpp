#include <Arduino.h>

#include "config.h"
#include "diagnostics.h"
#include "http_client.h"
#include "lora_radio.h"
#include "protocol.h"
#include "queue.h"
#include "wifi_net.h"

EventQueue gQueue;
HttpWorkerState gHttpState;

static void enqueueParsed(const ParsedPacket& p) {
  QueueItem item;
  item.receivedAtMs = p.occurredAtMs;
  item.deviceId = p.deviceId;
  item.seq = p.seq;
  item.type = p.type;
  item.flags = p.flags;
  item.latE7 = p.latE7;
  item.lonE7 = p.lonE7;
  item.speedCmps = p.speedCmps;
  item.hdopX10 = p.hdopX10;
  item.batteryMv = p.batteryMv;
  item.rssi = p.rssi;
  item.snr = p.snr;
  gQueue.enqueue(item);
}

void setup() {
  Serial.begin(115200);
  protocolInit();
  wifiInit();
  httpInit();

  if (!SIMULATE_INPUT && !loraInit()) {
    diagLog("[boot] LoRa failed, continuing for diagnostics");
  }

  diagLog("[boot] gateway starting, simulate=%d", SIMULATE_INPUT ? 1 : 0);
}

void loop() {
  const uint32_t nowMs = millis();

  if (!SIMULATE_INPUT) {
    uint8_t raw[64];
    size_t rawLen = 0;
    int rssi = 0;
    float snr = 0;

    if (loraPoll(raw, sizeof(raw), rawLen, rssi, snr)) {
      ParseResult parsed = parseAndValidatePacket(raw, rawLen, nowMs, rssi, snr);
      if (parsed.ok) {
        gDiag.rxOk++;
        enqueueParsed(parsed.packet);
      } else {
        if (strcmp(parsed.error, "replay") == 0) {
          gDiag.replayDropped++;
        } else {
          gDiag.rxInvalid++;
        }
      }
    }
  } else {
    static uint32_t nextSimAt = 0;
    if (nowMs >= nextSimAt) {
      ParsedPacket p = makeSimulatedPacket(nowMs);
      enqueueParsed(p);
      nextSimAt = nowMs + random(2000, 5001);
    }
  }

  wifiEnsureConnected(nowMs);

  // Dedicated network worker with backoff. It only touches queue head; LoRa polling remains non-blocking.
  if (!gQueue.empty() && wifiIsReady() && nowMs >= gHttpState.nextAttemptAtMs) {
    QueueItem head;
    if (gQueue.peek(head)) {
      int httpCode = -1;
      bool ok = postEvent(head, httpCode);
      diagLog("[http] code=%d queue=%u", httpCode, static_cast<unsigned>(gQueue.size()));
      if (ok) {
        gQueue.pop();
        gDiag.postOk++;
        httpOnPostSuccess(gHttpState, nowMs);
      } else {
        gDiag.postFail++;
        httpOnPostFailure(gHttpState, nowMs);
      }
    }
  }

  diagPrintCounters(nowMs);
}
