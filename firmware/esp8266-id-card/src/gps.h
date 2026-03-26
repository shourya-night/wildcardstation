#pragma once

#include <Arduino.h>
#include <TinyGPSPlus.h>

struct GpsSnapshot {
  bool hasFix;
  int32_t latE7;
  int32_t lonE7;
  uint16_t speedCmps;
  uint16_t hdopX10;
};

void gpsInit();
void gpsPoll();
GpsSnapshot gpsGetSnapshot();
void gpsPrintDiagnostics(uint32_t nowMs, uint32_t intervalMs = 5000);
