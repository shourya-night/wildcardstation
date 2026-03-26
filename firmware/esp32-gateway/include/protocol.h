#pragma once

#include <Arduino.h>
#include "types.h"

struct ParseResult {
  bool ok;
  const char* error;
  ParsedPacket packet;
};

void protocolInit();
ParseResult parseAndValidatePacket(const uint8_t* raw, size_t len, uint32_t receivedAtMs, int rssi, float snr);

// For simulation/testing without LoRa binary framing.
ParsedPacket makeSimulatedPacket(uint32_t nowMs);
