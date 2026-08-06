#include "level_config.h"
#include <string.h>
#include <ctype.h>

uint16_t level_color(Level level) {
  switch (level) {
    case LEVEL_WARNING:  return 0xFFE0;  // yellow
    case LEVEL_CRITICAL: return 0xF800;  // red
    default:             return 0x07E0;  // green
  }
}

// Normal: single beep 1000Hz 150ms
static const MelodyStep MELODY_NORMAL[] = {
  {1000, 150}
};
// Warning: two beeps 1500Hz
static const MelodyStep MELODY_WARNING[] = {
  {1500, 150}, {0, 100}, {1500, 150}
};
// Critical: three rapid beeps x3 groups, 2000Hz
static const MelodyStep MELODY_CRITICAL[] = {
  {2000, 100}, {0, 50}, {2000, 100}, {0, 50}, {2000, 100},
  {0, 300},
  {2000, 100}, {0, 50}, {2000, 100}, {0, 50}, {2000, 100},
  {0, 300},
  {2000, 100}, {0, 50}, {2000, 100}, {0, 50}, {2000, 100}
};

const MelodyStep* level_melody(Level level, int& stepCount) {
  switch (level) {
    case LEVEL_WARNING:
      stepCount = sizeof(MELODY_WARNING) / sizeof(MelodyStep);
      return MELODY_WARNING;
    case LEVEL_CRITICAL:
      stepCount = sizeof(MELODY_CRITICAL) / sizeof(MelodyStep);
      return MELODY_CRITICAL;
    default:
      stepCount = sizeof(MELODY_NORMAL) / sizeof(MelodyStep);
      return MELODY_NORMAL;
  }
}

static void to_lower(char* buf, int size, const char* src) {
  for (int i = 0; i < size - 1 && src[i]; i++) {
    buf[i] = (char)tolower((unsigned char)src[i]);
  }
  buf[size - 1] = '\0';
}

Level parse_level(const char* str) {
  if (!str || !*str) return LEVEL_NORMAL;
  char buf[16];
  to_lower(buf, sizeof(buf), str);
  if (strcmp(buf, "warning") == 0) return LEVEL_WARNING;
  if (strcmp(buf, "critical") == 0) return LEVEL_CRITICAL;
  return LEVEL_NORMAL;
}

const char* level_name(Level level) {
  switch (level) {
    case LEVEL_WARNING:  return "warning";
    case LEVEL_CRITICAL: return "critical";
    default:             return "normal";
  }
}
