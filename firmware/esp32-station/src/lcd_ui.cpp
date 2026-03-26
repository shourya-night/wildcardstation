#include "lcd_ui.h"

LcdUi::LcdUi(uint8_t addr, uint8_t cols, uint8_t rows) : lcd_(addr, cols, rows), lastIdleRefreshMs_(0) {}

void LcdUi::begin() {
  lcd_.init();
  lcd_.backlight();
  lcd_.clear();
  printLine(0, "Wild Card Station");
  printLine(1, "Booting...");
}

void LcdUi::showIdle(bool wifiConnected, uint16_t smokeRaw) {
  const uint32_t now = millis();
  if (now - lastIdleRefreshMs_ < 500) {
    return;
  }
  lastIdleRefreshMs_ = now;

  char line0[17];
  char line1[17];
  snprintf(line0, sizeof(line0), "Ready %s", wifiConnected ? "WiFi" : "Offline");
  snprintf(line1, sizeof(line1), "Smoke:%4u", smokeRaw);
  printLine(0, line0);
  printLine(1, line1);
}

void LcdUi::showGranted(const char* method) {
  char line0[17];
  snprintf(line0, sizeof(line0), "%s access", method);
  printLine(0, line0);
  printLine(1, "Door unlocked");
}

void LcdUi::showDenied(const char* reason) {
  printLine(0, "Access denied");
  printLine(1, reason);
}

void LcdUi::showTailgate() {
  printLine(0, "WARNING");
  printLine(1, "Tailgating!");
}

void LcdUi::showFire(uint16_t smokeRaw) {
  char line1[17];
  printLine(0, "*** FIRE ***");
  snprintf(line1, sizeof(line1), "Smoke:%4u OPEN", smokeRaw);
  printLine(1, line1);
}

void LcdUi::printLine(uint8_t row, const char* text) {
  lcd_.setCursor(0, row);
  lcd_.print("                ");
  lcd_.setCursor(0, row);
  lcd_.print(text);
}
