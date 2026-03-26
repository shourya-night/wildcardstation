#pragma once

#include <Arduino.h>

// CRC-16/CCITT-FALSE: poly=0x1021, init=0xFFFF, refin=false, refout=false, xorout=0x0000
uint16_t crc16CcittFalse(const uint8_t* data, size_t len);
