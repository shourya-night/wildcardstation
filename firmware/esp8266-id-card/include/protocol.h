#pragma once

#include <Arduino.h>

#include "types.h"

namespace Protocol {
constexpr uint8_t PREAMBLE_0 = 0x57;
constexpr uint8_t PREAMBLE_1 = 0x43;
constexpr size_t PACKET_LEN = 27;

size_t buildPacket(uint8_t* out, size_t outLen, MsgType msgType, uint32_t deviceId, uint16_t seq,
                   const TelemetryData& telemetry);
const char* msgTypeToString(MsgType msgType);
}  // namespace Protocol
