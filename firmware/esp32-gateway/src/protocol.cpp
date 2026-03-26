#include "protocol.h"

#include "config.h"
#include "crc16.h"

namespace {
constexpr uint8_t PREAMBLE_0 = 0x57;
constexpr uint8_t PREAMBLE_1 = 0x43;
constexpr size_t PACKET_LEN = 27;

struct ReplayEntry {
  bool used = false;
  uint32_t deviceId = 0;
  uint16_t lastSeq = 0;
};

ReplayEntry replay[REPLAY_CACHE_SIZE];
size_t replayCursor = 0;

uint16_t rdU16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }
uint32_t rdU32(const uint8_t* p) {
  return static_cast<uint32_t>(p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24));
}
int32_t rdI32(const uint8_t* p) { return static_cast<int32_t>(rdU32(p)); }

EventType toType(uint8_t raw) {
  switch (raw) {
    case 1:
      return EventType::LOCATION_PING;
    case 2:
      return EventType::PANIC_ALERT;
    case 3:
      return EventType::DISTANCE_ALERT;
    case 4:
      return EventType::LOW_BATTERY;
    case 5:
      return EventType::HEARTBEAT;
    default:
      return EventType::UNKNOWN;
  }
}

bool isLocationRelevant(EventType t) {
  return t == EventType::LOCATION_PING || t == EventType::DISTANCE_ALERT || t == EventType::PANIC_ALERT;
}

bool seqIsNewer(uint16_t lastSeq, uint16_t incoming) {
  return static_cast<int16_t>(incoming - lastSeq) > 0;
}

bool replayAccept(uint32_t deviceId, uint16_t seq) {
  for (size_t i = 0; i < REPLAY_CACHE_SIZE; ++i) {
    if (!replay[i].used || replay[i].deviceId != deviceId) {
      continue;
    }
    if (!seqIsNewer(replay[i].lastSeq, seq)) {
      return false;
    }
    replay[i].lastSeq = seq;
    return true;
  }

  replay[replayCursor] = {.used = true, .deviceId = deviceId, .lastSeq = seq};
  replayCursor = (replayCursor + 1) % REPLAY_CACHE_SIZE;
  return true;
}
}  // namespace

void protocolInit() {
  for (auto& e : replay) {
    e.used = false;
    e.deviceId = 0;
    e.lastSeq = 0;
  }
}

ParseResult parseAndValidatePacket(const uint8_t* raw, size_t len, uint32_t receivedAtMs, int rssi, float snr) {
  ParseResult res = {.ok = false, .error = "unknown", .packet = {}};

  // Compact binary format is used to minimize airtime and maximize LoRa throughput.
  if (len != PACKET_LEN) {
    res.error = "length";
    return res;
  }
  if (raw[0] != PREAMBLE_0 || raw[1] != PREAMBLE_1) {
    res.error = "preamble";
    return res;
  }
  if (raw[2] != PROTOCOL_VERSION) {
    res.error = "version";
    return res;
  }

  const uint16_t expectedCrc = rdU16(raw + PACKET_LEN - 2);
  const uint16_t calcCrc = crc16CcittFalse(raw, PACKET_LEN - 2);
  if (expectedCrc != calcCrc) {
    res.error = "crc";
    return res;
  }

  ParsedPacket p;
  p.type = toType(raw[3]);
  if (p.type == EventType::UNKNOWN) {
    res.error = "msgType";
    return res;
  }
  p.deviceId = rdU32(raw + 4);
  p.seq = rdU16(raw + 8);
  p.flags = raw[10];
  p.latE7 = rdI32(raw + 11);
  p.lonE7 = rdI32(raw + 15);
  p.speedCmps = rdU16(raw + 19);
  p.hdopX10 = rdU16(raw + 21);
  p.batteryMv = rdU16(raw + 23);
  p.occurredAtMs = receivedAtMs;
  p.rssi = rssi;
  p.snr = snr;

  if (isLocationRelevant(p.type) && (p.latE7 != 0 || p.lonE7 != 0)) {
    const double lat = p.latE7 / 1e7;
    const double lon = p.lonE7 / 1e7;
    if (lat < -90.0 || lat > 90.0 || lon < -180.0 || lon > 180.0) {
      res.error = "latlon";
      return res;
    }
  }

  if (!replayAccept(p.deviceId, p.seq)) {
    res.error = "replay";
    return res;
  }

  res.ok = true;
  res.error = nullptr;
  res.packet = p;
  return res;
}

ParsedPacket makeSimulatedPacket(uint32_t nowMs) {
  static uint16_t seq = 1;
  ParsedPacket p;
  p.type = (seq % 10 == 0) ? EventType::PANIC_ALERT : EventType::LOCATION_PING;
  p.deviceId = 1001;
  p.seq = seq++;
  p.flags = (p.type == EventType::PANIC_ALERT) ? 0x01 : 0x00;
  p.latE7 = 374219999;
  p.lonE7 = -1220840570;
  p.speedCmps = 140;
  p.hdopX10 = 11;
  p.batteryMv = 3920;
  p.occurredAtMs = nowMs;
  p.rssi = -72;
  p.snr = 7.5;
  return p;
}
