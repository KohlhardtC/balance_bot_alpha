#include <unity.h>

#include "Supervisor.h"

void setUp() {}
void tearDown() {}

static SupervisorConfig defaultCfg() {
  return {
      .tilt_cutoff = 25.0f,
      .upright_threshold = 3.0f,
      .upright_timeout_s = 3.0f,
      .speed_cap_timeout_s = 0.5f,
      .wheel_speed_limit = 0.6f,
      .drive_cmd_timeout_s = 0.5f,
      .battery_warning_v = 14.0f,
      .battery_stop_v = 13.2f,
      .battery_low_duration_s = 5.0f,
      .drive_speed = 0.3f,
      .drive_speed_ramp = 0.5f,
      .drive_abort_rate = 80.0f,
      .drive_turn_limit = 0.15f,
  };
}

static SupervisorInput rest(uint32_t events = 0) {
  return {.tilt = 0, .tilt_rate = 0, .battery_v = 16.0f, .wheel_speed = 0, .drive_speed = 0,
          .drive_turn = 0, .drive_age_s = 0, .events = events,
          .imu_fault = false, .dt = 0.005f};
}

static SupervisorInput balancing(float tilt = 1.0f) {
  auto in = rest();
  in.tilt = tilt;
  return in;
}

// Stand up and pass the self-test to enter balancing mode.
static void enterBalancing(Supervisor& s) {
  s.update(rest(kStandUp));
  s.update(rest(kSelfTestPassed));
}

// --- Resting ----------------------------------------------------------------

void test_starts_in_resting() {
  Supervisor s(defaultCfg());
  TEST_ASSERT_EQUAL(Mode::kResting, s.mode());
}

void test_stand_up_reports_resting_with_self_test() {
  Supervisor s(defaultCfg());
  auto d = s.update(rest(kStandUp));
  TEST_ASSERT_EQUAL(Mode::kResting, d.mode);
  TEST_ASSERT_TRUE(d.run_self_test);
}

void test_self_test_passed_confirms_balancing() {
  Supervisor s(defaultCfg());
  s.update(rest(kStandUp));
  auto d = s.update(rest(kSelfTestPassed));
  TEST_ASSERT_EQUAL(Mode::kBalancing, d.mode);
  TEST_ASSERT_FALSE(d.run_self_test);
}

void test_stand_up_blocked_by_low_battery() {
  Supervisor s(defaultCfg());
  auto in = rest(kStandUp);
  in.battery_v = 13.0f;
  auto d = s.update(in);
  TEST_ASSERT_EQUAL(Mode::kResting, d.mode);
}

void test_stand_up_ok_when_battery_unread() {
  Supervisor s(defaultCfg());
  auto in = rest(kStandUp);
  in.battery_v = 0;
  auto d = s.update(in);
  TEST_ASSERT_EQUAL(Mode::kResting, d.mode);
  TEST_ASSERT_TRUE(d.run_self_test);
}

// --- Balancing: normal operation --------------------------------------------

void test_stays_balancing_when_upright() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  auto d = s.update(balancing(1.0f));
  TEST_ASSERT_EQUAL(Mode::kBalancing, d.mode);
}

void test_self_test_failure_goes_to_fault() {
  Supervisor s(defaultCfg());
  s.update(rest(kStandUp));
  auto d = s.update(rest(kSelfTestFailed));
  TEST_ASSERT_EQUAL(Mode::kFault, d.mode);
}

void test_stop_button_goes_to_resting() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  auto in = balancing();
  in.events = kStop;
  auto d = s.update(in);
  TEST_ASSERT_EQUAL(Mode::kResting, d.mode);
  TEST_ASSERT_EQUAL(StopReason::kButton, d.stop_reason);
}

// --- Tilt cutoff ------------------------------------------------------------

void test_tilt_cutoff_stops() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  auto d = s.update(balancing(26.0f));
  TEST_ASSERT_EQUAL(Mode::kResting, d.mode);
  TEST_ASSERT_EQUAL(StopReason::kTiltCutoff, d.stop_reason);
}

void test_negative_tilt_cutoff_stops() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  auto d = s.update(balancing(-26.0f));
  TEST_ASSERT_EQUAL(Mode::kResting, d.mode);
  TEST_ASSERT_EQUAL(StopReason::kTiltCutoff, d.stop_reason);
}

// --- Upright timeout --------------------------------------------------------

void test_upright_timeout_stops() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  auto in = balancing(5.0f);
  in.dt = 1.0f;
  s.update(in);
  s.update(in);
  auto d = s.update(in);
  TEST_ASSERT_EQUAL(Mode::kResting, d.mode);
  TEST_ASSERT_EQUAL(StopReason::kUprightTimeout, d.stop_reason);
}

void test_upright_resets_timeout() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  auto leaning = balancing(5.0f);
  leaning.dt = 1.0f;
  s.update(leaning);
  s.update(leaning);
  s.update(balancing(1.0f));
  auto d = s.update(leaning);
  TEST_ASSERT_EQUAL(Mode::kBalancing, d.mode);
}

// --- Speed cap --------------------------------------------------------------

void test_speed_cap_while_not_upright_stops() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  auto in = balancing(5.0f);
  in.wheel_speed = 0.6f;
  in.dt = 0.3f;
  s.update(in);
  auto d = s.update(in);
  TEST_ASSERT_EQUAL(Mode::kResting, d.mode);
  TEST_ASSERT_EQUAL(StopReason::kSpeedCap, d.stop_reason);
}

void test_speed_cap_timer_resets_when_speed_drops() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  auto in = balancing(5.0f);
  in.wheel_speed = 0.6f;
  in.dt = 0.3f;
  s.update(in);
  in.wheel_speed = 0.3f;
  s.update(in);
  in.wheel_speed = 0.6f;
  auto d = s.update(in);
  TEST_ASSERT_EQUAL(Mode::kBalancing, d.mode);
}

// --- Battery low ------------------------------------------------------------

void test_battery_low_stops_after_duration() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  auto in = balancing(1.0f);
  in.battery_v = 13.0f;
  in.dt = 2.0f;
  s.update(in);
  s.update(in);
  auto d = s.update(in);
  TEST_ASSERT_EQUAL(Mode::kResting, d.mode);
  TEST_ASSERT_EQUAL(StopReason::kBatteryLow, d.stop_reason);
}

void test_battery_warning_flag() {
  Supervisor s(defaultCfg());
  auto in = rest();
  in.battery_v = 13.5f;
  auto d = s.update(in);
  TEST_ASSERT_TRUE(d.battery_warning);
}

// --- IMU fault --------------------------------------------------------------

void test_imu_fault_goes_to_fault() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  auto in = balancing();
  in.imu_fault = true;
  auto d = s.update(in);
  TEST_ASSERT_EQUAL(Mode::kFault, d.mode);
  TEST_ASSERT_EQUAL(StopReason::kImuFault, d.stop_reason);
}

// --- Watchdog ---------------------------------------------------------------

void test_watchdog_stop_goes_to_resting() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  auto in = balancing();
  in.events = kWatchdogStop;
  auto d = s.update(in);
  TEST_ASSERT_EQUAL(Mode::kResting, d.mode);
  TEST_ASSERT_EQUAL(StopReason::kWatchdog, d.stop_reason);
}

// --- Drive command timeout --------------------------------------------------

void test_drive_command_zeroed_when_stale() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  // Ramp up first
  auto in = balancing();
  in.drive_speed = 0.3f;
  in.drive_age_s = 0.1f;
  for (int i = 0; i < 200; ++i) s.update(in);
  // Now send a stale command — target becomes zero, ramp down one tick
  in.drive_age_s = 0.6f;
  auto d = s.update(in);
  TEST_ASSERT_TRUE(d.drive_speed < 0.3f);
}

void test_drive_command_ramps_when_fresh() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_speed = 0.3f;
  in.drive_age_s = 0.1f;
  // One tick: ramp = 0.5 m/s² * 0.005 s = 0.0025 m/s
  auto d = s.update(in);
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0025f, d.drive_speed);
}

// --- Re-stand-up ------------------------------------------------------------

void test_stop_reason_cleared_on_new_stand_up() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  auto in = balancing();
  in.events = kStop;
  auto d = s.update(in);
  TEST_ASSERT_EQUAL(StopReason::kButton, d.stop_reason);
  // Stand up again: reason should clear
  d = s.update(rest(kStandUp));
  TEST_ASSERT_EQUAL(StopReason::kNone, d.stop_reason);
}

// --- Update -----------------------------------------------------------------

void test_update_from_resting() {
  Supervisor s(defaultCfg());
  auto d = s.update(rest(kUpdateStarting));
  TEST_ASSERT_EQUAL(Mode::kUpdating, d.mode);
}

void test_update_rejected_while_balancing() {
  Supervisor s(defaultCfg());
  enterBalancing(s);
  auto in = balancing();
  in.events = kUpdateStarting;
  auto d = s.update(in);
  TEST_ASSERT_EQUAL(Mode::kBalancing, d.mode);
}

void test_update_failed_returns_to_resting() {
  Supervisor s(defaultCfg());
  s.update(rest(kUpdateStarting));
  TEST_ASSERT_EQUAL(Mode::kUpdating, s.mode());
  auto d = s.update(rest(kUpdateFailed));
  TEST_ASSERT_EQUAL(Mode::kResting, d.mode);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_starts_in_resting);
  RUN_TEST(test_stand_up_reports_resting_with_self_test);
  RUN_TEST(test_self_test_passed_confirms_balancing);
  RUN_TEST(test_stand_up_blocked_by_low_battery);
  RUN_TEST(test_stand_up_ok_when_battery_unread);
  RUN_TEST(test_stays_balancing_when_upright);
  RUN_TEST(test_self_test_failure_goes_to_fault);
  RUN_TEST(test_stop_button_goes_to_resting);
  RUN_TEST(test_tilt_cutoff_stops);
  RUN_TEST(test_negative_tilt_cutoff_stops);
  RUN_TEST(test_upright_timeout_stops);
  RUN_TEST(test_upright_resets_timeout);
  RUN_TEST(test_speed_cap_while_not_upright_stops);
  RUN_TEST(test_speed_cap_timer_resets_when_speed_drops);
  RUN_TEST(test_battery_low_stops_after_duration);
  RUN_TEST(test_battery_warning_flag);
  RUN_TEST(test_imu_fault_goes_to_fault);
  RUN_TEST(test_watchdog_stop_goes_to_resting);
  RUN_TEST(test_drive_command_zeroed_when_stale);
  RUN_TEST(test_drive_command_ramps_when_fresh);
  RUN_TEST(test_stop_reason_cleared_on_new_stand_up);
  RUN_TEST(test_update_from_resting);
  RUN_TEST(test_update_rejected_while_balancing);
  RUN_TEST(test_update_failed_returns_to_resting);
  return UNITY_END();
}
