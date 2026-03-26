#pragma once

#include <Arduino.h>

namespace Pins {
constexpr uint8_t RC522_SCK = 18;
constexpr uint8_t RC522_MISO = 19;
constexpr uint8_t RC522_MOSI = 23;
constexpr uint8_t RC522_SS = 5;
constexpr uint8_t RC522_RST = 27;

constexpr uint8_t I2C_SDA = 21;
constexpr uint8_t I2C_SCL = 22;

constexpr uint8_t RELAY = 26;
constexpr uint8_t BUZZER = 25;
constexpr uint8_t IR_SENSOR = 34;
constexpr uint8_t SMOKE_ADC = 35;

constexpr uint8_t KEYPAD_ROWS[4] = {13, 14, 16, 17};
constexpr uint8_t KEYPAD_COLS[4] = {32, 33, 4, 2};
}  // namespace Pins
