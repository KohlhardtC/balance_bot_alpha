// simple-balance-bot firmware, version 1 (docs/design.md).
// Slice 2, change 1: sets up and self-tests the motor drivers with the
// motors off, joins WiFi, serves a placeholder page and installs updates.
#include <Arduino.h>

#include "Motors.h"
#include "RobotNetwork.h"
#include "WebUi.h"
#include "config.h"

void setup() {
  // Holds both drivers off first, then sets them up and self-tests them.
  const bool motorsOk = motors::begin();
  Serial.begin(115200);
  network::begin();
  webui::begin();

  // Printed after WiFi, seconds into boot: USB serial drops at a reset, and
  // anything printed before the monitor reconnects is lost.
  Serial.printf("simple-balance-bot %s\n", cfg::kFirmwareVersion);
  Serial.printf("Motor drivers' self-test: %s\n", motorsOk ? "passed" : "FAILED");
}

// Empty on purpose: every task is started and pinned to a core explicitly
// (docs/design.md, Timing).
void loop() {}
