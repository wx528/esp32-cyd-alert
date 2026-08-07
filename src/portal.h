#pragma once
#include <Arduino.h>
#include "config_validate.h"

struct PortalResult {
  bool submitted;
  DeviceConfig cfg;
};

// Optional callback called each iteration of the portal loop so callers can
// service serial console / button polling / etc. while waiting for submit.
typedef void (*PortalPollFn)();

PortalResult portal_run(const char* ap_name, const char* ap_pass, uint32_t timeout_ms, PortalPollFn poll = nullptr);
