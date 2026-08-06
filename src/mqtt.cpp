#include "mqtt_client.h"
#include "notify_parser.h"
#include "config_store.h"

static WiFiClient s_wifiClient;
static PubSubClient s_mqtt(s_wifiClient);
static DeviceConfig s_cfg;
static MqttHooks s_hooks;
static uint32_t s_lastReconnectMs = 0;
static uint32_t s_reconnectDelay = 2000;
static const uint32_t MAX_RECONNECT_DELAY = 60000;

static void mqtt_callback(char* topic, byte* payload, unsigned int length) {
  char buf[512];
  unsigned int n = length < sizeof(buf) - 1 ? length : sizeof(buf) - 1;
  memcpy(buf, payload, n);
  buf[n] = '\0';

  Notification notif;
  if (parse_notify_json(buf, &notif)) {
    notif.timestamp = millis();
    if (s_hooks.on_notify) s_hooks.on_notify(&notif);
  } else {
    Serial.print("ERR:MQTT_JSON:");
    Serial.println(buf);
  }
}

void mqtt_begin(const DeviceConfig* cfg, const MqttHooks& hooks) {
  s_cfg = *cfg;
  s_hooks = hooks;
  s_mqtt.setServer(s_cfg.mqtt_broker, (int)s_cfg.mqtt_port);
  s_mqtt.setCallback(mqtt_callback);
  s_mqtt.setBufferSize(512);
  s_lastReconnectMs = 0;
  s_reconnectDelay = 2000;
}

bool mqtt_connected() {
  return s_mqtt.connected();
}

void mqtt_reconnect() {
  s_lastReconnectMs = 0;  // force immediate attempt on next update()
}

void mqtt_update() {
  if (s_mqtt.connected()) {
    s_mqtt.loop();
    return;
  }

  uint32_t now = millis();
  if (now - s_lastReconnectMs < s_reconnectDelay) return;
  s_lastReconnectMs = now;

  Serial.print("MQTT connecting to ");
  Serial.print(s_cfg.mqtt_broker);
  Serial.print(":");
  Serial.println(s_cfg.mqtt_port);

  bool ok;
  if (s_cfg.mqtt_user[0] != '\0') {
    ok = s_mqtt.connect("cyd-alert", s_cfg.mqtt_user, s_cfg.mqtt_pass);
  } else {
    ok = s_mqtt.connect("cyd-alert");
  }

  if (ok) {
    Serial.println("MQTT connected");
    s_mqtt.subscribe(s_cfg.mqtt_topic);
    s_reconnectDelay = 2000;  // reset backoff
  } else {
    Serial.print("MQTT connect failed, rc=");
    Serial.println(s_mqtt.state());
    s_reconnectDelay = s_reconnectDelay * 2;
    if (s_reconnectDelay > MAX_RECONNECT_DELAY) s_reconnectDelay = MAX_RECONNECT_DELAY;
  }
}
