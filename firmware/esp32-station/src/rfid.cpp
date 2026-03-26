#include "rfid.h"

#include <Arduino.h>
#include <SPI.h>

RfidReader::RfidReader(uint8_t ssPin, uint8_t rstPin) : mfrc522_(ssPin, rstPin) {}

void RfidReader::begin() {
  SPI.begin();
  mfrc522_.PCD_Init();
}

bool RfidReader::pollUid(char* outUid, size_t outLen) {
  if (!mfrc522_.PICC_IsNewCardPresent() || !mfrc522_.PICC_ReadCardSerial()) {
    return false;
  }

  const bool ok = readUidHex(outUid, outLen);
  mfrc522_.PICC_HaltA();
  mfrc522_.PCD_StopCrypto1();
  return ok;
}

bool RfidReader::readUidHex(char* outUid, size_t outLen) {
  const size_t needed = (mfrc522_.uid.size * 2) + 1;
  if (outLen < needed) {
    return false;
  }

  size_t idx = 0;
  for (byte i = 0; i < mfrc522_.uid.size; i++) {
    snprintf(&outUid[idx], outLen - idx, "%02X", mfrc522_.uid.uidByte[i]);
    idx += 2;
  }
  outUid[idx] = '\0';
  return true;
}
