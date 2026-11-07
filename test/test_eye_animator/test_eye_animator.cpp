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
  auto f = a.frame(1000, healthy(), true);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, f.eyelid);
}

void test_eye_stays_open_before_blink() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(4999, healthy(), true);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, f.eyelid);
}

void test_eye_blinks_within_max_interval() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  bool blinked = false;
  for (uint32_t t = 0; t <= 10000; t += 35) {
    auto f = a.frame(t, healthy(), true);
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
  // Sample every 35ms (frame interval) and record the eyelid trajectory.
  float peak = 0;
  bool saw_closing = false;
  bool saw_closed = false;
  bool saw_opening = false;
  bool reopened = false;
  float prev = 0;
  for (uint32_t t = 0; t <= 11000; t += 35) {
    auto f = a.frame(t, healthy(), true);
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

void test_wifi_connected() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(), true);
  TEST_ASSERT_TRUE(f.wifi);
}

void test_wifi_disconnected() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(), false);
  TEST_ASSERT_FALSE(f.wifi);
}

// --- Health icon ------------------------------------------------------------

void test_health_ok_when_resting() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  auto f = a.frame(0, healthy(), true);
  TEST_ASSERT_TRUE(f.healthy);
}

void test_health_warn_on_fault_mode() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  Status s = healthy();
  s.mode = Mode::kFault;
  auto f = a.frame(0, s, true);
  TEST_ASSERT_FALSE(f.healthy);
}

void test_health_warn_on_fault_string() {
  EyeAnimator a(defaultCfg());
  a.begin(0);
  Status s = healthy();
  s.fault = "IMU init failed";
  auto f = a.frame(0, s, true);
  TEST_ASSERT_FALSE(f.healthy);
}

// --- IP display -------------------------------------------------------------

void test_show_ip_at_start() {
  EyeAnimator a(defaultCfg());
  a.begin(1000);
  auto f = a.frame(1000, healthy(), true);
  TEST_ASSERT_TRUE(f.show_ip);
}

void test_show_ip_ends_after_duration() {
  EyeAnimator a(defaultCfg());
  a.begin(1000);
  auto f = a.frame(6001, healthy(), true);
  TEST_ASSERT_FALSE(f.show_ip);
}

void test_show_ip_still_on_just_before_end() {
  EyeAnimator a(defaultCfg());
  a.begin(1000);
  auto f = a.frame(5999, healthy(), true);
  TEST_ASSERT_TRUE(f.show_ip);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_eye_starts_open);
  RUN_TEST(test_eye_stays_open_before_blink);
  RUN_TEST(test_eye_blinks_within_max_interval);
  RUN_TEST(test_blink_closes_then_opens);
  RUN_TEST(test_battery_full);
  RUN_TEST(test_battery_mid);
  RUN_TEST(test_battery_low);
  RUN_TEST(test_battery_critical);
  RUN_TEST(test_battery_at_boundary_full);
  RUN_TEST(test_battery_at_boundary_low);
  RUN_TEST(test_wifi_connected);
  RUN_TEST(test_wifi_disconnected);
  RUN_TEST(test_health_ok_when_resting);
  RUN_TEST(test_health_warn_on_fault_mode);
  RUN_TEST(test_health_warn_on_fault_string);
  RUN_TEST(test_show_ip_at_start);
  RUN_TEST(test_show_ip_ends_after_duration);
  RUN_TEST(test_show_ip_still_on_just_before_end);
  return UNITY_END();
}
