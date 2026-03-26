#pragma once

#include <Keypad.h>

class KeypadInput {
 public:
  KeypadInput();
  void begin();
  bool pollCode(char* outCode, size_t outLen);

 private:
  Keypad keypad_;
  char entered_[5];
  uint8_t len_;
};
