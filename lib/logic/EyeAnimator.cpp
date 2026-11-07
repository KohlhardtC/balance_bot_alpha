#include "EyeAnimator.h"

static constexpr uint32_t kBlinkCloseMs = 105;
static constexpr uint32_t kBlinkHoldMs = 70;
static constexpr uint32_t kBlinkOpenMs = 140;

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
  ip_end_ms_ = now_ms + cfg_.ip_display_ms;
  blink_phase_ = BlinkPhase::kOpen;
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

BatteryIcon EyeAnimator::batteryIcon(float voltage) const {
  if (voltage > cfg_.battery_full_v) return BatteryIcon::kFull;
  if (voltage > cfg_.battery_low_v) return BatteryIcon::kMid;
  if (voltage > cfg_.battery_warning_v) return BatteryIcon::kLow;
  return BatteryIcon::kCritical;
}

EyeFrame EyeAnimator::frame(uint32_t now_ms, const Status& s, bool wifi) {
  EyeFrame f{};
  f.eyelid = updateBlink(now_ms);
  f.battery = batteryIcon(s.battery_v);
  f.wifi = wifi;
  f.healthy = (s.mode != Mode::kFault && s.fault == nullptr);
  f.show_ip = (now_ms < ip_end_ms_);
  return f;
}
