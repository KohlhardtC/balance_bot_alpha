// Laptop tests for DriverCheck: the self-test's pass and fail decisions
// (docs/slices.md, slice 2, check 2).
#include <unity.h>

#include "DriverCheck.h"

void setUp() {}
void tearDown() {}

// What a healthy driver read back in slice 0: 1,160 mA for 1,200 asked, and
// 8 microsteps moving MSCNT by 256 and back (docs/facts.md).
drivercheck::Readback healthy() {
  return {true, drivercheck::kTmc2209Version, drivercheck::kGconf, 8, true, 1160, {100, 356, 100}};
}

bool passes(const drivercheck::Readback& r) { return drivercheck::passed(r, 8, 1200); }

void test_a_healthy_driver_passes() { TEST_ASSERT_TRUE(passes(healthy())); }

void test_fails_when_the_step_counter_does_not_move() {
  auto r = healthy();
  r.stepCount[1] = r.stepCount[0];
  TEST_ASSERT_FALSE(passes(r));
}

void test_fails_when_the_step_counter_does_not_come_back() {
  auto r = healthy();
  r.stepCount[2] = r.stepCount[1];
  TEST_ASSERT_FALSE(passes(r));
}

void test_fails_when_the_driver_does_not_answer() {
  auto r = healthy();
  r.answered = false;
  TEST_ASSERT_FALSE(passes(r));
}

// I_scale_analog on (bit 0) means the trim pot sets the current, not UART.
void test_fails_when_the_trim_pot_sets_the_current() {
  auto r = healthy();
  r.gconf |= 1;
  TEST_ASSERT_FALSE(passes(r));
}

void test_fails_on_wrong_microsteps_or_current() {
  auto r = healthy();
  r.microsteps = 16;
  TEST_ASSERT_FALSE(passes(r));
  r = healthy();
  r.currentMa = 900;
  TEST_ASSERT_FALSE(passes(r));
  r.currentMa = 1300;  // within a tenth, so still counts as written
  TEST_ASSERT_TRUE(passes(r));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_a_healthy_driver_passes);
  RUN_TEST(test_fails_when_the_step_counter_does_not_move);
  RUN_TEST(test_fails_when_the_step_counter_does_not_come_back);
  RUN_TEST(test_fails_when_the_driver_does_not_answer);
  RUN_TEST(test_fails_when_the_trim_pot_sets_the_current);
  RUN_TEST(test_fails_on_wrong_microsteps_or_current);
  return UNITY_END();
}
