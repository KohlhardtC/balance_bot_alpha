// simple-balance-bot firmware, version 1 (docs/design.md).
// Slice 1: joins WiFi, serves a placeholder page and installs updates over
// WiFi, with the motor drivers held off.
#include <Arduino.h>

#include "RobotNetwork.h"
#include "WebUi.h"
#include "config.h"

void setup() {
  // Hold both drivers off first. Their enable pin is active low (docs/facts.md).
  pinMode(cfg::kPinDriverEnable, OUTPUT);
  digitalWrite(cfg::kPinDriverEnable, HIGH);

  Serial.begin(115200);
  Serial.printf("simple-balance-bot %s\n", cfg::kFirmwareVersion);

  network::begin();
  webui::begin();
}

// Empty on purpose: every task is started and pinned to a core explicitly
// (docs/design.md, Timing).
void loop() {}
