#pragma once
#include <stdint.h>
#include "notification.h"

enum DisplayStateType : uint8_t {
  STATE_SETUP = 0,
  STATE_LIST,
  STATE_FULLSCREEN_ALERT
};

#define FULLSCREEN_TIMEOUT_MS 5000UL

struct DisplayState {
  DisplayStateType state;
  Notification currentAlert;   // valid when state == FULLSCREEN_ALERT
  uint32_t alertStartMs;       // millis() when alert started
};

void display_state_init(DisplayState* ds);
void display_state_goto_setup(DisplayState* ds);
void display_state_goto_list(DisplayState* ds);
// Show notification full-screen. Returns true if state changed (or alert replaced).
bool display_state_show_alert(DisplayState* ds, const Notification* n, uint32_t now);
// Check for timeout. Returns true if transitioned from FULLSCREEN_ALERT -> LIST.
bool display_state_update(DisplayState* ds, uint32_t now);
// Dismiss current alert. Returns true if transitioned FULLSCREEN_ALERT -> LIST.
bool display_state_dismiss(DisplayState* ds);
