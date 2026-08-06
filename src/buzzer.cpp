#include "buzzer.h"

static const MelodyStep* s_steps = nullptr;
static int s_stepCount = 0;
static int s_currentStep = 0;
static uint32_t s_stepStartMs = 0;
static bool s_playing = false;

static void play_freq(uint16_t freqHz) {
  if (freqHz == 0) {
    ledcWriteTone(BUZZER_LEDC_CHANNEL, 0);
  } else {
    ledcWriteTone(BUZZER_LEDC_CHANNEL, freqHz);
  }
}

void buzzer_begin() {
  ledcAttachPin(BUZZER_PIN, BUZZER_LEDC_CHANNEL);
  s_playing = false;
  s_steps = nullptr;
  s_stepCount = 0;
}

void buzzer_play(Level level) {
  s_steps = level_melody(level, s_stepCount);
  s_currentStep = 0;
  s_stepStartMs = millis();
  s_playing = true;
  if (s_stepCount > 0) {
    play_freq(s_steps[0].freqHz);
  }
}

void buzzer_stop() {
  ledcWriteTone(BUZZER_LEDC_CHANNEL, 0);
  s_playing = false;
  s_steps = nullptr;
  s_stepCount = 0;
}

bool buzzer_is_playing() {
  return s_playing;
}

void buzzer_update() {
  if (!s_playing || !s_steps || s_stepCount == 0) return;
  uint32_t now = millis();
  if (now - s_stepStartMs >= s_steps[s_currentStep].durationMs) {
    s_currentStep++;
    if (s_currentStep >= s_stepCount) {
      // Melody finished
      ledcWriteTone(BUZZER_LEDC_CHANNEL, 0);
      s_playing = false;
      s_steps = nullptr;
      s_stepCount = 0;
    } else {
      s_stepStartMs = now;
      play_freq(s_steps[s_currentStep].freqHz);
    }
  }
}
