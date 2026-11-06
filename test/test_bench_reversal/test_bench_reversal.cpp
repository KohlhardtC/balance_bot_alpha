// Bench test: reproduces the direction-reversal freeze seen in slice 5 tuning.
// Hypothesis: FastAccelStepper stops generating steps when setSpeedInMilliHz()
// + runForward() is called at 200 Hz while decelerating from runBackward().
//
// TURNS THE MOTORS: wheels off the floor, with Chris there.
// Install over WiFi with
//   pio test -e feather_ota -f test_bench_reversal --without-testing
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

// Control-task callback state
volatile int phase = 0;         // 0 = backward ramp, 1 = backward hold, 2 = forward ramp
volatile int ticksInPhase = 0;

void onTick() {
  int idx = sampleCount;
  if (idx >= kMaxSamples) {
    motors::drive(0, 0);
    return;
  }

  float accel = 0;
  switch (phase) {
    case 0:  // ramp backward to ~0.06 m/s (accel -0.4 for 30 ticks = 150 ms)
      accel = -0.4f;
      if (++ticksInPhase >= 30) { phase = 1; ticksInPhase = 0; }
      break;
    case 1:  // hold backward for 170 ticks (850 ms) — total 1 s backward
      accel = 0;
      if (++ticksInPhase >= 170) { phase = 2; ticksInPhase = 0; }
      break;
    case 2:  // full forward accel, like the tilt loop reacting to a lean
      accel = 4.0f;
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
  int reversalSample = 200;  // phase 2 starts at tick 200

  int32_t preLeft = samples[reversalSample - 1].left_pos;
  int32_t preRight = samples[reversalSample - 1].right_pos;

  // Find when positions advance past pre-reversal
  int firstMoveSample = -1;
  for (int i = reversalSample; i < sampleCount; ++i) {
    if (samples[i].left_pos > preLeft + 10) {
      firstMoveSample = i;
      break;
    }
  }

  int32_t finalLeft = samples[sampleCount - 1].left_pos;
  int32_t finalRight = samples[sampleCount - 1].right_pos;

  resultText = "=== Direction Reversal Test ===\n";
  resultText += "Pre-reversal pos: L=" + String(preLeft) +
                " R=" + String(preRight) + "\n";
  resultText += "Final pos: L=" + String(finalLeft) +
                " R=" + String(finalRight) + "\n";
  resultText += "Net forward after reversal: L=" +
                String(finalLeft - preLeft) +
                " R=" + String(finalRight - preRight) + "\n";
  if (firstMoveSample >= 0) {
    int delayMs = (firstMoveSample - reversalSample) * 5;
    resultText += "Positions moved forward after " + String(delayMs) + " ms\n";
  } else {
    resultText += "POSITIONS NEVER MOVED FORWARD — freeze confirmed!\n";
  }

  // Dump samples around the reversal (20 before, 80 after)
  resultText += "\nsample,time_ms,left_pos,right_pos,wheel_speed\n";
  int count = sampleCount;
  int start = reversalSample > 20 ? reversalSample - 20 : 0;
  int end = (reversalSample + 80 < count) ? reversalSample + 80 : count;
  for (int i = start; i < end; ++i) {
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

void test_direction_reversal_generates_steps() {
  motors::enable(true);
  phase = 0;
  ticksInPhase = 0;
  sampleCount = 0;

  // Wait until all 600 samples are collected (3 s)
  while (sampleCount < kMaxSamples) delay(10);

  buildResult();

  int reversalSample = 200;
  int32_t preLeft = samples[reversalSample - 1].left_pos;
  int32_t finalLeft = samples[sampleCount - 1].left_pos;
  bool moved = (finalLeft - preLeft) > 100;

  if (!moved) {
    TEST_FAIL_MESSAGE("Positions did not advance after direction reversal — "
                      "freeze reproduced");
  }
  // If they moved, how long was the gap?
  int firstMoveSample = -1;
  for (int i = reversalSample; i < sampleCount; ++i) {
    if (samples[i].left_pos > preLeft + 10) {
      firstMoveSample = i;
      break;
    }
  }
  if (firstMoveSample >= 0) {
    int delayMs = (firstMoveSample - reversalSample) * 5;
    if (delayMs > 200) {
      char msg[80];
      snprintf(msg, sizeof msg,
               "Moved but took %d ms (expected < 200 ms)", delayMs);
      TEST_FAIL_MESSAGE(msg);
    }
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
    RUN_TEST(test_direction_reversal_generates_steps);
  }
  finished = true;
  UNITY_END();
}

void loop() {}
