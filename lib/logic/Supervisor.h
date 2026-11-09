// Supervisor (docs/design.md, Modes): the five modes, stop reasons, battery
// warning and the drive-command timeout. Plain C++ so the laptop tests can
// run it.
#pragma once

#include <cstdint>

#include "RobotTypes.h"

struct SupervisorInput {
  float tilt;          // degrees
  float tilt_rate;     // deg/s
  float battery_v;     // volts, smoothed
  float wheel_speed;   // m/s, absolute
  float drive_speed;   // m/s target from the page
  float drive_turn;    // m/s per wheel from the page
  float drive_age_s;   // seconds since last drive command
  uint32_t events;     // bitfield of Event
  bool imu_fault;      // IMU didn't respond
  float dt;            // seconds since last update
};

struct Decision {
  Mode mode;
  StopReason stop_reason;
  bool run_self_test;
  bool battery_warning;
  bool driving;
  float drive_speed;
  float drive_turn;
};

struct SupervisorConfig {
  float tilt_cutoff;
  float upright_threshold;
  float upright_timeout_s;
  float speed_cap_timeout_s;
  float wheel_speed_limit;
  float drive_cmd_timeout_s;
  float battery_warning_v;
  float battery_stop_v;
  float battery_low_duration_s;
  float drive_speed;
  float drive_speed_ramp;
  float drive_abort_rate;
  float drive_turn_limit;
};

class Supervisor {
 public:
  explicit Supervisor(const SupervisorConfig& cfg);

  Decision update(const SupervisorInput& in);
  Mode mode() const { return mode_; }
  StopReason stopReason() const { return stop_reason_; }

 private:
  void handleResting(const SupervisorInput& in);
  void handleBalancing(const SupervisorInput& in);
  void stop(StopReason reason);
  void fault(StopReason reason);
  void resetTimers();
  Decision decide(const SupervisorInput& in);

  SupervisorConfig cfg_;
  Mode mode_ = Mode::kResting;
  StopReason stop_reason_ = StopReason::kNone;
  bool self_test_pending_ = false;
  bool battery_warning_ = false;
  float upright_timer_ = 0;
  float speed_cap_timer_ = 0;
  float battery_low_timer_ = 0;
  float ramped_speed_ = 0;
  float ramped_turn_ = 0;
  float drive_abort_timer_ = 0;
};
