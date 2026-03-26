#pragma once

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

class LcdUi {
 public:
  LcdUi(uint8_t addr, uint8_t cols, uint8_t rows);
  void begin();
  void showIdle(bool wifiConnected, uint16_t smokeRaw);
  void showGranted(const char* method);
  void showDenied(const char* reason);
  void showTailgate();
  void showFire(uint16_t smokeRaw);

 private:
  void printLine(uint8_t row, const char* text);

  LiquidCrystal_I2C lcd_;
  uint32_t lastIdleRefreshMs_;
};
