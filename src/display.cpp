#include "display.h"
#include "level_config.h"
#include <stdio.h>

static const uint16_t BG_COLOR = TFT_BLACK;
static const uint16_t TITLE_COLOR = TFT_CYAN;
static const uint16_t TEXT_COLOR = TFT_WHITE;
static const uint16_t HINT_COLOR = TFT_DARKGREY;

static void format_time_ago(uint32_t timestamp, uint32_t now, char* buf, int bufSize) {
  if (timestamp == 0) { snprintf(buf, bufSize, "?"); return; }
  uint32_t diff = (now - timestamp) / 1000;
  if (diff < 60) snprintf(buf, bufSize, "%lus", diff);
  else if (diff < 3600) snprintf(buf, bufSize, "%lum", diff / 60);
  else snprintf(buf, bufSize, "%luh", diff / 3600);
}

void display_init(TFT_eSPI* tft) {
  tft->init();
  tft->setRotation(0);  // portrait 240x320
  tft->fillScreen(BG_COLOR);
  tft->setSwapBytes(true);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
}

void display_draw_clear(TFT_eSPI* tft) {
  tft->fillScreen(BG_COLOR);
}

void display_draw_setup(TFT_eSPI* tft, const char* ap_name, const char* ap_pass) {
  tft->fillScreen(BG_COLOR);
  tft->setTextDatum(TL_DATUM);
  tft->setTextColor(TITLE_COLOR, BG_COLOR);
  tft->setTextSize(1);
  tft->drawString("Setup Mode", 10, 10, 4);

  tft->setTextColor(TEXT_COLOR, BG_COLOR);
  tft->drawString("1. Connect phone to:", 10, 60, 2);
  tft->setTextColor(TFT_YELLOW, BG_COLOR);
  tft->drawString(ap_name, 10, 85, 2);

  tft->setTextColor(TEXT_COLOR, BG_COLOR);
  tft->drawString("2. Password:", 10, 115, 2);
  tft->setTextColor(TFT_YELLOW, BG_COLOR);
  tft->drawString(ap_pass, 10, 140, 2);

  tft->setTextColor(TEXT_COLOR, BG_COLOR);
  tft->drawString("3. Open 192.168.4.1", 10, 180, 2);
}

void display_draw_connecting(TFT_eSPI* tft) {
  tft->fillScreen(BG_COLOR);
  tft->setTextDatum(MC_DATUM);
  tft->setTextColor(TEXT_COLOR, BG_COLOR);
  tft->drawString("Connecting...", tft->width() / 2, tft->height() / 2, 4);
}

void display_draw_fullscreen(TFT_eSPI* tft, const Notification* n) {
  uint16_t cw = tft->width();
  uint16_t ch = tft->height();
  uint16_t lvColor = level_color(n->level);

  tft->fillScreen(BG_COLOR);

  // Level bar at top
  tft->fillRect(0, 0, cw, 20, lvColor);

  // Title
  tft->setTextDatum(TC_DATUM);
  tft->setTextColor(TEXT_COLOR, BG_COLOR);
  tft->drawString(n->title, cw / 2, 50, 4);

  // Body
  tft->setTextDatum(TL_DATUM);
  tft->setTextWrap(true);
  tft->drawString(n->body, 10, 110, 2);
  tft->setTextWrap(false);

  // Dismiss hint
  tft->setTextDatum(BC_DATUM);
  tft->setTextColor(HINT_COLOR, BG_COLOR);
  tft->drawString("Tap to dismiss", cw / 2, ch - 15, 2);
}

void display_draw_list(TFT_eSPI* tft, const ListModel* list, const DisplayStatus* status, uint32_t now) {
  uint16_t cw = tft->width();
  uint16_t ch = tft->height();

  tft->fillScreen(BG_COLOR);

  // Title bar
  tft->fillRect(0, 0, cw, 28, TFT_DARKGREY);
  tft->setTextDatum(ML_DATUM);
  tft->setTextColor(TITLE_COLOR, TFT_DARKGREY);
  tft->drawString("Notifications", 8, 14, 2);

  // Status dot
  uint16_t dotColor = (status && status->wifi_ok && status->mqtt_ok) ? TFT_GREEN : TFT_RED;
  tft->fillCircle(cw - 15, 14, 5, dotColor);

  // List items
  int yStart = 35;
  int rowHeight = 28;
  int maxRows = (ch - yStart) / rowHeight;
  int count = list_count(list);

  if (count == 0) {
    tft->setTextDatum(MC_DATUM);
    tft->setTextColor(HINT_COLOR, BG_COLOR);
    tft->drawString("...", cw / 2, ch / 2, 2);
    return;
  }

  tft->setTextDatum(TL_DATUM);
  for (int i = 0; i < count && i < maxRows; i++) {
    const Notification* n = list_get(list, i);
    int y = yStart + i * rowHeight;

    // Level dot
    tft->fillCircle(10, y + 10, 4, level_color(n->level));

    // Title (truncated to fit)
    tft->setTextColor(TEXT_COLOR, BG_COLOR);
    char titleBuf[24];
    int maxChars = 18;
    if ((int)strlen(n->title) > maxChars) {
      strncpy(titleBuf, n->title, maxChars);
      titleBuf[maxChars] = '\0';
      strcat(titleBuf, "...");
    } else {
      strcpy(titleBuf, n->title);
    }
    tft->drawString(titleBuf, 22, y + 2, 2);

    // Time ago
    char timeBuf[8];
    format_time_ago(n->timestamp, now, timeBuf, sizeof(timeBuf));
    tft->setTextColor(HINT_COLOR, BG_COLOR);
    tft->setTextDatum(TR_DATUM);
    tft->drawString(timeBuf, cw - 5, y + 2, 2);
    tft->setTextDatum(TL_DATUM);
  }
}
