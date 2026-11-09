#include <unity.h>

#include "Messages.h"
#include "Supervisor.h"

void setUp() {}
void tearDown() {}

static SupervisorConfig driveCfg() {
  return {
      .tilt_cutoff = 25.0f,
      .upright_threshold = 3.0f,
      .upright_timeout_s = 3.0f,
      .speed_cap_timeout_s = 1.0f,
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

static SupervisorInput balancing(float tilt = 1.0f) {
  return {.tilt = tilt, .tilt_rate = 0, .battery_v = 16.0f, .wheel_speed = 0, .drive_speed = 0,
          .drive_turn = 0, .drive_age_s = 0, .events = 0,
          .imu_fault = false, .dt = 0.005f};
}

static void enterBalancing(Supervisor& s) {
  auto in = balancing();
  in.events = kStandUp;
  s.update(in);
  in.events = kSelfTestPassed;
  s.update(in);
}

// --- Ramp rate ---------------------------------------------------------------

void test_ramp_rate_one_tick() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_speed = 0.3f;
  in.drive_age_s = 0.0f;
  auto d = s.update(in);
  // 0.5 m/s² * 0.005 s = 0.0025 m/s
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0025f, d.drive_speed);
}

void test_ramp_reaches_limit() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_speed = 1.0f;  // positive → targets +drive_balance_offset
  in.drive_age_s = 0.0f;
  Decision d;
  for (int i = 0; i < 1000; ++i) d = s.update(in);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.3f, d.drive_speed);
}

void test_ramp_reverse() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_speed = -0.3f;
  in.drive_age_s = 0.0f;
  Decision d;
  for (int i = 0; i < 1000; ++i) d = s.update(in);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, -0.3f, d.drive_speed);
}

// --- Speed limit -------------------------------------------------------------

void test_speed_clamped_to_limit() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_speed = 0.5f;
  in.drive_age_s = 0.0f;
  Decision d;
  for (int i = 0; i < 2000; ++i) d = s.update(in);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.3f, d.drive_speed);
}

void test_negative_speed_clamped_to_limit() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_speed = -0.5f;
  in.drive_age_s = 0.0f;
  Decision d;
  for (int i = 0; i < 2000; ++i) d = s.update(in);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, -0.3f, d.drive_speed);
}

// --- Turn limit --------------------------------------------------------------

void test_turn_clamped_to_limit() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_turn = 0.5f;
  in.drive_age_s = 0.0f;
  Decision d;
  for (int i = 0; i < 2000; ++i) d = s.update(in);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.15f, d.drive_turn);
}

void test_negative_turn_clamped_to_limit() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_turn = -0.5f;
  in.drive_age_s = 0.0f;
  Decision d;
  for (int i = 0; i < 2000; ++i) d = s.update(in);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, -0.15f, d.drive_turn);
}

// --- Stale command ramps down ------------------------------------------------

void test_stale_command_ramps_to_zero() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_speed = 0.3f;
  in.drive_age_s = 0.0f;
  for (int i = 0; i < 1000; ++i) s.update(in);

  in.drive_speed = 0.3f;
  in.drive_age_s = 0.6f;  // stale
  Decision d;
  for (int i = 0; i < 1000; ++i) d = s.update(in);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, d.drive_speed);
}

// --- Driving flag ------------------------------------------------------------

void test_driving_true_while_ramped_offset_nonzero() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_speed = 0.3f;
  in.drive_age_s = 0.0f;
  auto d = s.update(in);
  TEST_ASSERT_TRUE(d.driving);
}

void test_driving_false_when_stopped() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  auto d = s.update(in);
  TEST_ASSERT_FALSE(d.driving);
}

void test_driving_true_while_turning() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_turn = 0.1f;
  in.drive_age_s = 0.0f;
  auto d = s.update(in);
  TEST_ASSERT_TRUE(d.driving);
}

// --- Stop not lost among drive commands --------------------------------------

void test_stop_not_lost_with_active_drive() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_speed = 0.3f;
  in.drive_age_s = 0.0f;
  s.update(in);
  in.events = kStop;
  auto d = s.update(in);
  TEST_ASSERT_EQUAL(Mode::kResting, d.mode);
  TEST_ASSERT_EQUAL(StopReason::kButton, d.stop_reason);
}

void test_stand_up_not_lost_among_drive_commands() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_speed = 0.3f;
  in.drive_age_s = 0.0f;
  in.events = kStop;
  s.update(in);
  // Now resting; send stand-up with a drive command still present
  auto rest = balancing();
  rest.drive_speed = 0.3f;
  rest.drive_age_s = 0.0f;
  rest.events = kStandUp;
  auto d = s.update(rest);
  TEST_ASSERT_TRUE(d.run_self_test);
}

// --- Drive command parsing ---------------------------------------------------

void test_parse_drive_command() {
  const char* json = R"({"cmd":"drive","speed":0.25,"turn":0.1})";
  Messages::Command cmd = Messages::parseCommand(json, strlen(json));
  TEST_ASSERT_EQUAL(Messages::Command::kDrive, cmd.type);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.25f, cmd.drive.speed);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.1f, cmd.drive.turn);
}

void test_parse_drive_zero() {
  const char* json = R"({"cmd":"drive","speed":0,"turn":0})";
  Messages::Command cmd = Messages::parseCommand(json, strlen(json));
  TEST_ASSERT_EQUAL(Messages::Command::kDrive, cmd.type);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, cmd.drive.speed);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, cmd.drive.turn);
}

// --- Ramp resets on stop -----------------------------------------------------

void test_ramp_resets_after_stop() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_speed = 0.3f;
  in.drive_age_s = 0.0f;
  for (int i = 0; i < 200; ++i) s.update(in);

  in.events = kStop;
  s.update(in);

  // Re-enter balancing
  auto rest = balancing();
  rest.events = kStandUp;
  s.update(rest);
  rest.events = kSelfTestPassed;
  s.update(rest);

  // First drive tick should start from zero
  in.events = 0;
  auto d = s.update(in);
  // 0.5 m/s² * 0.005 s = 0.0025 m/s
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0025f, d.drive_speed);
}

// --- Drive abort on tilt-rate spike ------------------------------------------

void test_drive_abort_on_tilt_rate_spike() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_speed = 0.3f;
  in.drive_age_s = 0.0f;
  for (int i = 0; i < 200; ++i) s.update(in);
  // Now driving at full speed; hit a tilt-rate spike
  in.tilt_rate = 90.0f;
  auto d = s.update(in);
  // The abort should zero the drive immediately (ramp toward zero)
  TEST_ASSERT_TRUE(d.drive_speed < 0.3f);
}

void test_drive_abort_hold_blocks_new_commands() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_speed = 0.3f;
  in.drive_age_s = 0.0f;
  for (int i = 0; i < 200; ++i) s.update(in);
  // Trigger abort
  in.tilt_rate = 90.0f;
  s.update(in);
  // During the hold, new drive commands don't take effect
  in.tilt_rate = 0;
  in.drive_speed = 0.3f;
  in.drive_age_s = 0.0f;
  auto d = s.update(in);
  // Still ramping toward zero, not toward 0.3
  TEST_ASSERT_TRUE(d.drive_speed < 0.3f);
}

void test_drive_abort_resumes_after_hold() {
  Supervisor s(driveCfg());
  enterBalancing(s);
  auto in = balancing();
  in.drive_speed = 0.3f;
  in.drive_age_s = 0.0f;
  for (int i = 0; i < 200; ++i) s.update(in);
  // Trigger abort
  in.tilt_rate = 90.0f;
  s.update(in);
  // Wait out the hold (0.5 s / 0.005 s = 100 ticks)
  in.tilt_rate = 0;
  for (int i = 0; i < 101; ++i) s.update(in);
  // Now new commands should take effect again: ramp toward 0.3
  Decision d;
  for (int i = 0; i < 200; ++i) d = s.update(in);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.3f, d.drive_speed);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_ramp_rate_one_tick);
  RUN_TEST(test_ramp_reaches_limit);
  RUN_TEST(test_ramp_reverse);
  RUN_TEST(test_speed_clamped_to_limit);
  RUN_TEST(test_negative_speed_clamped_to_limit);
  RUN_TEST(test_turn_clamped_to_limit);
  RUN_TEST(test_negative_turn_clamped_to_limit);
  RUN_TEST(test_stale_command_ramps_to_zero);
  RUN_TEST(test_driving_true_while_ramped_offset_nonzero);
  RUN_TEST(test_driving_false_when_stopped);
  RUN_TEST(test_driving_true_while_turning);
  RUN_TEST(test_stop_not_lost_with_active_drive);
  RUN_TEST(test_stand_up_not_lost_among_drive_commands);
  RUN_TEST(test_parse_drive_command);
  RUN_TEST(test_parse_drive_zero);
  RUN_TEST(test_ramp_resets_after_stop);
  RUN_TEST(test_drive_abort_on_tilt_rate_spike);
  RUN_TEST(test_drive_abort_hold_blocks_new_commands);
  RUN_TEST(test_drive_abort_resumes_after_hold);
  return UNITY_END();
}
