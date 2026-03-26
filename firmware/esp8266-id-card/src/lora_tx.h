#pragma once

#include <Arduino.h>

bool loraInit();
bool loraSend(const uint8_t* data, size_t len);
