#pragma once

#include <Arduino.h>

bool loraInit();
// Non-blocking poll: returns true when a packet was read.
bool loraPoll(uint8_t* outBuf, size_t maxLen, size_t& outLen, int& outRssi, float& outSnr);
