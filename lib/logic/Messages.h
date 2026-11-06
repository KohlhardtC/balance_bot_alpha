#pragma once

#include <ArduinoJson.h>

#include <cstddef>

#include "ImuTypes.h"

namespace Messages {

struct Command {
  enum Type { kNone };
  Type type = kNone;
};

inline size_t formatStatus(const Status& s, char* buf, size_t len) {
  JsonDocument doc;
  doc["tilt"] = s.tilt;
  doc["tiltRate"] = s.tilt_rate;
  doc["batteryV"] = s.battery_v;
  doc["worstUs"] = s.worst_us;
  if (s.fault) doc["fault"] = s.fault;
  return serializeJson(doc, buf, len);
}

inline Command parseCommand(const char* json, size_t len) {
  JsonDocument doc;
  if (deserializeJson(doc, json, len)) return {};
  return {};
}

}  // namespace Messages
