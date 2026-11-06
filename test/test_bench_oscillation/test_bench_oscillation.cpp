// Bench test: reproduces PID oscillation at the zero crossing.
// Hypothesis: rapid direction reversals at 200 Hz (every 5 ms tick) cause
// FastAccelStepper to freeze — each reversal restarts the deceleration ramp
// before it completes, so the stepper never generates steps.
//
// TURNS THE MOTORS: wheels off the floor, with Chris there.
// Install over WiFi with
//   pio test -e feather_ota -f test_bench_oscillation --without-testing
// Read results with  curl balancebot.local:8080
// Start the test with  curl -X POST balancebot.local:8080/start
#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <esp_system.h>
#include <unity.h>

#include "ControlTask.h"
#include "Motors.h"
#include "RobotNetwork.h"
#include "StatusBox.h"
#include "config.h"

namespace {

AsyncWebServer resultServer(8080);
volatile bool started = false;
volatile bool finished = false;

struct Sample {
  int32_t left_pos;
  int32_t right_pos;
  float wheel_speed;
};

constexpr int kMaxSamples = 600;  // 3 s at 200 Hz
Sample samples[kMaxSamples];
volatile int sampleCount = 0;

// Phase 0: backward ramp     (30 ticks, 150 ms)  accel = -0.4
// Phase 1: backward hold     (170 ticks, 850 ms) accel = 0
// Phase 2: ramp toward zero  (5 ticks, 25 ms)    accel = +2.0  → speed ≈ -0.01
// Phase 3: oscillate          (395 ticks, ~2 s)   accel flips ±4.0 every tick
//          speed bounces +0.01 / -0.01, reversing stepper direction every 5 ms
volatile int phase = 0;
volatile int ticksInPhase = 0;
volatile bool accelPositive = true;  // phase 3 toggle

void onTick() {
  int idx = sampleCount;
  if (idx >= kMaxSamples) {
    motors::drive(0, 0);
    return;
  }

  float accel = 0;
  switch (phase) {
    case 0:
      accel = -0.4f;
      if (++ticksInPhase >= 30) { phase = 1; ticksInPhase = 0; }
      break;
    case 1:
      accel = 0;
      if (++ticksInPhase >= 170) { phase = 2; ticksInPhase = 0; }
      break;
    case 2:
      accel = 2.0f;
      if (++ticksInPhase >= 5) { phase = 3; ticksInPhase = 0; accelPositive = true; }
      break;
    case 3:
      accel = accelPositive ? 4.0f : -4.0f;
      accelPositive = !accelPositive;
      ++ticksInPhase;
      break;
  }
  motors::drive(accel, 0);

  samples[idx] = {motors::leftPosition(), motors::rightPosition(),
                  motors::wheelSpeed()};
  sampleCount = idx + 1;
}

String resultText;

void buildResult() {
  int oscStart = 205;  // phase 3 starts at tick 205

  // Check for freeze: find the longest run of identical positions
  int maxRun = 0;
  int runStart = 0;
  int curRun = 1;
  int curStart = oscStart;
  for (int i = oscStart + 1; i < sampleCount; ++i) {
    if (samples[i].left_pos == samples[i - 1].left_pos) {
      ++curRun;
    } else {
      if (curRun > maxRun) { maxRun = curRun; runStart = curStart; }
      curRun = 1;
      curStart = i;
    }
  }
  if (curRun > maxRun) { maxRun = curRun; runStart = curStart; }

  int32_t oscStartLeft = samples[oscStart].left_pos;
  int32_t oscStartRight = samples[oscStart].right_pos;
  int32_t finalLeft = samples[sampleCount - 1].left_pos;
  int32_t finalRight = samples[sampleCount - 1].right_pos;

  // Count direction reversals in position data
  int reversals = 0;
  for (int i = oscStart + 2; i < sampleCount; ++i) {
    int32_t d1 = samples[i - 1].left_pos - samples[i - 2].left_pos;
    int32_t d2 = samples[i].left_pos - samples[i - 1].left_pos;
    if ((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) ++reversals;
  }

  resultText = "=== Zero-Crossing Oscillation Test ===\n";
  resultText += "Oscillation start pos: L=" + String(oscStartLeft) +
                " R=" + String(oscStartRight) + "\n";
  resultText += "Final pos: L=" + String(finalLeft) +
                " R=" + String(finalRight) + "\n";
  resultText += "Net position change: L=" + String(finalLeft - oscStartLeft) +
                " R=" + String(finalRight - oscStartRight) + "\n";
  resultText += "Position reversals during oscillation: " + String(reversals) + "\n";
  resultText += "Longest identical-position run: " + String(maxRun) +
                " ticks (" + String(maxRun * 5) + " ms) starting at sample " +
                String(runStart) + "\n";
  if (maxRun >= 50) {
    resultText += "FREEZE DETECTED — positions stuck for " +
                  String(maxRun * 5) + " ms!\n";
  } else {
    resultText += "No freeze (longest stall < 250 ms)\n";
  }

  // Dump samples: 10 before oscillation, then every sample during oscillation
  resultText += "\nsample,time_ms,left_pos,right_pos,wheel_speed\n";
  int count = sampleCount;
  int start = oscStart > 10 ? oscStart - 10 : 0;
  for (int i = start; i < count; ++i) {
    resultText += String(i) + "," + String(i * 5) + "," +
                  String(samples[i].left_pos) + "," +
                  String(samples[i].right_pos) + "," +
                  String(samples[i].wheel_speed, 4) + "\n";
  }
}

}  // namespace

void setUp() {}

void tearDown() {
  phase = 0;
  ticksInPhase = 0;
  motors::enable(false);
}

void test_oscillation_does_not_freeze() {
  motors::enable(true);
  phase = 0;
  ticksInPhase = 0;
  sampleCount = 0;
  accelPositive = true;

  while (sampleCount < kMaxSamples) delay(10);

  buildResult();

  // Fail if positions froze for more than 250 ms during oscillation
  int oscStart = 205;
  int maxRun = 0;
  int curRun = 1;
  for (int i = oscStart + 1; i < sampleCount; ++i) {
    if (samples[i].left_pos == samples[i - 1].left_pos) {
      ++curRun;
    } else {
      if (curRun > maxRun) maxRun = curRun;
      curRun = 1;
    }
  }
  if (curRun > maxRun) maxRun = curRun;

  if (maxRun >= 50) {
    char msg[80];
    snprintf(msg, sizeof msg,
             "Positions froze for %d ms during oscillation", maxRun * 5);
    TEST_FAIL_MESSAGE(msg);
  }
}

void setup() {
  delay(5000);
  UNITY_BEGIN();
  const bool ready = motors::begin();
  StatusBox::begin();
  network::begin();
  // Set mode to kResting so the network task polls ArduinoOTA
  Status s{};
  s.mode = Mode::kResting;
  StatusBox::put(s);
  resultServer.on("/", HTTP_GET, [ready](AsyncWebServerRequest* request) {
    String text;
    if (finished) {
      text = resultText;
    } else if (started) {
      text = "running...\n";
    } else {
      text = "waiting for /start\n";
    }
    text += ready ? "\ndrivers ok" : "\nDRIVERS FAILED";
    text += ", reset " + String(esp_reset_reason()) + "\n";
    request->send(200, "text/plain", text);
  });
  resultServer.on("/start", HTTP_POST, [](AsyncWebServerRequest* request) {
    started = true;
    request->send(200, "text/plain", "started\n");
  });
  resultServer.begin();
  controltask::start(onTick);
  while (!started) delay(10);
  if (ready) {
    RUN_TEST(test_oscillation_does_not_freeze);
  }
  finished = true;
  UNITY_END();
}

void loop() {}
