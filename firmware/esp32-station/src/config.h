#pragma once

#include <Arduino.h>

namespace Config {
constexpr char WIFI_SSID[] = "YOUR_WIFI_SSID";
constexpr char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

constexpr char STATION_CODE[] = "GATE_A";
constexpr char STATION_KEY[] = "REPLACE_WITH_STATION_KEY";
constexpr char INGEST_URL[] = "https://wildcardsystem.vercel.app/api/ingest/station";

constexpr bool DEV_INSECURE_TLS = true;

constexpr uint16_t LCD_I2C_ADDR = 0x27;
constexpr uint16_t SMOKE_THRESHOLD = 1800;  // Tune this per deployment.
constexpr uint8_t IR_BLOCKED_LEVEL = HIGH;

constexpr uint32_t UNLOCK_MS = 5000;
constexpr uint32_t TAILGATE_WINDOW_MS = 3000;
constexpr uint32_t FIRE_ALERT_INTERVAL_MS = 10000;

constexpr uint32_t WIFI_RETRY_MS = 5000;
constexpr uint32_t QUEUE_FLUSH_INTERVAL_MS = 250;
constexpr uint32_t NET_BACKOFF_BASE_MS = 1000;
constexpr uint32_t NET_BACKOFF_MAX_MS = 30000;

constexpr char AUTHORIZED_UIDS[][16] = {
    "DEADBEEF",
    "A1B2C3D4",
};
constexpr size_t AUTHORIZED_UID_COUNT = sizeof(AUTHORIZED_UIDS) / sizeof(AUTHORIZED_UIDS[0]);

constexpr char BACKUP_PIN[] = "1234";
}  // namespace Config
