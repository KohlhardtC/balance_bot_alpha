// Bench test on the robot: slice 2's check 6 (docs/slices.md). TURNS THE MOTORS
// for 5 minutes: wheels off the floor, with Chris there. Run with
// pio test -e feather_ota -f test_bench_timing --without-testing
// Keep the page busy from the laptop while it runs, so WiFi is active. The wheels
// stay still after every start, so a crash can't loop them: start them with
// curl -X POST balancebot.local:8080/start, and curl balancebot.local:8080 gives
// the result.
#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <unity.h>

#include "ControlTask.h"
#include "Motors.h"
#include "RobotNetwork.h"
#include "WebUi.h"
#include "config.h"

namespace {

constexpr uint32_t kRunMs = 5 * 60 * 1000;
constexpr uint32_t kWorstAllowedUs = 5500;  // design, Budgets
constexpr float kAccel = 2.0f;              // m/s²: swings between ±0.3 m/s
constexpr int kSwingTicks = 60;             // ticks from one extreme to the other

AsyncWebServer resultServer(8080);
volatile bool started = false;
volatile bool running = false;
volatile bool finished = false;
volatile int tickCount = 0;
volatile uint32_t runWorstUs = 0;  // check 6 means while running, so not from boot
uint32_t lastRunTickUs = 0;
bool driversOk = false;

// Up to +0.3 m/s, then back and forth between ±0.3 m/s, so the step generator
// keeps changing speed and direction.
void onTick() {
  if (!running) return motors::drive(0, 0);
  const uint32_t now = micros();
  if (lastRunTickUs && now - lastRunTickUs > runWorstUs) runWorstUs = now - lastRunTickUs;
  lastRunTickUs = now;
  const int t = tickCount;
  tickCount = t + 1;
  const int swing = (t + kSwingTicks / 2) / kSwingTicks;
  motors::drive(swing % 2 == 0 ? kAccel : -kAccel, 0);
}

}  // namespace

void setUp() {}

// Runs after a failed assert too, so no test can leave the motors on.
void tearDown() {
  running = false;
  motors::enable(false);
}

void test_the_drivers_answered() { TEST_ASSERT_TRUE(driversOk); }

// Check 6.
void test_worst_tick_stays_under_5_5_ms_for_5_minutes() {
  motors::enable(true);
  running = true;
  delay(kRunMs);
  running = false;
  motors::enable(false);
  finished = true;
  TEST_ASSERT_LESS_THAN_UINT32(kWorstAllowedUs, runWorstUs);
}

void setup() {
  delay(5000);  // lets USB serial reconnect, and gives a moment to stand clear
  UNITY_BEGIN();
  driversOk = motors::begin();
  network::begin();
  webui::begin();
  resultServer.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
    String text = finished ? "finished" : running ? "running" : "not started";
    text += ", worst tick running " + String(runWorstUs) + " us";
    text += ", since boot " + String(controltask::worstPeriodUs()) + " us";
    text += ", failed tests " + String(Unity.TestFailures) + "\n";
    request->send(200, "text/plain", text);
  });
  resultServer.on("/start", HTTP_POST, [](AsyncWebServerRequest* request) {
    started = true;
    request->send(200, "text/plain", "started\n");
  });
  resultServer.begin();
  controltask::start(onTick);
  RUN_TEST(test_the_drivers_answered);
  while (!started) delay(10);
  // The wheels turn only if both drivers answered.
  if (driversOk) RUN_TEST(test_worst_tick_stays_under_5_5_ms_for_5_minutes);
  UNITY_END();
}

void loop() {}
