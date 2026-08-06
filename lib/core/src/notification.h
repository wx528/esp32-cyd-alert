#pragma once
#include <stdint.h>

enum Level : uint8_t {
  LEVEL_NORMAL = 0,
  LEVEL_WARNING,
  LEVEL_CRITICAL
};

struct Notification {
  char title[80];
  char body[200];
  Level level;
  uint32_t timestamp;  // millis() when received
};
