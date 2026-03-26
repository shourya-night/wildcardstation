#include "wifi_net.h"

#include <WiFi.h>

#include "config.h"
#include "diagnostics.h"

static uint32_t sLastAttempt = 0;

void wifiInit() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false);
}

void wifiEnsureConnected(uint32_t nowMs) {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }
  if (nowMs - sLastAttempt < WIFI_RECONNECT_INTERVAL_MS) {
    return;
  }
  sLastAttempt = nowMs;
  diagLog("[wifi] connecting to %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
}

bool wifiIsReady() { return WiFi.status() == WL_CONNECTED; }
