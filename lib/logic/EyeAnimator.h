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
  uint32_t gaze_min_ms;
  uint32_t gaze_max_ms;
  int8_t gaze_max_pixels;
  uint32_t gaze_transit_ms;
  uint32_t gaze_hold_ms;
  int8_t wifi_rssi_strong;
  int8_t wifi_rssi_weak;
};

class EyeAnimator {
 public:
  explicit EyeAnimator(const EyeAnimatorConfig& cfg) : cfg_(cfg) {}

  void begin(uint32_t now_ms);
  EyeFrame frame(uint32_t now_ms, const Status& s, int8_t wifi_rssi);

 private:
  enum class BlinkPhase : uint8_t { kOpen, kClosing, kHeld, kOpening };
  enum class GazePhase : uint8_t { kCenter, kMovingOut, kHolding, kMovingBack };

  float updateBlink(uint32_t now_ms);
  void updateGaze(uint32_t now_ms, int8_t& dx, int8_t& dy);
  BatteryIcon batteryIcon(float voltage) const;
  WifiSignal wifiSignal(int8_t rssi) const;

  EyeAnimatorConfig cfg_;
  uint32_t next_blink_ms_ = 0;
  uint32_t blink_start_ms_ = 0;
  uint32_t ip_end_ms_ = 0;
  uint32_t seed_ = 1;
  BlinkPhase blink_phase_ = BlinkPhase::kOpen;

  uint32_t next_gaze_ms_ = 0;
  uint32_t gaze_start_ms_ = 0;
  GazePhase gaze_phase_ = GazePhase::kCenter;
  int8_t gaze_target_dx_ = 0;
  int8_t gaze_target_dy_ = 0;
};
