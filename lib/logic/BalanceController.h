// BalanceController (docs/design.md, Controller): speed PI sets the target
// tilt, tilt PD sets the acceleration. Implements the PID math directly,
// matching QuickPID's timer-mode behavior (derivative on measurement,
// clamping anti-windup, output limits). Plain C++ for laptop tests.
#pragma once

#include "ImuTypes.h"

class BalanceController {
 public:
  BalanceController(float sample_rate, float target_tilt_limit, float accel_limit);

  void reset();
  float update(const Tilt& tilt, float wheel_speed, const Drive& drive);
  void setGains(const Gains& g);

 private:
  float dt_;
  float target_tilt_limit_;
  float accel_limit_;
  Gains gains_{};
  float speed_integral_ = 0;
};
