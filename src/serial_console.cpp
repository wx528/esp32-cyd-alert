#include "serial_console.h"
#include "notify_parser.h"
#include "level_config.h"
#include "config_validate.h"
#include "config_store.h"
#include <string.h>

static SerialHooks s_hooks;
static String s_buf;
static const size_t MAX_LINE = 512;

void serial_console_begin(const SerialHooks& hooks) {
  s_hooks = hooks;
  s_buf = "";
}

static void print_config() {
  DeviceConfig c;
  config_store_load(&c);
  char masked_pass[32], masked_mpass[32];
  mask_secret(c.password, masked_pass, sizeof(masked_pass));
  mask_secret(c.mqtt_pass, masked_mpass, sizeof(masked_mpass));
  Serial.print("OK:CONFIG:{\"ssid\":\"");
  Serial.print(c.ssid);
  Serial.print("\",\"broker\":\"");
  Serial.print(c.mqtt_broker);
  Serial.print("\",\"port\":");
  Serial.print(c.mqtt_port);
  Serial.print(",\"user\":\"");
  Serial.print(c.mqtt_user);
  Serial.print("\",\"pass\":\"");
  Serial.print(masked_pass);
  Serial.print("\",\"mpass\":\"");
  Serial.print(masked_mpass);
  Serial.print("\",\"topic\":\"");
  Serial.print(c.mqtt_topic);
  Serial.println("\"}");
}

static void execute(const String& line) {
  // NOTIFY:<title>:<body>:<level>  or  NOTIFY:<title>:<body>
  if (line.startsWith("NOTIFY:")) {
    String rest = line.substring(7);
    Notification n;
    if (parse_notify_serial(rest.c_str(), &n)) {
      n.timestamp = millis();
      Serial.println("OK:NOTIFY");
      if (s_hooks.on_notify) s_hooks.on_notify(&n);
    } else {
      Serial.println("ERR:BAD_FORMAT");
    }
    return;
  }

  if (line == "CLEAR") {
    Serial.println("OK:CLEAR");
    if (s_hooks.on_clear) s_hooks.on_clear();
    return;
  }

  if (line == "GET:CONFIG") {
    print_config();
    return;
  }

  if (line == "REBOOT") {
    Serial.println("OK:REBOOT");
    delay(200);
    ESP.restart();
    return;
  }

  if (line == "RESET:CONFIG") {
    Serial.println("OK:RESET");
    if (s_hooks.on_reset_config) s_hooks.on_reset_config();
    return;
  }

  // SET:WIFI:<ssid>:<pass>
  if (line.startsWith("SET:WIFI:")) {
    String rest = line.substring(9);
    int colon = rest.indexOf(':');
    if (colon <= 0) { Serial.println("ERR:BAD_FORMAT"); return; }
    DeviceConfig c;
    config_store_load(&c);
    strncpy(c.ssid, rest.substring(0, colon).c_str(), sizeof(c.ssid) - 1);
    c.ssid[sizeof(c.ssid) - 1] = '\0';
    strncpy(c.password, rest.substring(colon + 1).c_str(), sizeof(c.password) - 1);
    c.password[sizeof(c.password) - 1] = '\0';
    config_store_save(&c);
    Serial.println("OK:WIFI");
    if (s_hooks.on_config_changed) s_hooks.on_config_changed();
    return;
  }

  // SET:MQTT:<broker>:<port>
  if (line.startsWith("SET:MQTT:")) {
    String rest = line.substring(9);
    int colon = rest.lastIndexOf(':');
    if (colon <= 0) { Serial.println("ERR:BAD_FORMAT"); return; }
    String broker = rest.substring(0, colon);
    long port = rest.substring(colon + 1).toInt();
    if (port <= 0 || port > 65535) { Serial.println("ERR:BAD_PORT"); return; }
    DeviceConfig c;
    config_store_load(&c);
    strncpy(c.mqtt_broker, broker.c_str(), sizeof(c.mqtt_broker) - 1);
    c.mqtt_broker[sizeof(c.mqtt_broker) - 1] = '\0';
    c.mqtt_port = port;
    config_store_save(&c);
    Serial.println("OK:MQTT");
    if (s_hooks.on_config_changed) s_hooks.on_config_changed();
    return;
  }

  // SET:MQTTAUTH:<user>:<pass>
  if (line.startsWith("SET:MQTTAUTH:")) {
    String rest = line.substring(13);
    int colon = rest.indexOf(':');
    if (colon < 0) { Serial.println("ERR:BAD_FORMAT"); return; }
    DeviceConfig c;
    config_store_load(&c);
    strncpy(c.mqtt_user, rest.substring(0, colon).c_str(), sizeof(c.mqtt_user) - 1);
    c.mqtt_user[sizeof(c.mqtt_user) - 1] = '\0';
    strncpy(c.mqtt_pass, rest.substring(colon + 1).c_str(), sizeof(c.mqtt_pass) - 1);
    c.mqtt_pass[sizeof(c.mqtt_pass) - 1] = '\0';
    config_store_save(&c);
    Serial.println("OK:MQTTAUTH");
    if (s_hooks.on_config_changed) s_hooks.on_config_changed();
    return;
  }

  // SET:TOPIC:<topic>
  if (line.startsWith("SET:TOPIC:")) {
    String topic = line.substring(10);
    if (topic.length() == 0) { Serial.println("ERR:BAD_FORMAT"); return; }
    DeviceConfig c;
    config_store_load(&c);
    strncpy(c.mqtt_topic, topic.c_str(), sizeof(c.mqtt_topic) - 1);
    c.mqtt_topic[sizeof(c.mqtt_topic) - 1] = '\0';
    config_store_save(&c);
    Serial.println("OK:TOPIC");
    if (s_hooks.on_config_changed) s_hooks.on_config_changed();
    return;
  }

  Serial.println("ERR:UNKNOWN_CMD");
}

void serial_console_poll() {
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\r') continue;
    if (ch == '\n') {
      s_buf.trim();
      if (s_buf.length() > 0) {
        execute(s_buf);
      }
      s_buf = "";
    } else {
      s_buf += ch;
      if (s_buf.length() > MAX_LINE) {
        s_buf = "";
        Serial.println("ERR:TOO_LONG");
      }
    }
  }
}
