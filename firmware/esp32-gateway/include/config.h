#pragma once

// =========================
// User configuration
// =========================
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"

#define API_URL "https://wildcardsystem.vercel.app/api/ingest/gateway"
#define GATEWAY_CODE "GW_A"
#define GATEWAY_KEY "REPLACE_WITH_GATEWAY_KEY"

// Development only: skip certificate validation.
#define DEV_INSECURE_TLS true

// Radio defaults (SX1278 typically 433MHz)
#define LORA_FREQ 433E6
#define LORA_SF 7
#define LORA_BW 125E3
#define LORA_CR 5
#define LORA_SYNC_WORD 0x34

// Parser expectations
#define PROTOCOL_VERSION 1

// Queue + replay settings
#define EVENT_QUEUE_SIZE 50
#define REPLAY_CACHE_SIZE 32

// Test mode: bypass LoRa and synthesize events every 2-5 seconds.
#define SIMULATE_INPUT false

// Network behavior
#define WIFI_RECONNECT_INTERVAL_MS 5000UL
#define HTTP_INITIAL_BACKOFF_MS 1000UL
#define HTTP_MAX_BACKOFF_MS 30000UL
