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

struct Status {
  float tilt;              // degrees
  float tiltRate;          // deg/s
  float batteryV;          // volts
  uint32_t worstUs;        // worst tick period since start, µs
  const char* fault;       // nullptr when healthy; short string when boot failed
};
