#include "lora_radio.h"

#include <LoRa.h>
#include <SPI.h>

#include "config.h"
#include "diagnostics.h"
#include "pins.h"

bool loraInit() {
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_SS);
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(LORA_FREQ)) {
    diagLog("[lora] init failed");
    return false;
  }

  LoRa.setSpreadingFactor(LORA_SF);
  LoRa.setSignalBandwidth(LORA_BW);
  LoRa.setCodingRate4(LORA_CR);
  LoRa.setSyncWord(LORA_SYNC_WORD);
  LoRa.enableCrc();

  diagLog("[lora] ready freq=%.0f sf=%d bw=%.0f", LORA_FREQ, LORA_SF, LORA_BW);
  return true;
}

bool loraPoll(uint8_t* outBuf, size_t maxLen, size_t& outLen, int& outRssi, float& outSnr) {
  int packetSize = LoRa.parsePacket();
  if (packetSize <= 0) {
    return false;
  }

  outLen = 0;
  while (LoRa.available() && outLen < maxLen) {
    outBuf[outLen++] = static_cast<uint8_t>(LoRa.read());
  }
  while (LoRa.available()) {
    (void)LoRa.read();
  }

  outRssi = LoRa.packetRssi();
  outSnr = LoRa.packetSnr();
  return true;
}
