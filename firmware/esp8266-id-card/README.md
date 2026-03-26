# Wild Card ID Card Transmitter (ESP8266 NodeMCU)

Production-oriented LoRa transmitter firmware for the ID card device:
- NodeMCU ESP8266
- SX1278 LoRa 433 MHz
- NEO-6M GPS (9600 UART)
- FSR squeeze panic trigger

## Wiring (default pin map)

All pin assignments are centralized in `include/pins.h`.

### LoRa SX1278 (SPI)
- `SCK`  -> D5 (GPIO14)
- `MISO` -> D6 (GPIO12)
- `MOSI` -> D7 (GPIO13)
- `NSS`  -> D8 (GPIO15)
- `RST`  -> D0 (GPIO16)
- `DIO0` -> D2 (GPIO4)

### GPS NEO-6M
- GPS TX -> D1 (`GPS_RX`, GPIO5)
- D4 (`GPS_TX`, GPIO2) -> GPS RX (optional)
- Baud: 9600

### FSR
- FSR analog signal -> A0

> ⚠️ **A0 Voltage Caution:** Many NodeMCU boards expose A0 with an effective **0–1.0V** ESP8266 ADC range. Ensure your FSR divider/scaling keeps A0 within safe voltage.

## Protocol
Fixed 27-byte binary packet, little-endian, CRC16/CCITT-FALSE:
- preamble `0x57 0x43`
- version
- msgType
- deviceId
- seq
- flags
- latE7
- lonE7
- speedCmps
- hdopX10
- batteryMv
- crc16

Matches the gateway framing and CRC expectations.

## Runtime behavior
- Non-blocking main loop (`millis()` scheduling only; no `delay()`).
- Continuous TinyGPSPlus parsing from SoftwareSerial.
- Normal periodic `LOCATION_PING` every `SEND_INTERVAL_MS`.
- `PANIC_ALERT` on validated FSR squeeze trigger.
- Panic burst mode sends fast location updates during panic window.
- Sequence counter persisted in EEPROM.

## FSR calibration guide
Tune in `include/config.h`:
- `FSR_TRIGGER_THRESHOLD`: value considered a strong squeeze.
- `FSR_RELEASE_THRESHOLD`: must be lower than trigger threshold to provide hysteresis.
- `FSR_HOLD_MS`: squeeze duration required to trigger panic.

Suggested process:
1. Open serial monitor at 115200.
2. Observe idle and firm-squeeze ADC values.
3. Set trigger above normal handling noise and below intentional squeeze.
4. Set release threshold significantly lower than trigger (hysteresis).
5. Verify re-arm behavior requires release before another panic.

Optional:
- Enable `ENABLE_DOUBLE_SQUEEZE` for squeeze-release-squeeze confirmation within `DOUBLE_SQUEEZE_WINDOW_MS`.

## Build
```bash
cd firmware/esp8266-id-card
pio run
```

## Flash + monitor
```bash
pio run -t upload
pio device monitor -b 115200
```
