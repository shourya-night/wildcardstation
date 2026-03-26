#include <Arduino.h>
#include <EEPROM.h>

#include "config.h"
#include "fsr_trigger.h"
#include "gps.h"
#include "lora_tx.h"
#include "protocol.h"
#include "types.h"
#include "pins.h"

namespace {
struct SeqStorage {
  uint16_t magic;
  uint16_t seq;
};

FsrTrigger fsr;
uint8_t packet[Protocol::PACKET_LEN];

uint16_t nextSeq = 1;
uint32_t lastNormalSendMs = 0;
uint32_t lastPanicSendMs = 0;
uint32_t lastHeartbeatMs = 0;
uint32_t panicUntilMs = 0;

bool panicModeActive(uint32_t nowMs) { return panicUntilMs != 0 && nowMs < panicUntilMs; }

void loadSeq() {
  EEPROM.begin(Config::EEPROM_SIZE_BYTES);
  SeqStorage data;
  EEPROM.get(Config::EEPROM_SEQ_ADDR, data);
  if (data.magic != Config::EEPROM_MAGIC || data.seq == 0) {
    nextSeq = 1;
    SeqStorage init{Config::EEPROM_MAGIC, nextSeq};
    EEPROM.put(Config::EEPROM_SEQ_ADDR, init);
    EEPROM.commit();
    Serial.println(F("[SEQ] initialized to 1"));
    return;
  }
  nextSeq = data.seq;
  Serial.print(F("[SEQ] loaded: "));
  Serial.println(nextSeq);
}

uint16_t consumeSeq() {
  const uint16_t seq = nextSeq;
  nextSeq = static_cast<uint16_t>(nextSeq + 1);
  if (nextSeq == 0) {
    nextSeq = 1;
  }

  SeqStorage data{Config::EEPROM_MAGIC, nextSeq};
  EEPROM.put(Config::EEPROM_SEQ_ADDR, data);
  EEPROM.commit();

  return seq;
}

TelemetryData makeTelemetry(bool panicActive) {
  const GpsSnapshot gps = gpsGetSnapshot();
  TelemetryData t{};
  t.gpsFix = gps.hasFix;
  t.panicActive = panicActive;
  t.lowBattery = false;
  t.latE7 = gps.latE7;
  t.lonE7 = gps.lonE7;
  t.speedCmps = gps.speedCmps;
  t.hdopX10 = gps.hdopX10;
  t.batteryMv = 0;
  return t;
}

void sendMessage(MsgType type, bool panicActive) {
  const uint16_t seq = consumeSeq();
  const TelemetryData telemetry = makeTelemetry(panicActive);

  const size_t len = Protocol::buildPacket(packet, sizeof(packet), type, Config::DEVICE_ID, seq, telemetry);
  if (len == 0) {
    Serial.println(F("[TX] packet build failed"));
    return;
  }

  const bool ok = loraSend(packet, len);
  Serial.print(F("[TX] type="));
  Serial.print(Protocol::msgTypeToString(type));
  Serial.print(F(" seq="));
  Serial.print(seq);
  Serial.print(F(" fix="));
  Serial.print(telemetry.gpsFix ? 1 : 0);
  Serial.print(F(" lat="));
  Serial.print(telemetry.latE7 / 1e7, 7);
  Serial.print(F(" lon="));
  Serial.print(telemetry.lonE7 / 1e7, 7);
  Serial.print(F(" status="));
  Serial.println(ok ? F("OK") : F("FAIL"));
}
}  // namespace

void setup() {
  Serial.begin(115200);
  while (!Serial) {
  }
  Serial.println();
  Serial.println(F("Wild Card ID Tx booting..."));

  loadSeq();
  gpsInit();
  loraInit();

  fsr.begin({.analogPin = Pins::FSR_ANALOG,
             .triggerThreshold = Config::FSR_TRIGGER_THRESHOLD,
             .releaseThreshold = Config::FSR_RELEASE_THRESHOLD,
             .holdMs = Config::FSR_HOLD_MS,
             .doubleSqueezeEnabled = Config::ENABLE_DOUBLE_SQUEEZE,
             .doubleSqueezeWindowMs = Config::DOUBLE_SQUEEZE_WINDOW_MS});

  const uint32_t now = millis();
  lastNormalSendMs = now;
  lastPanicSendMs = now;
  lastHeartbeatMs = now;
}

void loop() {
  const uint32_t now = millis();

  gpsPoll();
  gpsPrintDiagnostics(now);

  fsr.poll(now);

  if (fsr.consumePanicEvent()) {
    panicUntilMs = now + Config::PANIC_BURST_MS;
    lastPanicSendMs = now;
    sendMessage(MsgType::PANIC_ALERT, true);
    Serial.println(F("[PANIC] panic window started"));
  }

  if (panicModeActive(now)) {
    if (now - lastPanicSendMs >= Config::PANIC_SEND_INTERVAL_MS) {
      lastPanicSendMs = now;
      sendMessage(MsgType::LOCATION_PING, true);
    }
  } else if (panicUntilMs != 0) {
    panicUntilMs = 0;
    Serial.println(F("[PANIC] panic window ended"));
  }

  if (now - lastNormalSendMs >= Config::SEND_INTERVAL_MS) {
    lastNormalSendMs = now;
    sendMessage(MsgType::LOCATION_PING, false);
  }

  if (now - lastHeartbeatMs >= Config::HEARTBEAT_INTERVAL_MS) {
    lastHeartbeatMs = now;
    sendMessage(MsgType::HEARTBEAT, panicModeActive(now));
  }
}
