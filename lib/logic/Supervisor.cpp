#include "Supervisor.h"

#include <cmath>

Supervisor::Supervisor(const SupervisorConfig& cfg) : cfg_(cfg) {}

Decision Supervisor::update(const SupervisorInput& in) {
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

  if (in.events & kUpdateFailed) {
    if (mode_ == Mode::kUpdating) {
      mode_ = Mode::kResting;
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

void Supervisor::handleResting(const SupervisorInput& in) {
  if (!(in.events & kStandUp)) return;
  if (in.battery_v > 0.1f && in.battery_v < cfg_.battery_stop_v) return;
  stop_reason_ = StopReason::kNone;
  self_test_pending_ = true;
}

void Supervisor::handleBalancing(const SupervisorInput& in) {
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

void Supervisor::stop(StopReason reason) {
  mode_ = Mode::kResting;
  stop_reason_ = reason;
  resetTimers();
}

void Supervisor::fault(StopReason reason) {
  mode_ = Mode::kFault;
  stop_reason_ = reason;
  resetTimers();
}

void Supervisor::resetTimers() {
  self_test_pending_ = false;
  upright_timer_ = 0;
  speed_cap_timer_ = 0;
  battery_low_timer_ = 0;
  ramped_speed_ = 0;
  ramped_turn_ = 0;
  drive_abort_timer_ = 0;
}

static float rampToward(float current, float target, float rate, float dt) {
  float step = rate * dt;
  if (target > current) return std::fmin(current + step, target);
  if (target < current) return std::fmax(current - step, target);
  return current;
}

Decision Supervisor::decide(const SupervisorInput& in) {
  Decision d{};
  d.mode = mode_;
  d.stop_reason = stop_reason_;
  d.run_self_test = self_test_pending_;
  d.battery_warning = battery_warning_;
  if (mode_ == Mode::kBalancing) {
    bool aborting = drive_abort_timer_ > 0;
    if (aborting) drive_abort_timer_ -= in.dt;

    if (!aborting && (ramped_speed_ != 0 || ramped_turn_ != 0) &&
        std::fabs(in.tilt_rate) > cfg_.drive_abort_rate) {
      drive_abort_timer_ = cfg_.drive_cmd_timeout_s;
      aborting = true;
    }

    float speed_target = 0;
    float turn_target = 0;
    if (!aborting) {
      float raw = in.drive_age_s < cfg_.drive_cmd_timeout_s ? in.drive_speed : 0;
      float cmd_turn = in.drive_age_s < cfg_.drive_cmd_timeout_s ? in.drive_turn : 0;
      if (raw > 0) speed_target = cfg_.drive_speed;
      else if (raw < 0) speed_target = -cfg_.drive_speed;
      cmd_turn = std::fmax(-cfg_.drive_turn_limit, std::fmin(cmd_turn, cfg_.drive_turn_limit));
      turn_target = cmd_turn;
    }

    ramped_speed_ = rampToward(ramped_speed_, speed_target, cfg_.drive_speed_ramp, in.dt);
    ramped_turn_ = rampToward(ramped_turn_, turn_target, cfg_.drive_speed_ramp, in.dt);
    d.drive_speed = ramped_speed_;
    d.drive_turn = ramped_turn_;
    d.driving = ramped_speed_ != 0 || ramped_turn_ != 0;
  }
  return d;
}
