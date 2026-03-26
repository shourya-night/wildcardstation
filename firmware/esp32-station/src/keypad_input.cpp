#include "keypad_input.h"

#include <Arduino.h>

#include "pins.h"

namespace {
constexpr char KEYMAP[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'},
};
}

KeypadInput::KeypadInput()
    : keypad_(makeKeymap((char*)KEYMAP), (byte*)Pins::KEYPAD_ROWS, (byte*)Pins::KEYPAD_COLS, 4, 4), len_(0) {
  entered_[0] = '\0';
}

void KeypadInput::begin() {
  len_ = 0;
  entered_[0] = '\0';
}

bool KeypadInput::pollCode(char* outCode, size_t outLen) {
  const char key = keypad_.getKey();
  if (!key) {
    return false;
  }

  if (key == '*') {
    len_ = 0;
    entered_[0] = '\0';
    return false;
  }

  if (key < '0' || key > '9') {
    return false;
  }

  if (len_ < 4) {
    entered_[len_++] = key;
    entered_[len_] = '\0';
  }

  if (len_ == 4) {
    if (outLen < 5) {
      len_ = 0;
      entered_[0] = '\0';
      return false;
    }
    strncpy(outCode, entered_, outLen - 1);
    outCode[outLen - 1] = '\0';
    len_ = 0;
    entered_[0] = '\0';
    return true;
  }

  return false;
}
