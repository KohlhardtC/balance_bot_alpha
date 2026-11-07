#pragma once

#include <cstdint>

#include "RobotTypes.h"

struct EyeAnimatorConfig {
  uint32_t blink_min_ms;
  uint32_t blink_max_ms;
  uint32_t frame_interval_ms;
  uint32_t ip_display_ms;
  float battery_full_v;
  float battery_low_v;
  float battery_warning_v;
};

class EyeAnimator {
 public:
  explicit EyeAnimator(const EyeAnimatorConfig& cfg) : cfg_(cfg) {}

  void begin(uint32_t now_ms);
  EyeFrame frame(uint32_t now_ms, const Status& s, bool wifi);

 private:
  enum class BlinkPhase : uint8_t { kOpen, kClosing, kHeld, kOpening };

  float updateBlink(uint32_t now_ms);
  BatteryIcon batteryIcon(float voltage) const;

  EyeAnimatorConfig cfg_;
  uint32_t next_blink_ms_ = 0;
  uint32_t blink_start_ms_ = 0;
  uint32_t ip_end_ms_ = 0;
  uint32_t seed_ = 1;
  BlinkPhase blink_phase_ = BlinkPhase::kOpen;
};
