#pragma once
#include <Arduino.h>
#include "config_validate.h"

struct PortalResult {
  bool submitted;
  DeviceConfig cfg;
};

PortalResult portal_run(const char* ap_name, const char* ap_pass, uint32_t timeout_ms);
