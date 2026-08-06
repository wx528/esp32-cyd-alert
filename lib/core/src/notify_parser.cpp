#include "notify_parser.h"
#include "level_config.h"
#include <ArduinoJson.h>
#include <string.h>
#include <ctype.h>

static void copy_str(char* dst, int dst_size, const char* src) {
  if (!src) { dst[0] = '\0'; return; }
  int i = 0;
  while (src[i] && i < dst_size - 1) { dst[i] = src[i]; i++; }
  dst[i] = '\0';
}

// Case-insensitive string equality
static bool ieq(const char* a, const char* b) {
  while (*a && *b) {
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return false;
    a++; b++;
  }
  return *a == '\0' && *b == '\0';
}

static bool is_level_name(const char* s) {
  return ieq(s, "normal") || ieq(s, "warning") || ieq(s, "critical");
}

bool parse_notify_json(const char* json, Notification* out) {
  if (!json || !*json || !out) return false;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, json);
  if (err) return false;

  const char* title = doc["title"];
  if (!title || !*title) return false;

  copy_str(out->title, sizeof(out->title), title);
  copy_str(out->body, sizeof(out->body), doc["body"] | "");
  out->level = parse_level(doc["level"] | "normal");
  out->timestamp = 0;
  return true;
}

bool parse_notify_serial(const char* text, Notification* out) {
  if (!text || !*text || !out) return false;

  // Find first colon (separates title from rest)
  const char* firstColon = strchr(text, ':');
  if (!firstColon) {
    // No colon - entire text is title, no body, default level
    copy_str(out->title, sizeof(out->title), text);
    out->body[0] = '\0';
    out->level = LEVEL_NORMAL;
    out->timestamp = 0;
    return true;
  }

  int titleLen = (int)(firstColon - text);
  if (titleLen == 0 || titleLen >= (int)sizeof(out->title)) return false;
  memcpy(out->title, text, titleLen);
  out->title[titleLen] = '\0';

  const char* rest = firstColon + 1;

  // Check if the last colon-separated segment is a valid level name
  const char* lastColon = strrchr(rest, ':');
  if (lastColon && lastColon != rest) {
    const char* maybeLevel = lastColon + 1;
    if (is_level_name(maybeLevel)) {
      Level lv = parse_level(maybeLevel);
      // Body is everything between firstColon+1 and lastColon
      int bodyLen = (int)(lastColon - rest);
      if (bodyLen >= (int)sizeof(out->body)) bodyLen = sizeof(out->body) - 1;
      memcpy(out->body, rest, bodyLen);
      out->body[bodyLen] = '\0';
      out->level = lv;
      out->timestamp = 0;
      return true;
    }
  }

  // No level suffix - rest is body
  copy_str(out->body, sizeof(out->body), rest);
  out->level = LEVEL_NORMAL;
  out->timestamp = 0;
  return true;
}
