#pragma once
#include <stdint.h>

struct DeviceConfig {
  char ssid[64];
  char password[64];
  char mqtt_broker[128];
  long mqtt_port;          // default 1883
  char mqtt_user[64];      // optional, empty = no auth
  char mqtt_pass[64];      // optional
  char mqtt_topic[128];    // default "cyd/alert/notify"
};

enum ConfigError : uint8_t {
  CFG_OK = 0,
  CFG_ERR_NO_SSID,
  CFG_ERR_NO_BROKER,
  CFG_ERR_BAD_PORT
};

ConfigError validate_config(const DeviceConfig* cfg);

// Mask a sensitive string for display: "sk-ab...ef12" or "(unset)"
const char* mask_secret(const char* secret, char* buf, int buf_size);
