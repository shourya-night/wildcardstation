#pragma once

#include <Arduino.h>

namespace Pins {
constexpr uint8_t LORA_SCK = D5;
constexpr uint8_t LORA_MISO = D6;
constexpr uint8_t LORA_MOSI = D7;
constexpr uint8_t LORA_NSS = D8;
constexpr uint8_t LORA_RST = D0;
constexpr uint8_t LORA_DIO0 = D2;

constexpr uint8_t GPS_RX = D1;  // ESP8266 RX pin, connect GPS TX here.
constexpr uint8_t GPS_TX = D4;  // Optional TX to GPS RX.

// WARNING: NodeMCU A0 is typically 0-1.0V max at the ESP8266 ADC input.
// Ensure any external divider/scaling for the FSR keeps voltage in the safe range.
constexpr uint8_t FSR_ANALOG = A0;
}  // namespace Pins
