#include "config_validate.h"
#include <string.h>
#include <stdio.h>

ConfigError validate_config(const DeviceConfig* cfg) {
  if (!cfg) return CFG_ERR_NO_SSID;
  if (cfg->ssid[0] == '\0') return CFG_ERR_NO_SSID;
  if (cfg->mqtt_broker[0] == '\0') return CFG_ERR_NO_BROKER;
  if (cfg->mqtt_port <= 0 || cfg->mqtt_port > 65535) return CFG_ERR_BAD_PORT;
  return CFG_OK;
}

const char* mask_secret(const char* secret, char* buf, int buf_size) {
  if (!secret || !*secret) {
    snprintf(buf, buf_size, "(unset)");
    return buf;
  }
  int len = (int)strlen(secret);
  if (len <= 8) {
    snprintf(buf, buf_size, "****");
    return buf;
  }
  snprintf(buf, buf_size, "%.4s...%s", secret, secret + len - 4);
  return buf;
}
