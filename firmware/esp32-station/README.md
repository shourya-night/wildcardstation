# Wild Card Station Firmware (ESP32 DevKit V1)

Production-oriented ESP32 firmware for Wild Card Station access control.

## Folder tree

```text
firmware/esp32-station/
  platformio.ini
  README.md
  src/
    main.cpp
    pins.h
    config.h
    rfid.h
    rfid.cpp
    keypad_input.h
    keypad_input.cpp
    sensors.h
    sensors.cpp
    door.h
    door.cpp
    buzzer.h
    buzzer.cpp
    lcd_ui.h
    lcd_ui.cpp
    net_queue.h
    net_queue.cpp
```

## Configure station + WiFi

Edit `src/config.h`:

- `WIFI_SSID`
- `WIFI_PASSWORD`
- `STATION_KEY`
- `STATION_CODE` (default `GATE_A`)
- `DEV_INSECURE_TLS` (`true` for early test, `false` for production cert validation)
- `AUTHORIZED_UIDS` and `BACKUP_PIN`

## Hardware pin map

- RC522 VSPI: SCK=18, MISO=19, MOSI=23, SS=5, RST=27
- LCD I2C: SDA=21, SCL=22, address `0x27`
- Relay: GPIO26 (active HIGH)
- Buzzer: GPIO25 (LEDC PWM)
- IR sensor: GPIO34
- Smoke ADC: GPIO35
- Keypad rows: 13,14,16,17
- Keypad cols: 32,33,4,2

## How to run + test

1. Open this folder in PlatformIO.
2. Build/flash: `pio run -t upload`
3. Monitor logs: `pio device monitor -b 115200`

Serial output will show:
- RFID UID scans
- FIRE state transitions
- queue warnings and WiFi reconnect attempts

Use this quick test sequence:
1. Scan known UID -> relay unlocks for 5s and ATTENDANCE_SCAN AUTHORIZED is queued.
2. Scan unknown UID -> denied beep and ATTENDANCE_SCAN UNAUTHORIZED queued.
3. Enter correct 4-digit PIN -> relay unlocks and PIN_UNLOCK AUTHORIZED queued.
4. During unlock window, trigger IR once -> TAILGATING_ALERT queued + warning tone.
5. Force smoke above threshold -> FIRE state latches, relay stays unlocked, FIRE_ALERT posted every 10s.

## Expected POST payload

Endpoint:

`https://wildcardsystem.vercel.app/api/ingest/station`

Headers:

- `Content-Type: application/json`
- `x-station-key: <STATION_KEY>`

Body example:

```json
{
  "stationCode": "GATE_A",
  "idempotencyKey": "GATE_A-1A2B3C4D-00000015",
  "occurredAt": 1737777012345,
  "event": {
    "type": "ATTENDANCE_SCAN",
    "rfidUid": "A1B2C3D4",
    "result": "AUTHORIZED",
    "smoke": 932,
    "extra": {
      "message": "rfid granted"
    }
  }
}
```

## Smoke threshold calibration note (ESP32 ADC)

ESP32 ADC readings vary by board, sensor module, attenuation, and supply noise. Keep Serial Monitor open, observe normal baseline, then introduce controlled smoke and adjust `SMOKE_THRESHOLD` in `config.h` with margin above baseline but below dangerous concentration values.
