#pragma once
#include <TFT_eSPI.h>
#include "notification.h"
#include "list_model.h"
#include "display_state.h"

struct DisplayStatus {
  bool wifi_ok;
  bool mqtt_ok;
};

void display_init(TFT_eSPI* tft);
void display_draw_setup(TFT_eSPI* tft, const char* ap_name, const char* ap_pass);
void display_draw_connecting(TFT_eSPI* tft);
void display_draw_fullscreen(TFT_eSPI* tft, const Notification* n);
void display_draw_list(TFT_eSPI* tft, const ListModel* list, const DisplayStatus* status, uint32_t now);
void display_draw_clear(TFT_eSPI* tft);
