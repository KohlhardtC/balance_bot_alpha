#include "BalanceController.h"

#include <cmath>

BalanceController::BalanceController(float sample_rate, float target_tilt_limit, float accel_limit,
                                     float com_height_m)
    : dt_(1.0f / sample_rate),
      target_tilt_limit_(target_tilt_limit),
      accel_limit_(accel_limit),
      com_height_m_(com_height_m) {}

void BalanceController::reset() { speed_integral_ = 0; }

float BalanceController::update(const Tilt& tilt, float wheel_speed, const Drive& drive) {
  // Body speed: wheel speed plus CoM velocity from tilt rate (reacts within one tick).
  float body_speed = wheel_speed + com_height_m_ * tilt.rate * (3.14159265f / 180.0f);

  // Speed loop (PI): drive.speed is a velocity setpoint (m/s); the integral
  // finds the lean angle that holds that speed on any surface.
  float speed_error = drive.speed - body_speed;
  speed_integral_ += speed_error * dt_;
  if (gains_.speed_ki != 0) {
    float max_i = target_tilt_limit_ / std::fabs(gains_.speed_ki);
    speed_integral_ = std::fmax(-max_i, std::fmin(speed_integral_, max_i));
  }
  float target_tilt = gains_.speed_kp * speed_error + gains_.speed_ki * speed_integral_;
  target_tilt = std::fmax(-target_tilt_limit_, std::fmin(target_tilt, target_tilt_limit_));
  target_tilt += gains_.tilt_offset;

  // Tilt loop (PD): acceleration from the tilt error.
  float tilt_error = tilt.angle - target_tilt;
  float accel = gains_.tilt_kp * tilt_error + gains_.tilt_kd * tilt.rate;
  return std::fmax(-accel_limit_, std::fmin(accel, accel_limit_));
}

void BalanceController::setGains(const Gains& g) { gains_ = g; }
