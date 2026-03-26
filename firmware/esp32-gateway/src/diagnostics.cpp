#include "diagnostics.h"

#include <stdarg.h>

DiagnosticsCounters gDiag;

void diagLog(const char* fmt, ...) {
  char buf[256];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);
  Serial.println(buf);
}

void diagPrintCounters(uint32_t nowMs) {
  static uint32_t lastPrint = 0;
  if (nowMs - lastPrint < 10000) {
    return;
  }
  lastPrint = nowMs;
  diagLog("[diag] ok=%lu invalid=%lu replay=%lu qdrop=%lu post_ok=%lu post_fail=%lu",
          gDiag.rxOk, gDiag.rxInvalid, gDiag.replayDropped, gDiag.queueDropped, gDiag.postOk,
          gDiag.postFail);
}
