#pragma once
#include <Arduino.h>
#include "level_config.h"

#define BUZZER_PIN 27
#define BUZZER_LEDC_CHANNEL 0
#define BUZZER_LEDC_RESOLUTION 8  // 8-bit resolution

void buzzer_begin();
void buzzer_play(Level level);
void buzzer_stop();
bool buzzer_is_playing();
void buzzer_update();  // call in loop()
