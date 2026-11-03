// Laptop tests for Units: wheel travel to microsteps, at 8 microsteps for
// 100 mm wheels (docs/slices.md, slice 1, check 2).
#include <unity.h>

#include "Units.h"
#include "config.h"

void setUp() {}
void tearDown() {}

// One wheel turn rolls pi × 100 mm and takes 200 full steps × 8 microsteps.
void test_one_wheel_turn_is_1600_microsteps() {
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 1600.0f, units::toMicrosteps(units::kPi * 0.100f, 8, 0.100f));
}

// The design's 0.6 m/s speed cap: 0.6 × 1600 / (pi × 0.1) ≈ 3,055.8 microsteps/s,
// under the old firmware's tested 3,500 (docs/design.md, Parameters).
void test_speed_cap_in_microsteps_per_second() {
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 3055.8f, units::toMicrosteps(0.6f, 8, 0.100f));
}

void test_reverse_is_negative() {
  TEST_ASSERT_FLOAT_WITHIN(0.1f, -3055.8f, units::toMicrosteps(-0.6f, 8, 0.100f));
}

// The robot's own settings in config.h give the same answer as the literals above.
void test_config_matches_the_robot() {
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 3055.8f,
                           units::toMicrosteps(0.6f, cfg::kMicrosteps, cfg::kWheelDiameterM));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_one_wheel_turn_is_1600_microsteps);
  RUN_TEST(test_speed_cap_in_microsteps_per_second);
  RUN_TEST(test_reverse_is_negative);
  RUN_TEST(test_config_matches_the_robot);
  return UNITY_END();
}
