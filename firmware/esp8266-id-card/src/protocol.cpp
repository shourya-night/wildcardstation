#include "protocol.h"

#include "config.h"
#include "crc16.h"

namespace {
void wrU16LE(uint8_t* p, uint16_t v) {
  p[0] = static_cast<uint8_t>(v & 0xFF);
  p[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
}

void wrU32LE(uint8_t* p, uint32_t v) {
  p[0] = static_cast<uint8_t>(v & 0xFF);
  p[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
  p[2] = static_cast<uint8_t>((v >> 16) & 0xFF);
  p[3] = static_cast<uint8_t>((v >> 24) & 0xFF);
}

void wrI32LE(uint8_t* p, int32_t v) { wrU32LE(p, static_cast<uint32_t>(v)); }
}  // namespace

size_t Protocol::buildPacket(uint8_t* out, size_t outLen, MsgType msgType, uint32_t deviceId, uint16_t seq,
                             const TelemetryData& telemetry) {
  if (out == nullptr || outLen < PACKET_LEN) {
    return 0;
  }

  out[0] = PREAMBLE_0;
  out[1] = PREAMBLE_1;
  out[2] = Config::PROTOCOL_VERSION;
  out[3] = static_cast<uint8_t>(msgType);

  wrU32LE(out + 4, deviceId);
  wrU16LE(out + 8, seq);

  uint8_t flags = 0;
  if (telemetry.panicActive) flags |= 0x01;
  if (telemetry.gpsFix) flags |= 0x02;
  if (telemetry.lowBattery) flags |= 0x04;
  out[10] = flags;

  wrI32LE(out + 11, telemetry.gpsFix ? telemetry.latE7 : 0);
  wrI32LE(out + 15, telemetry.gpsFix ? telemetry.lonE7 : 0);
  wrU16LE(out + 19, telemetry.gpsFix ? telemetry.speedCmps : 0);
  wrU16LE(out + 21, telemetry.gpsFix ? telemetry.hdopX10 : 0);
  wrU16LE(out + 23, telemetry.batteryMv);

  const uint16_t crc = crc16CcittFalse(out, PACKET_LEN - 2);
  wrU16LE(out + 25, crc);

  return PACKET_LEN;
}

const char* Protocol::msgTypeToString(MsgType msgType) {
  switch (msgType) {
    case MsgType::LOCATION_PING:
      return "LOCATION_PING";
    case MsgType::PANIC_ALERT:
      return "PANIC_ALERT";
    case MsgType::DISTANCE_ALERT:
      return "DISTANCE_ALERT";
    case MsgType::LOW_BATTERY:
      return "LOW_BATTERY";
    case MsgType::HEARTBEAT:
      return "HEARTBEAT";
    default:
      return "UNKNOWN";
  }
}
