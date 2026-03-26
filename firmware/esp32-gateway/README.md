# Wild Card ESP32 LoRa Gateway Firmware

Production-grade ESP32 gateway firmware for receiving binary LoRa packets from Wild Card ID cards (SX1278), validating/parsing them, and forwarding to the backend via HTTPS with queue+retry+idempotency.

## Folder tree

```text
firmware/esp32-gateway
├── include
│   ├── config.h
│   ├── crc16.h
│   ├── pins.h
│   ├── protocol.h
│   └── types.h
├── src
│   ├── crc16.cpp
│   ├── diagnostics.cpp
│   ├── diagnostics.h
│   ├── http_client.cpp
│   ├── http_client.h
│   ├── lora_radio.cpp
│   ├── lora_radio.h
│   ├── main.cpp
│   ├── protocol.cpp
│   ├── queue.cpp
│   ├── queue.h
│   ├── wifi_net.cpp
│   └── wifi_net.h
└── platformio.ini
```

## Wiring (ESP32 DevKit V1 + SX1278)

VSPI mapping in `include/pins.h`:

- SCK: GPIO 18
- MISO: GPIO 19
- MOSI: GPIO 23
- NSS/SS: GPIO 5
- RST: GPIO 27
- DIO0: GPIO 26 (change in `pins.h` if needed)

## Configure secrets and runtime values

Edit `include/config.h`:

- `WIFI_SSID`, `WIFI_PASS`
- `GATEWAY_KEY`
- Optional `GATEWAY_CODE`
- Optional `DEV_INSECURE_TLS` (set `false` for production cert validation)

Defaults:

- `API_URL = https://wildcardsystem.vercel.app/api/ingest/gateway`
- `LORA_FREQ = 433E6`
- `LORA_SF = 7`, `LORA_BW = 125E3`, `LORA_CR = 5`

## Packet format (binary over LoRa)

Binary packet (`27 bytes`, little-endian):

- preamble: `0x57 0x43`
- version: `uint8`
- msgType: `uint8`
- deviceId: `uint32`
- seq: `uint16`
- flags: `uint8`
- latE7: `int32`
- lonE7: `int32`
- speedCmps: `uint16`
- hdopX10: `uint16`
- batteryMv: `uint16`
- crc16: `uint16` (CRC-16/CCITT-FALSE over all previous bytes)

Why binary over LoRa: reduced airtime and packet size for better link budget, throughput, and lower collision probability.

## Reliability behavior

- Always polls LoRa in a non-blocking loop.
- Parsed events are stored in a ring queue of 50 items.
- Network worker posts oldest item first.
- On 2xx: pop queue item.
- On failure: exponential backoff (`1s -> 2s -> 4s ... up to 30s`).
- Replay protection: per-device last sequence tracked; drops duplicate/old sequence values.
- Queue full policy:
  - drop oldest `HEARTBEAT`
  - then oldest `LOCATION_PING`
  - never proactively drop `PANIC_ALERT`

## Build & flash

```bash
cd firmware/esp32-gateway
pio run
pio run -t upload
pio device monitor
```

## SIMULATE_INPUT mode

To test queue+HTTP without radio:

1. Set `#define SIMULATE_INPUT true` in `include/config.h`.
2. Flash firmware.
3. Gateway will generate fake events every 2-5 seconds and print HTTP status codes.

## Verify ingestion

- Monitor serial for lines like: `[http] code=2xx queue=...`
- Check backend logs for `POST /api/ingest/gateway`.
- Verify new rows in Postgres tables used by your Next.js ingestion pipeline.
