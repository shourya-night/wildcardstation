#pragma once

#include <Arduino.h>

namespace Config {
constexpr uint32_t DEVICE_ID = 0x00001001;

constexpr uint32_t SEND_INTERVAL_MS = 20000;
constexpr uint32_t HEARTBEAT_INTERVAL_MS = 120000;
constexpr uint32_t PANIC_BURST_MS = 60000;
constexpr uint32_t PANIC_SEND_INTERVAL_MS = 2000;

constexpr uint32_t FSR_HOLD_MS = 2000;
constexpr uint16_t FSR_TRIGGER_THRESHOLD = 760;
constexpr uint16_t FSR_RELEASE_THRESHOLD = 520;

constexpr bool ENABLE_DOUBLE_SQUEEZE = false;
constexpr uint32_t DOUBLE_SQUEEZE_WINDOW_MS = 3000;

constexpr float LORA_FREQ_MHZ = 433.0f;
constexpr float LORA_BW_KHZ = 125.0f;
constexpr uint8_t LORA_SF = 9;
constexpr uint8_t LORA_CR = 5;  // 4/5
constexpr uint8_t LORA_SYNC_WORD = 0x12;
constexpr int8_t LORA_TX_POWER_DBM = 14;

constexpr uint8_t PROTOCOL_VERSION = 1;

constexpr uint16_t EEPROM_MAGIC = 0x5743;
constexpr size_t EEPROM_SIZE_BYTES = 16;
constexpr uint16_t EEPROM_SEQ_ADDR = 0;
}  // namespace Config
