#pragma once

#include <Arduino.h>

void wifiInit();
void wifiEnsureConnected(uint32_t nowMs);
bool wifiIsReady();
