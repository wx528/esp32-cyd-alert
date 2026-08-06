#include "config_store.h"
#include <Preferences.h>

static const char* NS = "cydalert";

bool config_store_load(DeviceConfig* cfg) {
  if (!cfg) return false;
  memset(cfg, 0, sizeof(*cfg));
  Preferences p;
  if (!p.begin(NS, true)) return false;
  String ssid = p.getString("ssid", "");
  String pass = p.getString("pass", "");
  String broker = p.getString("broker", "");
  long port = p.getLong("port", 1883);
  String muser = p.getString("muser", "");
  String mpass = p.getString("mpass", "");
  String topic = p.getString("topic", "cyd/alert/notify");
  p.end();

  strncpy(cfg->ssid, ssid.c_str(), sizeof(cfg->ssid) - 1);
  strncpy(cfg->password, pass.c_str(), sizeof(cfg->password) - 1);
  strncpy(cfg->mqtt_broker, broker.c_str(), sizeof(cfg->mqtt_broker) - 1);
  cfg->mqtt_port = port;
  strncpy(cfg->mqtt_user, muser.c_str(), sizeof(cfg->mqtt_user) - 1);
  strncpy(cfg->mqtt_pass, mpass.c_str(), sizeof(cfg->mqtt_pass) - 1);
  strncpy(cfg->mqtt_topic, topic.c_str(), sizeof(cfg->mqtt_topic) - 1);
  return cfg->ssid[0] != '\0';
}

bool config_store_save(const DeviceConfig* cfg) {
  if (!cfg) return false;
  Preferences p;
  if (!p.begin(NS, false)) return false;
  p.putString("ssid", cfg->ssid);
  p.putString("pass", cfg->password);
  p.putString("broker", cfg->mqtt_broker);
  p.putLong("port", cfg->mqtt_port);
  p.putString("muser", cfg->mqtt_user);
  p.putString("mpass", cfg->mqtt_pass);
  p.putString("topic", cfg->mqtt_topic);
  p.end();
  return true;
}

void config_store_clear() {
  Preferences p;
  if (p.begin(NS, false)) {
    p.clear();
    p.end();
  }
}

bool config_store_is_configured() {
  DeviceConfig cfg;
  if (!config_store_load(&cfg)) return false;
  return validate_config(&cfg) == CFG_OK;
}
