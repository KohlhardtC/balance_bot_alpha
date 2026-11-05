// Bench test on the robot: slice 2.5's check 5 (docs/slices.md). NEVER ENABLES
// THE MOTORS, so it can't turn them. Run with
// pio test -e feather_ota -f test_bench_log --without-testing
// then curl balancebot.local/log for the stops and the result. It holds up the
// control task twice, and each stall must log exactly one watchdog stop.
#include <Arduino.h>
#include <unity.h>

#include "ControlTask.h"
#include "Motors.h"
#include "RobotLog.h"
#include "RobotNetwork.h"
#include "WebUi.h"

namespace {

volatile bool holdUp = false;

void onTick() {
  if (!holdUp) return;
  holdUp = false;
  vTaskDelay(pdMS_TO_TICKS(200));  // four times the watchdog's limit
}

void stallOnce() {
  robotlog::print("Holding up the control task");
  holdUp = true;
  delay(1000);
}

int stopsInLog() {
  const String text = robotlog::text();
  int count = 0;
  for (int at = text.indexOf("Watchdog stop"); at >= 0; at = text.indexOf("Watchdog stop", at + 1)) {
    count++;
  }
  return count;
}

}  // namespace

void setUp() {}
void tearDown() {}

// Check 5.
void test_each_stall_logs_one_watchdog_stop() {
  TEST_ASSERT_EQUAL(0, stopsInLog());
  stallOnce();
  TEST_ASSERT_EQUAL(1, stopsInLog());
  stallOnce();
  TEST_ASSERT_EQUAL(2, stopsInLog());
}

void setup() {
  delay(5000);  // lets USB serial reconnect
  UNITY_BEGIN();
  motors::begin();  // holds the drivers off; nothing here enables them
  network::begin();
  webui::begin();
  controltask::start(onTick);
  RUN_TEST(test_each_stall_logs_one_watchdog_stop);
  robotlog::print("Check 5: failed tests %d", (int)Unity.TestFailures);
  UNITY_END();
}

void loop() {}
