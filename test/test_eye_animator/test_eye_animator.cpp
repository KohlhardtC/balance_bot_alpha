#include <unity.h>

#include "EyeAnimator.h"

void setUp() {}
void tearDown() {}

static EyeAnimatorConfig defaultCfg() {
  return {
      .blink_min_ms = 5000,
      .blink_max_ms = 10000,
      .frame_interval_ms = 35,
      .ip_display_ms = 5000,
      .battery_full_v = 15.5f,
      .battery_low_v = 14.5f,
      .battery_warning_v = 14.0f,
      .gaze_min_ms = 15000,
      .gaze_max_ms = 25000,
      .gaze_max_pixels = 10,
      .gaze_transit_ms = 500,
      .gaze_hold_ms = 1500,
      .wifi_rssi_strong = -50,
      .wifi_rssi_weak = -70,
  };
}

static Status healthy(float battery_v = 16.0f) {
  Status s{};
  s.battery_v = battery_v;
  s.mode = Mode::kResting;
  s.fault = nullptr;
  return s;
}

// --- Blink timing -----------------------------------------------------------

void test_eye_starts_open() {
  EyeAnimator a(defaultCfg());
  a.begin(1000);
  auto f = a.frame(1000, healthy(), -45);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, f.eyelid);
}

void test_eye_stays_open_before_blink() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(4999, healthy(), -45);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, f.eyelid);
}

void test_eye_blinks_within_max_interval() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  bool blinked = false;
  for (uint32_t t = 0; t <= 10000; t += 35) {
    auto f = a.frame(t, healthy(), -45);
    if (f.eyelid > 0.0f) {
      blinked = true;
      break;
    }
  }
  TEST_ASSERT_TRUE(blinked);
}

void test_blink_closes_then_opens() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  float peak = 0;
  bool saw_closing = false;
  bool saw_closed = false;
  bool saw_opening = false;
  bool reopened = false;
  float prev = 0;
  for (uint32_t t = 0; t <= 11000; t += 35) {
    auto f = a.frame(t, healthy(), -45);
    if (f.eyelid > prev && prev == 0.0f && !saw_closing) saw_closing = true;
    if (f.eyelid >= 1.0f) saw_closed = true;
    if (f.eyelid < prev && saw_closed && !saw_opening) saw_opening = true;
    if (f.eyelid == 0.0f && saw_opening) { reopened = true; break; }
    if (f.eyelid > peak) peak = f.eyelid;
    prev = f.eyelid;
  }
  TEST_ASSERT_TRUE(saw_closing);
  TEST_ASSERT_TRUE(saw_closed);
  TEST_ASSERT_TRUE(saw_opening);
  TEST_ASSERT_TRUE(reopened);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, peak);
}

// --- Gaze -------------------------------------------------------------------

void test_gaze_starts_centered() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(), -45);
  TEST_ASSERT_EQUAL_INT8(0, f.iris_dx);
  TEST_ASSERT_EQUAL_INT8(0, f.iris_dy);
}

void test_gaze_stays_centered_before_interval() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(14999, healthy(), -45);
  TEST_ASSERT_EQUAL_INT8(0, f.iris_dx);
  TEST_ASSERT_EQUAL_INT8(0, f.iris_dy);
}

void test_gaze_triggers_within_max_interval() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  bool gazed = false;
  for (uint32_t t = 0; t <= 25000; t += 35) {
    auto f = a.frame(t, healthy(), -45);
    if (f.iris_dx != 0 || f.iris_dy != 0) {
      gazed = true;
      break;
    }
  }
  TEST_ASSERT_TRUE(gazed);
}

void test_gaze_returns_to_center() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  bool gazed = false;
  bool returned = false;
  for (uint32_t t = 0; t <= 30000; t += 35) {
    auto f = a.frame(t, healthy(), -45);
    if (f.iris_dx != 0 || f.iris_dy != 0) gazed = true;
    if (gazed && f.iris_dx == 0 && f.iris_dy == 0) {
      returned = true;
      break;
    }
  }
  TEST_ASSERT_TRUE(gazed);
  TEST_ASSERT_TRUE(returned);
}

void test_gaze_offset_within_bounds() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  for (uint32_t t = 0; t <= 30000; t += 35) {
    auto f = a.frame(t, healthy(), -45);
    TEST_ASSERT_TRUE(f.iris_dx >= -10 && f.iris_dx <= 10);
    TEST_ASSERT_TRUE(f.iris_dy >= -10 && f.iris_dy <= 10);
  }
}

void test_gaze_full_cycle_timing() {
  // With short intervals to make the test deterministic
  EyeAnimatorConfig cfg = defaultCfg();
  cfg.gaze_min_ms = 100;
  cfg.gaze_max_ms = 101;
  cfg.gaze_transit_ms = 100;
  cfg.gaze_hold_ms = 200;
  EyeAnimator a(cfg);
  a.begin(0);

  // Should be centered at start
  auto f = a.frame(0, healthy(), -45);
  TEST_ASSERT_EQUAL_INT8(0, f.iris_dx);

  // After gaze_min_ms, a blink might block it, so advance until we see movement
  uint32_t move_start = 0;
  for (uint32_t t = 100; t <= 500; t += 10) {
    f = a.frame(t, healthy(), -45);
    if (f.iris_dx != 0 || f.iris_dy != 0) {
      move_start = t;
      break;
    }
  }
  TEST_ASSERT_TRUE(move_start > 0);

  // At transit end, should be at target
  f = a.frame(move_start + 100, healthy(), -45);
  TEST_ASSERT_TRUE(f.iris_dx != 0 || f.iris_dy != 0);

  // During hold
  f = a.frame(move_start + 200, healthy(), -45);
  TEST_ASSERT_TRUE(f.iris_dx != 0 || f.iris_dy != 0);

  // Scan for the return to center after the gaze
  bool returned = false;
  for (uint32_t t = move_start + 300; t <= move_start + 600; t += 10) {
    f = a.frame(t, healthy(), -45);
    if (f.iris_dx == 0 && f.iris_dy == 0) {
      returned = true;
      break;
    }
  }
  TEST_ASSERT_TRUE(returned);
}

// --- Battery icon -----------------------------------------------------------

void test_battery_full() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(16.0f), true);
  TEST_ASSERT_EQUAL(BatteryIcon::kFull, f.battery);
}

void test_battery_mid() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(15.0f), true);
  TEST_ASSERT_EQUAL(BatteryIcon::kMid, f.battery);
}

void test_battery_low() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(14.2f), true);
  TEST_ASSERT_EQUAL(BatteryIcon::kLow, f.battery);
}

void test_battery_critical() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(13.5f), true);
  TEST_ASSERT_EQUAL(BatteryIcon::kCritical, f.battery);
}

void test_battery_at_boundary_full() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(15.5f), true);
  TEST_ASSERT_EQUAL(BatteryIcon::kMid, f.battery);
}

void test_battery_at_boundary_low() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(14.5f), true);
  TEST_ASSERT_EQUAL(BatteryIcon::kLow, f.battery);
}

// --- WiFi icon --------------------------------------------------------------

void test_wifi_strong() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(), -40);
  TEST_ASSERT_EQUAL(WifiSignal::kStrong, f.wifi);
}

void test_wifi_good() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(), -60);
  TEST_ASSERT_EQUAL(WifiSignal::kGood, f.wifi);
}

void test_wifi_weak() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(), -80);
  TEST_ASSERT_EQUAL(WifiSignal::kWeak, f.wifi);
}

void test_wifi_none() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(), 0);
  TEST_ASSERT_EQUAL(WifiSignal::kNone, f.wifi);
}

// --- Health icon ------------------------------------------------------------

void test_health_ok_when_resting() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(), -45);
  TEST_ASSERT_TRUE(f.healthy);
}

void test_health_warn_on_fault_mode() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  Status s = healthy();
  s.mode = Mode::kFault;
  auto f = a.frame(0, s, -45);
  TEST_ASSERT_FALSE(f.healthy);
}

void test_health_warn_on_fault_string() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  Status s = healthy();
  s.fault = "IMU init failed";
  auto f = a.frame(0, s, -45);
  TEST_ASSERT_FALSE(f.healthy);
}

// --- IP display -------------------------------------------------------------

void test_show_ip_at_start() {
  EyeAnimator a(defaultCfg());
  a.begin(1000);
  auto f = a.frame(1000, healthy(), -45);
  TEST_ASSERT_TRUE(f.show_ip);
}

void test_show_ip_ends_after_duration() {
  EyeAnimator a(defaultCfg());
  a.begin(1000);
  auto f = a.frame(6001, healthy(), -45);
  TEST_ASSERT_FALSE(f.show_ip);
}

void test_show_ip_still_on_just_before_end() {
  EyeAnimator a(defaultCfg());
  a.begin(1000);
  auto f = a.frame(5999, healthy(), -45);
  TEST_ASSERT_TRUE(f.show_ip);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_eye_starts_open);
  RUN_TEST(test_eye_stays_open_before_blink);
  RUN_TEST(test_eye_blinks_within_max_interval);
  RUN_TEST(test_blink_closes_then_opens);
  RUN_TEST(test_gaze_starts_centered);
  RUN_TEST(test_gaze_stays_centered_before_interval);
  RUN_TEST(test_gaze_triggers_within_max_interval);
  RUN_TEST(test_gaze_returns_to_center);
  RUN_TEST(test_gaze_offset_within_bounds);
  RUN_TEST(test_gaze_full_cycle_timing);
  RUN_TEST(test_battery_full);
  RUN_TEST(test_battery_mid);
  RUN_TEST(test_battery_low);
  RUN_TEST(test_battery_critical);
  RUN_TEST(test_battery_at_boundary_full);
  RUN_TEST(test_battery_at_boundary_low);
  RUN_TEST(test_wifi_strong);
  RUN_TEST(test_wifi_good);
  RUN_TEST(test_wifi_weak);
  RUN_TEST(test_wifi_none);
  RUN_TEST(test_health_ok_when_resting);
  RUN_TEST(test_health_warn_on_fault_mode);
  RUN_TEST(test_health_warn_on_fault_string);
  RUN_TEST(test_show_ip_at_start);
  RUN_TEST(test_show_ip_ends_after_duration);
  RUN_TEST(test_show_ip_still_on_just_before_end);
  return UNITY_END();
}
