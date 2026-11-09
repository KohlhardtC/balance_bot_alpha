#include "EyeAnimator.h"

static constexpr uint32_t kBlinkCloseMs = 210;
static constexpr uint32_t kBlinkHoldMs = 140;
static constexpr uint32_t kBlinkOpenMs = 280;

static uint32_t xorshift(uint32_t& state) {
  state ^= state << 13;
  state ^= state >> 17;
  state ^= state << 5;
  return state;
}

void EyeAnimator::begin(uint32_t now_ms) {
  seed_ = now_ms | 1;
  next_blink_ms_ = now_ms + cfg_.blink_min_ms +
      (xorshift(seed_) % (cfg_.blink_max_ms - cfg_.blink_min_ms));
  next_gaze_ms_ = now_ms + cfg_.gaze_min_ms +
      (xorshift(seed_) % (cfg_.gaze_max_ms - cfg_.gaze_min_ms));
  ip_end_ms_ = now_ms + cfg_.ip_display_ms;
  blink_phase_ = BlinkPhase::kOpen;
  gaze_phase_ = GazePhase::kCenter;
}

float EyeAnimator::updateBlink(uint32_t now_ms) {
  switch (blink_phase_) {
    case BlinkPhase::kOpen:
      if (now_ms >= next_blink_ms_) {
        blink_phase_ = BlinkPhase::kClosing;
        blink_start_ms_ = now_ms;
      }
      return 0.0f;

    case BlinkPhase::kClosing: {
      uint32_t elapsed = now_ms - blink_start_ms_;
      if (elapsed >= kBlinkCloseMs) {
        blink_phase_ = BlinkPhase::kHeld;
        blink_start_ms_ = now_ms;
        return 1.0f;
      }
      return static_cast<float>(elapsed) / kBlinkCloseMs;
    }

    case BlinkPhase::kHeld:
      if (now_ms - blink_start_ms_ >= kBlinkHoldMs) {
        blink_phase_ = BlinkPhase::kOpening;
        blink_start_ms_ = now_ms;
      }
      return 1.0f;

    case BlinkPhase::kOpening: {
      uint32_t elapsed = now_ms - blink_start_ms_;
      if (elapsed >= kBlinkOpenMs) {
        blink_phase_ = BlinkPhase::kOpen;
        next_blink_ms_ = now_ms + cfg_.blink_min_ms +
            (xorshift(seed_) % (cfg_.blink_max_ms - cfg_.blink_min_ms));
        return 0.0f;
      }
      return 1.0f - static_cast<float>(elapsed) / kBlinkOpenMs;
    }
  }
  return 0.0f;
}

static const int8_t kGazeDirections[][2] = {
    {-1,  0},  // left
    { 1,  0},  // right
    { 0, -1},  // up
    {-1, -1},  // up-left
    { 1, -1},  // up-right
    {-1,  1},  // down-left
    { 1,  1},  // down-right
};
static constexpr int kNumGazeDirections = 7;

void EyeAnimator::updateGaze(uint32_t now_ms, int8_t& dx, int8_t& dy) {
  switch (gaze_phase_) {
    case GazePhase::kCenter:
      dx = 0;
      dy = 0;
      if (now_ms >= next_gaze_ms_ && blink_phase_ == BlinkPhase::kOpen) {
        int dir = xorshift(seed_) % kNumGazeDirections;
        gaze_target_dx_ = kGazeDirections[dir][0] * cfg_.gaze_max_pixels;
        gaze_target_dy_ = kGazeDirections[dir][1] * cfg_.gaze_max_pixels;
        gaze_phase_ = GazePhase::kMovingOut;
        gaze_start_ms_ = now_ms;
      }
      return;

    case GazePhase::kMovingOut: {
      uint32_t elapsed = now_ms - gaze_start_ms_;
      if (elapsed >= cfg_.gaze_transit_ms) {
        dx = gaze_target_dx_;
        dy = gaze_target_dy_;
        gaze_phase_ = GazePhase::kHolding;
        gaze_start_ms_ = now_ms;
        return;
      }
      float t = static_cast<float>(elapsed) / cfg_.gaze_transit_ms;
      float ease = t * t * (3.0f - 2.0f * t);  // smoothstep
      dx = static_cast<int8_t>(ease * gaze_target_dx_);
      dy = static_cast<int8_t>(ease * gaze_target_dy_);
      return;
    }

    case GazePhase::kHolding:
      dx = gaze_target_dx_;
      dy = gaze_target_dy_;
      if (now_ms - gaze_start_ms_ >= cfg_.gaze_hold_ms) {
        gaze_phase_ = GazePhase::kMovingBack;
        gaze_start_ms_ = now_ms;
      }
      return;

    case GazePhase::kMovingBack: {
      uint32_t elapsed = now_ms - gaze_start_ms_;
      if (elapsed >= cfg_.gaze_transit_ms) {
        dx = 0;
        dy = 0;
        gaze_phase_ = GazePhase::kCenter;
        next_gaze_ms_ = now_ms + cfg_.gaze_min_ms +
            (xorshift(seed_) % (cfg_.gaze_max_ms - cfg_.gaze_min_ms));
        return;
      }
      float t = static_cast<float>(elapsed) / cfg_.gaze_transit_ms;
      float ease = t * t * (3.0f - 2.0f * t);
      dx = static_cast<int8_t>(gaze_target_dx_ * (1.0f - ease));
      dy = static_cast<int8_t>(gaze_target_dy_ * (1.0f - ease));
      return;
    }
  }
  dx = 0;
  dy = 0;
}

BatteryIcon EyeAnimator::batteryIcon(float voltage) const {
  if (voltage > cfg_.battery_full_v) return BatteryIcon::kFull;
  if (voltage > cfg_.battery_low_v) return BatteryIcon::kMid;
  if (voltage > cfg_.battery_warning_v) return BatteryIcon::kLow;
  return BatteryIcon::kCritical;
}

WifiSignal EyeAnimator::wifiSignal(int8_t rssi) const {
  if (rssi == 0) return WifiSignal::kNone;
  if (rssi >= cfg_.wifi_rssi_strong) return WifiSignal::kStrong;
  if (rssi >= cfg_.wifi_rssi_weak) return WifiSignal::kGood;
  return WifiSignal::kWeak;
}

EyeFrame EyeAnimator::frame(uint32_t now_ms, const Status& s, int8_t wifi_rssi) {
  EyeFrame f{};
  f.eyelid = updateBlink(now_ms);
  updateGaze(now_ms, f.iris_dx, f.iris_dy);
  f.battery = batteryIcon(s.battery_v);
  f.wifi = wifiSignal(wifi_rssi);
  f.healthy = (s.mode != Mode::kFault && s.fault == nullptr);
  f.show_ip = (now_ms < ip_end_ms_);
  return f;
}
