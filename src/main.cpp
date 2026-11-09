// simple-balance-bot firmware, version 1 (docs/design.md).
// Sets up the motor drivers and IMU, joins WiFi, serves the live status page,
// installs updates over WiFi, and runs the control task.
// Left out of `pio test -e feather`, whose tests have their own setup().
#ifndef PIO_UNIT_TESTING

#include <Arduino.h>
#include <esp_system.h>

#include "ControlTask.h"
#include "DriveBox.h"
#include "Events.h"
#include "EyeDisplay.h"
#include "GainsBox.h"
#include "Imu.h"
#include "Motors.h"
#include "Recorder.h"
#include "RobotLog.h"
#include "RobotNetwork.h"
#include "StatusBox.h"
#include "WebUi.h"
#include "config.h"

namespace {

const char* resetReasonName(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON:
      return "power-on";
    case ESP_RST_SW:
      return "software restart";
    case ESP_RST_PANIC:
      return "crash";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:
      return "system watchdog";
    case ESP_RST_BROWNOUT:
      return "brownout";
    default:
      return "other";
  }
}

}  // namespace

void setup() {
  // Holds both drivers off first, then sets them up and self-tests them.
  const uint32_t motorsStartMs = millis();
  const bool motorsOk = motors::begin();
  const uint32_t motorsMs = millis() - motorsStartMs;
  robotlog::print("simple-balance-bot %s", cfg::kFirmwareVersion);
  const esp_reset_reason_t reason = esp_reset_reason();
  robotlog::print("Last reset: %s (%d)", resetReasonName(reason), (int)reason);
  robotlog::print("Motor drivers' self-test: %s, setup took %lu ms", motorsOk ? "passed" : "FAILED",
                  (unsigned long)motorsMs);
  const bool imuOk = imu::begin();
  robotlog::print("IMU: %s", imuOk ? "ready" : "FAILED");
  const char* fault = nullptr;
  if (!motorsOk && !imuOk)
    fault = "Motors and IMU failed";
  else if (!motorsOk)
    fault = "Motor driver self-test failed";
  else if (!imuOk)
    fault = "IMU init failed";

  Recorder::begin();
  StatusBox::begin();
  Events::begin();
  DriveBox::begin();
  GainsBox::begin();
  GainsBox::put({cfg::kTiltKp, cfg::kTiltKd, cfg::kSpeedKp, cfg::kSpeedKi, 0});
  if (fault) {
    robotlog::print("FAULT: %s — control task will not start", fault);
    StatusBox::put({0, 0, 0, 0, 0, 0, 0, 0, 0, fault, Mode::kFault, StopReason::kNone, false, false, 0});
  }
  network::begin();
  webui::begin();
  eyedisplay::begin(network::ipAddress());

  if (!fault) {
    controltask::start();
  }
  vTaskDelete(nullptr);
}

// Never runs, since setup() ends the task that would call it; the Arduino
// core needs it to link.
void loop() {}

#endif  // PIO_UNIT_TESTING
