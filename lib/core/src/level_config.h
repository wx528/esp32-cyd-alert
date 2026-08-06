#pragma once
#include <stdint.h>
#include "notification.h"

// RGB565 colors
uint16_t level_color(Level level);

// Buzzer melody: array of (freqHz, durationMs) steps. freqHz=0 means silence.
struct MelodyStep {
  uint16_t freqHz;
  uint16_t durationMs;
};

const MelodyStep* level_melody(Level level, int& stepCount);

// Parse level string ("normal"/"warning"/"critical"), case-insensitive.
// Returns LEVEL_NORMAL for unknown values.
Level parse_level(const char* str);

// Level name string for display
const char* level_name(Level level);
