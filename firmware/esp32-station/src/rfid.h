#pragma once

#include <MFRC522.h>

class RfidReader {
 public:
  RfidReader(uint8_t ssPin, uint8_t rstPin);
  void begin();
  bool pollUid(char* outUid, size_t outLen);

 private:
  MFRC522 mfrc522_;
  bool readUidHex(char* outUid, size_t outLen);
};
