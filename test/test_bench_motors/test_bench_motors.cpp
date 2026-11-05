// Bench tests on the robot: slice 2's checks 1 to 5 (docs/slices.md). They TURN
// THE MOTORS: wheels off the floor, with Chris there. Install over WiFi with
// pio test -e feather_ota -f test_bench_motors --without-testing
// The wheels stay still after every start, so a crash can't loop them. Read the
// page with curl balancebot.local:8080, which gives the last reset's reason
// (esp_reset_reason_t) and the pack's voltage, and start the wheels with
// curl -X POST balancebot.local:8080/start
#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <esp_system.h>
#include <unity.h>

#include "ControlTask.h"
#include "Motors.h"
#include "RobotNetwork.h"
#include "WebUi.h"
#include "config.h"

namespace {

// What the control task does each tick, set from the test.
volatile float accel = 0;      // m/s²
volatile int ticksLeft = 0;    // accel applies for this many ticks
volatile bool holdUp = false;  // stall the task once, for the watchdog
volatile uint32_t heldAtUs = 0;

AsyncWebServer resultServer(8080);
volatile bool started = false;
volatile bool finished = false;
volatile uint32_t stoppedAfterUs = 0;  // check 5's result

void onTick() {
  if (holdUp) {
    holdUp = false;
    heldAtUs = micros();
    vTaskDelay(pdMS_TO_TICKS(200));  // four times the watchdog's limit
    return;
  }
  const bool ramping = ticksLeft > 0;
  if (ramping) ticksLeft = ticksLeft - 1;
  motors::drive(ramping ? accel : 0, 0);
}

// Changes the speed by accel for this many ticks, and returns when done.
void ramp(float mps2, int ticks) {
  accel = mps2;
  ticksLeft = ticks;
  while (ticksLeft > 0) delay(1);
}

// Ticks to reach a speed at an acceleration.
int ticksFor(float mps, float mps2) {
  return lroundf(mps / (mps2 * cfg::kControlPeriodUs * 1e-6f));
}

// The pack's voltage, from the divider on GPIO 8 (6 × the pin, docs/facts.md).
// Not corrected: slice 3 sets the scale from a meter. Averages 16 reads, since
// the page reads it only now and then.
float packVolts() {
  uint32_t millivolts = 0;
  for (int i = 0; i < 16; ++i) millivolts += analogReadMilliVolts(8);
  return millivolts * 6 / 16 / 1000.0f;
}

}  // namespace

void setUp() {}

// Runs after a failed assert too, so no test can leave the motors on.
void tearDown() {
  ticksLeft = 0;
  motors::enable(false);
}

// Checks 1 and 2: begin() in setup() has already run the self-test once.
void test_the_drivers_hold_their_settings() { TEST_ASSERT_TRUE(motors::selfTest()); }

// Check 4, by eye: both wheels must turn the way the robot would drive
// forward. If one doesn't, fix kDirHighIsForward.
void test_positive_speed_turns_both_wheels_forward() {
  TEST_MESSAGE("WATCH: both wheels should turn FORWARD for 3 s");
  motors::enable(true);
  const int ticks = ticksFor(0.1f, 1.0f);
  ramp(1.0f, ticks);
  delay(3000);
  ramp(-1.0f, ticks);
}

// Check 3: 10 trips out and back at the limits. Chalk both wheels first; they
// must end on their marks, or steps were skipped. Runs first, since every other
// test moves the wheels, and holds them still for 15 s to look at the marks.
void test_ten_ramps_each_way_return_to_the_chalk_mark() {
  TEST_MESSAGE("WATCH: both wheels should end on their chalk marks");
  motors::enable(true);
  const int ticks = ticksFor(cfg::kWheelSpeedLimitMps, cfg::kAccelLimitMps2);
  for (int i = 0; i < 10; ++i) {
    for (float direction : {1.0f, -1.0f}) {
      ramp(direction * cfg::kAccelLimitMps2, ticks);
      ramp(-direction * cfg::kAccelLimitMps2, ticks);
      delay(200);
    }
  }
  TEST_MESSAGE("LOOK NOW: the wheels hold still for 15 s");
  delay(15000);
}

// Check 5. Last, since the motors stay stopped afterwards.
void test_the_watchdog_stops_the_motors_within_60_ms() {
  motors::enable(true);
  ramp(1.0f, ticksFor(0.2f, 1.0f));
  TEST_ASSERT_TRUE(motors::wheelSpeed() > 0);
  holdUp = true;
  while (motors::wheelSpeed() != 0 && !(heldAtUs && micros() - heldAtUs > 150000)) delay(1);
  stoppedAfterUs = micros() - heldAtUs;
  char result[48];
  snprintf(result, sizeof result, "stopped after %lu us", (unsigned long)stoppedAfterUs);
  TEST_MESSAGE(result);
  TEST_ASSERT_LESS_THAN_UINT32(60000, stoppedAfterUs);
}

void setup() {
  delay(5000);  // lets USB serial reconnect, and gives a moment to stand clear
  UNITY_BEGIN();
  const bool ready = motors::begin();
  network::begin();  // WiFi shares core 0 with StepperTask, so test the steps with it up
  webui::begin();
  resultServer.on("/", HTTP_GET, [ready](AsyncWebServerRequest* request) {
    String text = finished  ? "finished"
                  : started ? String("running ") + Unity.CurrentTestName
                            : "waiting for start";
    text += ", last reset " + String(esp_reset_reason());
    text += ", pack " + String(packVolts(), 2) + " V";
    text += ready ? ", drivers ok" : ", DRIVERS FAILED";
    text += ", failed tests " + String(Unity.TestFailures);
    text += ", stopped after " + String(stoppedAfterUs) + " us\n";
    request->send(200, "text/plain", text);
  });
  resultServer.on("/start", HTTP_POST, [](AsyncWebServerRequest* request) {
    started = true;
    request->send(200, "text/plain", "started\n");
  });
  resultServer.begin();
  controltask::start(onTick);
  RUN_TEST(test_the_drivers_hold_their_settings);
  while (!started) delay(10);
  if (ready) {  // the wheels turn only if both drivers answered
    RUN_TEST(test_ten_ramps_each_way_return_to_the_chalk_mark);
    RUN_TEST(test_positive_speed_turns_both_wheels_forward);
    RUN_TEST(test_the_watchdog_stops_the_motors_within_60_ms);
  }
  finished = true;
  UNITY_END();
}

void loop() {}
