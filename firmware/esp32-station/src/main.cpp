#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <Wire.h>

#include "buzzer.h"
#include "config.h"
#include "door.h"
#include "keypad_input.h"
#include "lcd_ui.h"
#include "net_queue.h"
#include "pins.h"
#include "rfid.h"
#include "sensors.h"

namespace {
RfidReader g_rfid(Pins::RC522_SS, Pins::RC522_RST);
KeypadInput g_keypad;
Sensors g_sensors(Pins::IR_SENSOR, Pins::SMOKE_ADC);
DoorController g_door(Pins::RELAY);
BuzzerController g_buzzer(Pins::BUZZER);
LcdUi g_lcd(Config::LCD_I2C_ADDR, 16, 2);
NetQueue g_queue(32);

bool g_fireState = false;
bool g_tailgateActive = false;
uint32_t g_tailgateWindowUntilMs = 0;
uint32_t g_lastFireAlertMs = 0;
uint32_t g_lastSmokePollMs = 0;
uint32_t g_lastWifiAttemptMs = 0;
uint32_t g_lastQueueFlushMs = 0;
uint16_t g_lastSmoke = 0;
uint32_t g_eventCounter = 0;

uint64_t nowEpochMs() {
  const uint64_t sec = (uint64_t)time(nullptr);
  if (sec > 1700000000ULL) {
    return (sec * 1000ULL) + (millis() % 1000);
  }
  return millis();
}

void makeIdempotencyKey(char* out, size_t outLen) {
  const uint32_t rnd = esp_random();
  const uint32_t seq = g_eventCounter++;
  snprintf(out, outLen, "%s-%08lX-%08lX", Config::STATION_CODE, (unsigned long)rnd, (unsigned long)seq);
}

bool isAuthorizedUid(const char* uid) {
  for (size_t i = 0; i < Config::AUTHORIZED_UID_COUNT; i++) {
    if (strcmp(uid, Config::AUTHORIZED_UIDS[i]) == 0) {
      return true;
    }
  }
  return false;
}

void queueEvent(EventType type, EventResult result, const char* uid, uint16_t smoke, const char* extra) {
  StationEvent ev{};
  ev.type = type;
  ev.result = result;
  ev.occurredAtMs = nowEpochMs();
  ev.smoke = smoke;

  if (uid) {
    strncpy(ev.rfidUid, uid, sizeof(ev.rfidUid) - 1);
    ev.rfidUid[sizeof(ev.rfidUid) - 1] = '\0';
  }
  if (extra) {
    strncpy(ev.extra, extra, sizeof(ev.extra) - 1);
    ev.extra[sizeof(ev.extra) - 1] = '\0';
  }

  makeIdempotencyKey(ev.idempotencyKey, sizeof(ev.idempotencyKey));

  if (!g_queue.enqueue(ev)) {
    Serial.println("[WARN] Event queue full, dropping event");
  }
}

void connectWifiIfNeeded(uint32_t nowMs) {
  if (WiFi.status() == WL_CONNECTED || (nowMs - g_lastWifiAttemptMs) < Config::WIFI_RETRY_MS) {
    return;
  }
  g_lastWifiAttemptMs = nowMs;
  Serial.println("[NET] Connecting WiFi...");
  WiFi.begin(Config::WIFI_SSID, Config::WIFI_PASSWORD);
}

void enterFireState() {
  if (g_fireState) {
    return;
  }
  g_fireState = true;
  g_door.setFireMode(true);
  g_buzzer.setMode(BuzzerMode::FIRE_ALARM);
  g_lcd.showFire(g_lastSmoke);
  Serial.println("[FIRE] FIRE state entered");
}

void exitFireState() {
  if (!g_fireState) {
    return;
  }
  g_fireState = false;
  g_door.setFireMode(false);
  g_buzzer.setMode(BuzzerMode::SILENT);
  Serial.println("[FIRE] FIRE state cleared");
}

void handleRfid(uint32_t nowMs) {
  char uid[16];
  if (!g_rfid.pollUid(uid, sizeof(uid))) {
    return;
  }

  Serial.printf("[RFID] UID: %s\n", uid);
  const bool authorized = isAuthorizedUid(uid);
  const bool blocked = g_sensors.isDoorBlocked();

  if (authorized && !blocked) {
    g_door.unlockFor(Config::UNLOCK_MS, nowMs);
    g_tailgateActive = true;
    g_tailgateWindowUntilMs = nowMs + Config::TAILGATE_WINDOW_MS;
    g_lcd.showGranted("RFID");
    queueEvent(EventType::ATTENDANCE_SCAN, EventResult::AUTHORIZED, uid, g_lastSmoke, "rfid granted");
    return;
  }

  g_buzzer.triggerDeniedBeep(nowMs);
  if (blocked && authorized) {
    g_lcd.showDenied("Doorway blocked");
    queueEvent(EventType::ATTENDANCE_SCAN, EventResult::UNAUTHORIZED, uid, g_lastSmoke, "doorway blocked");
  } else {
    g_lcd.showDenied("Unknown card");
    queueEvent(EventType::ATTENDANCE_SCAN, EventResult::UNAUTHORIZED, uid, g_lastSmoke, "rfid unauthorized");
  }
}

void handlePin(uint32_t nowMs) {
  char code[5];
  if (!g_keypad.pollCode(code, sizeof(code))) {
    return;
  }

  const bool ok = strcmp(code, Config::BACKUP_PIN) == 0;
  if (ok) {
    g_door.unlockFor(Config::UNLOCK_MS, nowMs);
    g_tailgateActive = true;
    g_tailgateWindowUntilMs = nowMs + Config::TAILGATE_WINDOW_MS;
    g_lcd.showGranted("PIN");
    queueEvent(EventType::PIN_UNLOCK, EventResult::AUTHORIZED, nullptr, g_lastSmoke, "pin granted");
  } else {
    g_buzzer.triggerDeniedBeep(nowMs);
    g_lcd.showDenied("Wrong PIN");
    queueEvent(EventType::PIN_UNLOCK, EventResult::UNAUTHORIZED, nullptr, g_lastSmoke, "pin wrong");
  }
}

void handleTailgating(uint32_t nowMs) {
  if (!g_tailgateActive) {
    return;
  }
  if ((int32_t)(nowMs - g_tailgateWindowUntilMs) > 0) {
    g_tailgateActive = false;
    return;
  }

  if (g_sensors.isDoorBlocked()) {
    g_tailgateActive = false;
    g_buzzer.triggerTailgateAlert(nowMs);
    g_lcd.showTailgate();
    queueEvent(EventType::TAILGATING_ALERT, EventResult::NONE, nullptr, g_lastSmoke, "ir second entry attempt");
  }
}

void handleSmokeAndFire(uint32_t nowMs) {
  if ((nowMs - g_lastSmokePollMs) < 200) {
    return;
  }
  g_lastSmokePollMs = nowMs;

  g_lastSmoke = g_sensors.readSmokeRaw();
  if (g_lastSmoke >= Config::SMOKE_THRESHOLD) {
    enterFireState();
  } else {
    exitFireState();
  }

  if (!g_fireState) {
    return;
  }

  g_lcd.showFire(g_lastSmoke);
  if ((nowMs - g_lastFireAlertMs) >= Config::FIRE_ALERT_INTERVAL_MS) {
    g_lastFireAlertMs = nowMs;
    queueEvent(EventType::FIRE_ALERT, EventResult::NONE, nullptr, g_lastSmoke, "smoke above threshold");
  }
}
}  // namespace

void setup() {
  Serial.begin(115200);

  Wire.begin(Pins::I2C_SDA, Pins::I2C_SCL);
  SPI.begin(Pins::RC522_SCK, Pins::RC522_MISO, Pins::RC522_MOSI, Pins::RC522_SS);

  g_lcd.begin();
  g_buzzer.begin();
  g_door.begin();
  g_sensors.begin();
  g_rfid.begin();
  g_keypad.begin();
  g_queue.begin();

  WiFi.mode(WIFI_STA);
  connectWifiIfNeeded(millis());

  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  Serial.println("[BOOT] Station ready");
}

void loop() {
  const uint32_t nowMs = millis();

  connectWifiIfNeeded(nowMs);
  handleSmokeAndFire(nowMs);

  if (!g_fireState) {
    handleRfid(nowMs);
    handlePin(nowMs);
    handleTailgating(nowMs);
    g_lcd.showIdle(WiFi.status() == WL_CONNECTED, g_lastSmoke);
  }

  g_door.update(nowMs);
  g_buzzer.update(nowMs);

  if ((nowMs - g_lastQueueFlushMs) >= Config::QUEUE_FLUSH_INTERVAL_MS) {
    g_lastQueueFlushMs = nowMs;
    g_queue.process(nowMs, WiFi.status() == WL_CONNECTED);
  }
}
