#pragma once

#include <Arduino.h>

struct DiagnosticsCounters {
  uint32_t rxOk = 0;
  uint32_t rxInvalid = 0;
  uint32_t replayDropped = 0;
  uint32_t queueDropped = 0;
  uint32_t postOk = 0;
  uint32_t postFail = 0;
};

extern DiagnosticsCounters gDiag;

void diagLog(const char* fmt, ...);
void diagPrintCounters(uint32_t nowMs);
