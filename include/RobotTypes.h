#pragma once

#include <cstdint>

struct ImuSample {
  float ax, ay, az;  // accelerometer, m/s²
  float gx, gy, gz;  // gyroscope, deg/s
};

struct Tilt {
  float angle;  // degrees; positive = leaning forward
  float rate;   // deg/s
};

// Supervisor modes (docs/design.md, Modes)
enum class Mode : uint8_t { kStarting, kResting, kBalancing, kUpdating, kFault };

enum class StopReason : uint8_t {
  kNone,
  kButton,
  kTiltCutoff,
  kUprightTimeout,
  kSpeedCap,
  kBatteryLow,
  kImuFault,
  kWatchdog,
};

// One-shot commands (docs/design.md, Mailboxes: Events)
enum Event : uint32_t {
  kStandUp = 1 << 0,
  kStop = 1 << 1,
  kGainsChanged = 1 << 2,
  kUpdateStarting = 1 << 3,
  kSelfTestPassed = 1 << 4,
  kSelfTestFailed = 1 << 5,
  kWatchdogStop = 1 << 6,
  kUpdateFailed = 1 << 7,
};

enum class BatteryIcon : uint8_t { kFull, kMid, kLow, kCritical };

enum class WifiSignal : uint8_t { kStrong, kGood, kWeak, kNone };

struct EyeFrame {
  float eyelid;           // 0.0 = open, 1.0 = closed
  int8_t iris_dx;         // iris horizontal offset in pixels
  int8_t iris_dy;         // iris vertical offset in pixels
  BatteryIcon battery;
  WifiSignal wifi;
  bool healthy;           // false = warning icon shown
  bool show_ip;           // true during IP display at start
};

struct Drive {
  float speed = 0;  // m/s target speed when from Supervisor; raw direction signal when from page
  float turn = 0;   // m/s per wheel
};

struct Gains {
  float tilt_kp = 0;
  float tilt_kd = 0;
  float speed_kp = 0;
  float speed_ki = 0;
  float tilt_offset = 0;
};

struct Status {
  float tilt;              // degrees
  float tilt_rate;         // deg/s
  float battery_v;         // volts
  float wheel_speed;       // m/s, average of both wheels
  float left_speed;        // m/s, left wheel commanded speed
  float right_speed;       // m/s, right wheel commanded speed
  int32_t left_pos;        // STEP edges generated, left wheel (open-loop)
  int32_t right_pos;       // STEP edges generated, right wheel (open-loop)
  uint32_t worst_us;       // worst tick period since start, µs
  const char* fault;       // nullptr when healthy; short string when boot failed
  Mode mode;               // current supervisor mode
  StopReason stop_reason;  // why it last stopped (kNone while balancing)
  bool battery_warning;    // true when battery is below warning threshold
  bool driving;            // true when actively driving (non-zero ramped speed or turn)
  float target_speed;      // m/s; ramped speed setpoint from Supervisor
};
