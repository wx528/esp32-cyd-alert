#include "display_state.h"
#include <string.h>

void display_state_init(DisplayState* ds) {
  if (!ds) return;
  ds->state = STATE_SETUP;
  ds->alertStartMs = 0;
  memset(&ds->currentAlert, 0, sizeof(ds->currentAlert));
}

void display_state_goto_setup(DisplayState* ds) {
  if (!ds) return;
  ds->state = STATE_SETUP;
}

void display_state_goto_list(DisplayState* ds) {
  if (!ds) return;
  ds->state = STATE_LIST;
}

bool display_state_show_alert(DisplayState* ds, const Notification* n, uint32_t now) {
  if (!ds || !n) return false;
  if (ds->state == STATE_SETUP) return false;
  ds->currentAlert = *n;
  ds->alertStartMs = now;
  ds->state = STATE_FULLSCREEN_ALERT;
  return true;
}

bool display_state_update(DisplayState* ds, uint32_t now) {
  if (!ds) return false;
  if (ds->state != STATE_FULLSCREEN_ALERT) return false;
  if (now - ds->alertStartMs >= FULLSCREEN_TIMEOUT_MS) {
    ds->state = STATE_LIST;
    return true;
  }
  return false;
}

bool display_state_dismiss(DisplayState* ds) {
  if (!ds) return false;
  if (ds->state != STATE_FULLSCREEN_ALERT) return false;
  ds->state = STATE_LIST;
  return true;
}
