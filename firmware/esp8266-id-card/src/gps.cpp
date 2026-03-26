#include "gps.h"

#include <SoftwareSerial.h>

#include "pins.h"

namespace {
SoftwareSerial gpsSerial(Pins::GPS_RX, Pins::GPS_TX);
TinyGPSPlus gps;
GpsSnapshot latest = {};
uint32_t lastDiagMs = 0;
}  // namespace

void gpsInit() {
  gpsSerial.begin(9600);
}

void gpsPoll() {
  while (gpsSerial.available() > 0) {
    const char c = static_cast<char>(gpsSerial.read());
    gps.encode(c);
  }

  latest.hasFix = gps.location.isValid() && gps.location.age() < 5000;
  if (latest.hasFix) {
    latest.latE7 = static_cast<int32_t>(gps.location.lat() * 1e7);
    latest.lonE7 = static_cast<int32_t>(gps.location.lng() * 1e7);
    latest.speedCmps = gps.speed.isValid() ? static_cast<uint16_t>(gps.speed.mps() * 100.0f) : 0;
    latest.hdopX10 = gps.hdop.isValid() ? static_cast<uint16_t>(gps.hdop.hdop() * 10.0f) : 0;
  } else {
    latest.latE7 = 0;
    latest.lonE7 = 0;
    latest.speedCmps = 0;
    latest.hdopX10 = 0;
  }
}

GpsSnapshot gpsGetSnapshot() { return latest; }

void gpsPrintDiagnostics(uint32_t nowMs, uint32_t intervalMs) {
  if (nowMs - lastDiagMs < intervalMs) {
    return;
  }
  lastDiagMs = nowMs;

  Serial.print(F("[GPS] fix="));
  Serial.print(latest.hasFix ? F("1") : F("0"));
  Serial.print(F(" lat="));
  Serial.print(latest.latE7 / 1e7, 7);
  Serial.print(F(" lon="));
  Serial.print(latest.lonE7 / 1e7, 7);
  Serial.print(F(" speedCmps="));
  Serial.print(latest.speedCmps);
  Serial.print(F(" hdopX10="));
  Serial.println(latest.hdopX10);
}
