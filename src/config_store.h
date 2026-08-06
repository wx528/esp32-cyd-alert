#pragma once
#include "config_validate.h"

// NVS namespace "cydalert". Keys: ssid, pass, broker, port, muser, mpass, topic.
bool config_store_load(DeviceConfig* cfg);
bool config_store_save(const DeviceConfig* cfg);
void config_store_clear();
bool config_store_is_configured();
