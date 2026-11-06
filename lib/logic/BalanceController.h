// BalanceController (docs/design.md, Controller): speed PI sets the target
// tilt, tilt PD sets the acceleration. Implements the PID math directly,
// matching QuickPID's timer-mode behavior (derivative on measurement,
// clamping anti-windup, output limits). Plain C++ for laptop tests.
#pragma once

#include <cmath>

#include "ImuTypes.h"

class BalanceController {
 public:
  BalanceController(float sample_rate, float target_tilt_limit, float accel_limit)
      : dt_(1.0f / sample_rate),
        target_tilt_limit_(target_tilt_limit),
        accel_limit_(accel_limit) {}

  void reset() { speed_integral_ = 0; }

  float update(const Tilt& tilt, float wheel_speed, const Drive& drive) {
    // Speed loop (PI): target_tilt from the speed error.
    // Off when speed_kp and speed_ki are both zero (slice 4).
    float speed_error = drive.speed - wheel_speed;
    speed_integral_ += speed_error * dt_;
    if (gains_.speed_ki != 0) {
      float max_i = target_tilt_limit_ / std::fabs(gains_.speed_ki);
      speed_integral_ = std::fmax(-max_i, std::fmin(speed_integral_, max_i));
    }
    float target_tilt = gains_.speed_kp * speed_error + gains_.speed_ki * speed_integral_;
    target_tilt = std::fmax(-target_tilt_limit_, std::fmin(target_tilt, target_tilt_limit_));

    // Tilt loop (PD): acceleration from the tilt error.
    // "Derivative on measurement" means using tilt.rate directly, which avoids
    // a kick when the target tilt changes.
    float tilt_error = tilt.angle - target_tilt;
    float accel = gains_.tilt_kp * tilt_error + gains_.tilt_kd * tilt.rate;
    return std::fmax(-accel_limit_, std::fmin(accel, accel_limit_));
  }

  void setGains(const Gains& g) { gains_ = g; }

 private:
  float dt_;
  float target_tilt_limit_;
  float accel_limit_;
  Gains gains_{};
  float speed_integral_ = 0;
};
