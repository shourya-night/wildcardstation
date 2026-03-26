#include "lora_tx.h"

#include <RadioLib.h>

#include "config.h"
#include "pins.h"

namespace {
SX1278 radio = new Module(Pins::LORA_NSS, Pins::LORA_DIO0, Pins::LORA_RST, RADIOLIB_NC);
bool ready = false;
}

bool loraInit() {
  SPI.begin(Pins::LORA_SCK, Pins::LORA_MISO, Pins::LORA_MOSI, Pins::LORA_NSS);

  const int16_t state = radio.begin(Config::LORA_FREQ_MHZ, Config::LORA_BW_KHZ, Config::LORA_SF,
                                    Config::LORA_CR, Config::LORA_SYNC_WORD, Config::LORA_TX_POWER_DBM);
  if (state != RADIOLIB_ERR_NONE) {
    Serial.print(F("[LoRa] begin failed: "));
    Serial.println(state);
    ready = false;
    return false;
  }

  ready = true;
  Serial.println(F("[LoRa] initialized"));
  return true;
}

bool loraSend(const uint8_t* data, size_t len) {
  if (!ready || data == nullptr || len == 0) {
    return false;
  }
  const int16_t state = radio.transmit(data, len);
  if (state != RADIOLIB_ERR_NONE) {
    Serial.print(F("[LoRa] tx failed: "));
    Serial.println(state);
    return false;
  }
  return true;
}
