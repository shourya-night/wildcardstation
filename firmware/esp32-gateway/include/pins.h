#pragma once

// ESP32 DevKit V1 + SX1278 pin mapping (VSPI)
static constexpr int LORA_SCK = 18;
static constexpr int LORA_MISO = 19;
static constexpr int LORA_MOSI = 23;
static constexpr int LORA_SS = 5;
static constexpr int LORA_RST = 27;
// Keep configurable in case wiring changes.
static constexpr int LORA_DIO0 = 26;
