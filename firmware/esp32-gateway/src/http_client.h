#pragma once

#include <Arduino.h>
#include "config.h"
#include "types.h"

struct HttpWorkerState {
  uint32_t nextAttemptAtMs = 0;
  uint32_t backoffMs = HTTP_INITIAL_BACKOFF_MS;
};

void httpInit();
bool postEvent(const QueueItem& item, int& outHttpCode);
void httpOnPostSuccess(HttpWorkerState& state, uint32_t nowMs);
void httpOnPostFailure(HttpWorkerState& state, uint32_t nowMs);
