#pragma once
#include "notification.h"

// Parse MQTT JSON message into Notification.
// Returns true on success. level defaults to LEVEL_NORMAL if missing/invalid.
// Sets timestamp to 0 (caller fills in millis()).
bool parse_notify_json(const char* json, Notification* out);

// Parse serial text command "title:body" or "title:body:level".
// Title is required, body defaults to "", level defaults to normal.
// Returns true on success.
bool parse_notify_serial(const char* text, Notification* out);
