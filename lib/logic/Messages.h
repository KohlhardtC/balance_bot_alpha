#pragma once

#include <ArduinoJson.h>

#include <cstddef>

#include "RobotTypes.h"

namespace Messages {

struct Command {
  enum Type { kNone, kStandUp, kStop, kGains, kDrive };
  Type type = kNone;
  Gains gains;
  Drive drive;
};

inline const char* modeName(Mode m) {
  switch (m) {
    case Mode::kStarting: return "starting";
    case Mode::kResting: return "resting";
    case Mode::kBalancing: return "balancing";
    case Mode::kUpdating: return "updating";
    case Mode::kFault: return "fault";
  }
  return "unknown";
}

inline const char* stopReasonName(StopReason r) {
  switch (r) {
    case StopReason::kNone: return "none";
    case StopReason::kButton: return "button";
    case StopReason::kTiltCutoff: return "tilt_cutoff";
    case StopReason::kUprightTimeout: return "upright_timeout";
    case StopReason::kSpeedCap: return "speed_cap";
    case StopReason::kBatteryLow: return "battery_low";
    case StopReason::kImuFault: return "imu_fault";
    case StopReason::kWatchdog: return "watchdog";
  }
  return "unknown";
}

inline size_t formatStatus(const Status& s, char* buf, size_t len) {
  JsonDocument doc;
  doc["tilt"] = s.tilt;
  doc["tiltRate"] = s.tilt_rate;
  doc["batteryV"] = s.battery_v;
  doc["wheelSpeed"] = s.wheel_speed;
  doc["leftSpeed"] = s.left_speed;
  doc["rightSpeed"] = s.right_speed;
  doc["leftPos"] = s.left_pos;
  doc["rightPos"] = s.right_pos;
  doc["worstUs"] = s.worst_us;
  doc["mode"] = modeName(s.mode);
  doc["stopReason"] = stopReasonName(s.stop_reason);
  doc["batteryWarning"] = s.battery_warning;
  doc["driving"] = s.driving;
  doc["targetSpeed"] = s.target_speed;
  if (s.fault) doc["fault"] = s.fault;
  return serializeJson(doc, buf, len);
}

inline Command parseCommand(const char* json, size_t len) {
  JsonDocument doc;
  if (deserializeJson(doc, json, len)) return {};
  const char* cmd = doc["cmd"];
  if (!cmd) return {};
  if (strcmp(cmd, "standUp") == 0) return {Command::kStandUp, {}, {}};
  if (strcmp(cmd, "stop") == 0) return {Command::kStop, {}, {}};
  if (strcmp(cmd, "drive") == 0) {
    Command c{Command::kDrive, {}, {}};
    c.drive.speed = doc["speed"] | 0.0f;
    c.drive.turn = doc["turn"] | 0.0f;
    return c;
  }
  if (strcmp(cmd, "gains") == 0) {
    Gains g{};
    g.tilt_kp = doc["tiltKp"] | 0.0f;
    g.tilt_kd = doc["tiltKd"] | 0.0f;
    g.speed_kp = doc["speedKp"] | 0.0f;
    g.speed_ki = doc["speedKi"] | 0.0f;
    g.tilt_offset = doc["tiltOffset"] | 0.0f;
    return {Command::kGains, g, {}};
  }
  return {};
}

}  // namespace Messages
