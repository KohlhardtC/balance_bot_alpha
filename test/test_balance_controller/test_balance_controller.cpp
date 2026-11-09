#include <unity.h>

#include <cmath>

#include "BalanceController.h"

void setUp() {}
void tearDown() {}

static constexpr float kRate = 200.0f;
static constexpr float kTiltLimit = 5.0f;
static constexpr float kAccelLimit = 4.0f;
static constexpr float kComHeight = 0.20f;

// --- Tilt loop signs --------------------------------------------------------

void test_forward_lean_produces_forward_accel() {
  BalanceController bc(kRate, kTiltLimit, kAccelLimit, kComHeight);
  Gains g{1.0f, 0, 0, 0};
  bc.setGains(g);
  Tilt t{5.0f, 0};
  float accel = bc.update(t, 0, Drive{});
  TEST_ASSERT_TRUE(accel > 0);
}

void test_backward_lean_produces_backward_accel() {
  BalanceController bc(kRate, kTiltLimit, kAccelLimit, kComHeight);
  Gains g{1.0f, 0, 0, 0};
  bc.setGains(g);
  Tilt t{-5.0f, 0};
  float accel = bc.update(t, 0, Drive{});
  TEST_ASSERT_TRUE(accel < 0);
}

void test_tilt_rate_contributes_to_accel() {
  BalanceController bc(kRate, kTiltLimit, kAccelLimit, kComHeight);
  Gains g{0, 0.01f, 0, 0};
  bc.setGains(g);
  Tilt t{0, 100.0f};
  float accel = bc.update(t, 0, Drive{});
  TEST_ASSERT_TRUE(accel > 0);
}

// --- Accel limit ------------------------------------------------------------

void test_accel_clamped_to_limit() {
  BalanceController bc(kRate, kTiltLimit, kAccelLimit, kComHeight);
  Gains g{10.0f, 0, 0, 0};
  bc.setGains(g);
  Tilt t{20.0f, 0};
  float accel = bc.update(t, 0, Drive{});
  TEST_ASSERT_FLOAT_WITHIN(0.001f, kAccelLimit, accel);
}

void test_negative_accel_clamped() {
  BalanceController bc(kRate, kTiltLimit, kAccelLimit, kComHeight);
  Gains g{10.0f, 0, 0, 0};
  bc.setGains(g);
  Tilt t{-20.0f, 0};
  float accel = bc.update(t, 0, Drive{});
  TEST_ASSERT_FLOAT_WITHIN(0.001f, -kAccelLimit, accel);
}

// --- Speed loop -------------------------------------------------------------

void test_speed_loop_sets_target_tilt() {
  BalanceController bc(kRate, kTiltLimit, kAccelLimit, kComHeight);
  Gains g{1.0f, 0, 2.0f, 0};
  bc.setGains(g);
  Drive d{0.3f, 0};  // 0.3 m/s speed target
  Tilt t{0, 0};
  float accel = bc.update(t, 0, d);
  // body_speed = 0, speed_error = 0.3 - 0 = 0.3
  // target_tilt = 2*0.3 = 0.6, tilt_error = 0 - 0.6 = -0.6, accel = -0.6
  TEST_ASSERT_TRUE(accel < -0.1f);
}

void test_target_tilt_clamped_to_limit() {
  BalanceController bc(kRate, kTiltLimit, kAccelLimit, kComHeight);
  Gains g{1.0f, 0, 100.0f, 0};
  bc.setGains(g);
  // Large speed target saturates the speed loop's tilt clamp.
  Drive d{5.0f, 0};  // 5.0 m/s speed target (way above actual)
  Tilt t{0, 0};
  bc.update(t, 0, d);  // first tick builds a tiny integral
  float accel2 = bc.update(t, 0, d);
  // speed_error = 5.0, target_tilt = 100*5.0 clamped to 5.0
  // tilt_error = 0 - 5 = -5, accel = -5 clamped to -4
  TEST_ASSERT_FLOAT_WITHIN(0.01f, -kAccelLimit, accel2);
}

// --- Anti-windup ------------------------------------------------------------

void test_speed_integral_anti_windup() {
  BalanceController bc(kRate, kTiltLimit, kAccelLimit, kComHeight);
  Gains g{1.0f, 0, 0, 1.0f};
  bc.setGains(g);
  // Give a constant wheel speed to build up integral (speed_error = -wheel_speed)
  Drive d{0, 0};
  Tilt t{0, 0};
  for (int i = 0; i < 10000; ++i) bc.update(t, 5.0f, d);
  // Integral saturated from speed_error = -5; target_tilt → -5, tilt_error = +5
  float accel = bc.update(t, 5.0f, d);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, kAccelLimit, accel);
}

// --- Tilt offset ------------------------------------------------------------

void test_tilt_offset_shifts_balance_target() {
  BalanceController bc(kRate, kTiltLimit, kAccelLimit, kComHeight);
  Gains g{1.0f, 0, 0, 0, 0.5f};
  bc.setGains(g);
  // At tilt=0.5 with offset=0.5, the error is 0.5 - 0.5 = 0, so accel ~ 0
  Tilt t{0.5f, 0};
  float accel = bc.update(t, 0, Drive{});
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0, accel);
}

void test_zero_tilt_with_offset_produces_correction() {
  BalanceController bc(kRate, kTiltLimit, kAccelLimit, kComHeight);
  Gains g{1.0f, 0, 0, 0, 0.5f};
  bc.setGains(g);
  // At tilt=0 with offset=0.5, error is 0 - 0.5 = -0.5, accel = -0.5
  Tilt t{0, 0};
  float accel = bc.update(t, 0, Drive{});
  TEST_ASSERT_FLOAT_WITHIN(0.01f, -0.5f, accel);
}

// --- Reset ------------------------------------------------------------------

void test_reset_clears_integral() {
  BalanceController bc(kRate, kTiltLimit, kAccelLimit, kComHeight);
  Gains g{0, 0, 0, 1.0f};
  bc.setGains(g);
  Drive d{1.0f, 0};
  Tilt t{0, 0};
  for (int i = 0; i < 100; ++i) bc.update(t, 0, d);
  bc.reset();
  d.speed = 0;
  float accel = bc.update(t, 0, d);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0, accel);
}

// --- Body speed feedback -----------------------------------------------------

void test_body_speed_from_tilt_rate() {
  BalanceController bc(kRate, kTiltLimit, kAccelLimit, kComHeight);
  Gains g{1.0f, 0, 2.0f, 0};
  bc.setGains(g);
  // Forward tilt rate increases effective speed, so the speed loop leans back less.
  Tilt still{0, 0};
  Tilt pitching{0, 100.0f};  // 100 deg/s forward
  float accel_still = bc.update(still, 0, Drive{});
  BalanceController bc2(kRate, kTiltLimit, kAccelLimit, kComHeight);
  bc2.setGains(g);
  float accel_pitching = bc2.update(pitching, 0, Drive{});
  // Pitching forward reads as positive body speed; the speed loop produces a
  // more positive (lean-back) target tilt, so the tilt error is more positive
  // and accel is more positive (forward, to catch the fall less aggressively).
  TEST_ASSERT_TRUE(accel_pitching > accel_still);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_forward_lean_produces_forward_accel);
  RUN_TEST(test_backward_lean_produces_backward_accel);
  RUN_TEST(test_tilt_rate_contributes_to_accel);
  RUN_TEST(test_accel_clamped_to_limit);
  RUN_TEST(test_negative_accel_clamped);
  RUN_TEST(test_speed_loop_sets_target_tilt);
  RUN_TEST(test_target_tilt_clamped_to_limit);
  RUN_TEST(test_speed_integral_anti_windup);
  RUN_TEST(test_tilt_offset_shifts_balance_target);
  RUN_TEST(test_zero_tilt_with_offset_produces_correction);
  RUN_TEST(test_reset_clears_integral);
  RUN_TEST(test_body_speed_from_tilt_rate);
  return UNITY_END();
}
