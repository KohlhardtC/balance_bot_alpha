// Supervisor (docs/design.md, Modes): the five modes, stop reasons, battery
// warning and the drive-command timeout. Plain C++ so the laptop tests can
// run it.
#pragma once

#include <cmath>
#include <cstdint>

#include "ImuTypes.h"

struct SupervisorInput {
  float tilt;          // degrees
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
  float drive_speed;  // target speed for BalanceController (zeroed when stale or not balancing)
  float drive_turn;   // turn for BalanceController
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
};

class Supervisor {
 public:
  explicit Supervisor(const SupervisorConfig& cfg) : cfg_(cfg) {}

  Decision update(const SupervisorInput& in) {
    battery_warning_ = in.battery_v > 0.1f && in.battery_v < cfg_.battery_warning_v;

    if (self_test_pending_) {
      if (in.events & kSelfTestPassed) {
        mode_ = Mode::kBalancing;
        self_test_pending_ = false;
      } else if (in.events & kSelfTestFailed) {
        self_test_pending_ = false;
        fault(StopReason::kNone);
        return decide(in);
      }
    }

    if (in.events & kUpdateStarting) {
      if (mode_ == Mode::kResting || mode_ == Mode::kFault) {
        mode_ = Mode::kUpdating;
        return decide(in);
      }
    }

    switch (mode_) {
      case Mode::kResting:
        handleResting(in);
        break;
      case Mode::kBalancing:
        handleBalancing(in);
        break;
      default:
        break;
    }
    return decide(in);
  }

  Mode mode() const { return mode_; }
  StopReason stopReason() const { return stop_reason_; }

 private:
  void handleResting(const SupervisorInput& in) {
    if (!(in.events & kStandUp)) return;
    if (in.battery_v > 0.1f && in.battery_v < cfg_.battery_stop_v) return;
    self_test_pending_ = true;
  }

  void handleBalancing(const SupervisorInput& in) {
    if (in.events & kSelfTestFailed) { fault(StopReason::kNone); return; }
    if (in.events & kStop) { stop(StopReason::kButton); return; }
    if (in.events & kWatchdogStop) { stop(StopReason::kWatchdog); return; }
    if (in.imu_fault) { fault(StopReason::kImuFault); return; }
    if (std::fabs(in.tilt) > cfg_.tilt_cutoff) { stop(StopReason::kTiltCutoff); return; }

    bool upright = std::fabs(in.tilt) < cfg_.upright_threshold;
    if (upright) {
      upright_timer_ = 0;
      speed_cap_timer_ = 0;
    } else {
      upright_timer_ += in.dt;
      if (upright_timer_ >= cfg_.upright_timeout_s) { stop(StopReason::kUprightTimeout); return; }
      if (std::fabs(in.wheel_speed) >= cfg_.wheel_speed_limit - 0.001f) {
        speed_cap_timer_ += in.dt;
        if (speed_cap_timer_ >= cfg_.speed_cap_timeout_s) { stop(StopReason::kSpeedCap); return; }
      } else {
        speed_cap_timer_ = 0;
      }
    }

    if (in.battery_v > 0.1f && in.battery_v < cfg_.battery_stop_v) {
      battery_low_timer_ += in.dt;
      if (battery_low_timer_ >= cfg_.battery_low_duration_s) {
        stop(StopReason::kBatteryLow);
        return;
      }
    } else {
      battery_low_timer_ = 0;
    }
  }

  void stop(StopReason reason) {
    mode_ = Mode::kResting;
    stop_reason_ = reason;
    resetTimers();
  }

  void fault(StopReason reason) {
    mode_ = Mode::kFault;
    stop_reason_ = reason;
    resetTimers();
  }

  void resetTimers() {
    self_test_pending_ = false;
    upright_timer_ = 0;
    speed_cap_timer_ = 0;
    battery_low_timer_ = 0;
  }

  Decision decide(const SupervisorInput& in) const {
    Decision d{};
    d.mode = self_test_pending_ ? Mode::kBalancing : mode_;
    d.stop_reason = stop_reason_;
    d.run_self_test = self_test_pending_;
    d.battery_warning = battery_warning_;
    if (mode_ == Mode::kBalancing) {
      d.drive_speed = in.drive_age_s < cfg_.drive_cmd_timeout_s ? in.drive_speed : 0;
      d.drive_turn = in.drive_age_s < cfg_.drive_cmd_timeout_s ? in.drive_turn : 0;
    }
    return d;
  }

  SupervisorConfig cfg_;
  Mode mode_ = Mode::kResting;
  StopReason stop_reason_ = StopReason::kNone;
  bool self_test_pending_ = false;
  bool battery_warning_ = false;
  float upright_timer_ = 0;
  float speed_cap_timer_ = 0;
  float battery_low_timer_ = 0;
};
