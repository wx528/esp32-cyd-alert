#include <Arduino.h>
#include <WiFi.h>
#include <XPT2046_Touchscreen.h>
#include <SPI.h>
#include "config_validate.h"
#include "config_store.h"
#include "display_state.h"
#include "list_model.h"
#include "level_config.h"
#include "display.h"
#include "buzzer.h"
#include "serial_console.h"
#include "portal.h"
#include "mqtt_client.h"

static const char* AP_NAME = "CYD-Alert-Setup";
static const char* AP_PASS = "alertsetup";
static const uint32_t PORTAL_TIMEOUT_MS = 10UL * 60 * 1000;
static const uint32_t WIFI_CONNECT_TIMEOUT_MS = 20UL * 1000;
static const uint8_t BOOT_PIN = 0;
static const uint32_t BOOT_HOLD_MS = 5000;

// CYD touch (XPT2046) on HSPI
static const uint8_t TOUCH_CS = 33;
static const uint8_t TOUCH_IRQ = 36;
static const uint8_t TOUCH_SCK = 25;
static const uint8_t TOUCH_MISO = 39;
static const uint8_t TOUCH_MOSI = 32;
static const uint32_t TOUCH_DEBOUNCE_MS = 300;

static TFT_eSPI tft;
static SPIClass touchSpi(HSPI);
static XPT2046_Touchscreen touch(TOUCH_CS, TOUCH_IRQ);

static DeviceConfig s_cfg;
static DisplayState s_ds;
static ListModel s_list;
static bool s_wifiOk = false;
static bool s_mqttOk = false;

static void handle_new_notification(const Notification* n) {
  list_add(&s_list, n);
  uint32_t now = millis();
  if (display_state_show_alert(&s_ds, n, now)) {
    display_draw_fullscreen(&tft, &s_ds.currentAlert);
    buzzer_play(n->level);
  }
}

static void handle_clear() {
  list_clear(&s_list);
  if (s_ds.state == STATE_LIST) {
    display_draw_list(&tft, &s_list, nullptr, millis());
  }
}

static void handle_config_changed() {
  config_store_load(&s_cfg);
  mqtt_begin(&s_cfg, {handle_new_notification});
  mqtt_reconnect();
}

static void handle_reset_config() {
  config_store_clear();
  delay(200);
  ESP.restart();
}

static void poll_serial_during_setup() {
  serial_console_poll();
}

static void enter_portal() {
  display_state_goto_setup(&s_ds);
  display_draw_setup(&tft, AP_NAME, AP_PASS);
  PortalResult r = portal_run(AP_NAME, AP_PASS, PORTAL_TIMEOUT_MS, poll_serial_during_setup);
  if (r.submitted) {
    config_store_save(&r.cfg);
  }
  ESP.restart();
}

static void enter_connecting() {
  display_draw_connecting(&tft);
  WiFi.mode(WIFI_STA);
  WiFi.begin(s_cfg.ssid, s_cfg.password);
}

static void redraw_list() {
  DisplayStatus st;
  st.wifi_ok = s_wifiOk;
  st.mqtt_ok = s_mqttOk;
  display_draw_list(&tft, &s_list, &st, millis());
}

static SerialHooks s_serialHooks = {
  handle_new_notification,
  handle_clear,
  handle_config_changed,
  handle_reset_config
};

static MqttHooks s_mqttHooks = {
  handle_new_notification
};

static void check_boot_button() {
  static uint32_t pressStart = 0;
  if (digitalRead(BOOT_PIN) == LOW) {
    if (pressStart == 0) pressStart = millis();
    uint32_t held = millis() - pressStart;
    if (held >= BOOT_HOLD_MS) {
      Serial.println("OK:RESET (boot button)");
      config_store_clear();
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_RED, TFT_BLACK);
      tft.setTextDatum(MC_DATUM);
      tft.drawString("Config erased", tft.width() / 2, tft.height() / 2, 2);
      delay(1500);
      ESP.restart();
    } else if (held > 500) {
      int remain = (int)((BOOT_HOLD_MS - held) / 1000) + 1;
      int16_t cw = tft.width(), ch = tft.height();
      tft.fillRect(0, ch - 40, cw, 20, TFT_BLACK);
      tft.setTextColor(TFT_YELLOW, TFT_BLACK);
      tft.setTextDatum(MC_DATUM);
      char msg[32];
      snprintf(msg, sizeof(msg), "Hold %ds to erase", remain);
      tft.drawString(msg, cw / 2, ch - 30, 2);
    }
  } else {
    if (pressStart != 0) {
      uint32_t held = millis() - pressStart;
      pressStart = 0;
      if (held < 500) {
        // Short press: dismiss alert
        if (s_ds.state == STATE_FULLSCREEN_ALERT) {
          buzzer_stop();
          display_state_dismiss(&s_ds);
          redraw_list();
        }
      } else {
        // Released after long press but before threshold: restore display
        if (s_ds.state == STATE_FULLSCREEN_ALERT) {
          display_draw_fullscreen(&tft, &s_ds.currentAlert);
        } else {
          redraw_list();
        }
      }
    }
  }
}

static void check_touch() {
  static uint32_t lastTap = 0;
  static bool waitingRelease = false;
  if (!touch.touched()) { waitingRelease = false; return; }
  if (waitingRelease) return;
  uint32_t now = millis();
  if (now - lastTap < TOUCH_DEBOUNCE_MS) return;
  lastTap = now;
  waitingRelease = true;
  // Tap dismisses fullscreen alert
  if (s_ds.state == STATE_FULLSCREEN_ALERT) {
    buzzer_stop();
    display_state_dismiss(&s_ds);
    redraw_list();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_PIN, INPUT_PULLUP);
  delay(100);
  Serial.println("CYD Alert Ready");

  display_init(&tft);
  display_state_init(&s_ds);
  list_init(&s_list);

  touchSpi.begin(TOUCH_SCK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
  touch.begin(touchSpi);

  buzzer_begin();
  serial_console_begin(s_serialHooks);

  if (!config_store_is_configured()) {
    enter_portal();
    return;
  }

  config_store_load(&s_cfg);
  mqtt_begin(&s_cfg, s_mqttHooks);
  enter_connecting();
}

void loop() {
  serial_console_poll();
  buzzer_update();
  check_boot_button();
  check_touch();

  uint32_t now = millis();

  // Handle fullscreen alert timeout
  if (display_state_update(&s_ds, now)) {
    buzzer_stop();
    redraw_list();
  }

  // WiFi connection management
  static int s_wifiFailCount = 0;
  static const int WIFI_FAIL_TO_PORTAL = 30;  // fail 30 times -> back to portal

  if (s_ds.state != STATE_SETUP) {
    if (WiFi.status() == WL_CONNECTED) {
      s_wifiFailCount = 0;  // reset on success
      if (!s_wifiOk) {
        s_wifiOk = true;
        if (s_ds.state == STATE_LIST) redraw_list();
      }
      // MQTT
      mqtt_update();
      bool wasMqttOk = s_mqttOk;
      s_mqttOk = mqtt_connected();
      if (wasMqttOk != s_mqttOk && s_ds.state == STATE_LIST) redraw_list();
    } else {
      if (s_wifiOk) {
        s_wifiOk = false;
        s_mqttOk = false;
        if (s_ds.state == STATE_LIST) redraw_list();
      }
      s_wifiFailCount++;
      if (s_wifiFailCount >= WIFI_FAIL_TO_PORTAL) {
        // WiFi can't connect (wrong creds or unreachable) -> back to portal
        enter_portal();
        return;
      }
      WiFi.reconnect();
      delay(1000);  // retry every 1s instead of every 100ms
      return;
    }
  }

  // Periodically refresh list view to update time-ago labels
  static uint32_t lastListRefresh = 0;
  if (s_ds.state == STATE_LIST && now - lastListRefresh >= 10000) {
    lastListRefresh = now;
    redraw_list();
  }

  delay(20);
}
