// simple-balance-bot firmware, version 1 (docs/design.md).
// Slice 2.5: sets up and self-tests the motor drivers with the motors off, joins
// WiFi, serves a placeholder page and the log, installs updates and runs the
// control task.
// Left out of `pio test -e feather`, whose tests have their own setup().
#ifndef PIO_UNIT_TESTING

#include <Arduino.h>
#include <esp_system.h>

#include "ControlTask.h"
#include "Motors.h"
#include "RobotLog.h"
#include "RobotNetwork.h"
#include "WebUi.h"
#include "config.h"

namespace {

const char* resetReasonName(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON: return "power-on";
    case ESP_RST_SW: return "software restart";
    case ESP_RST_PANIC: return "crash";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: return "system watchdog";
    case ESP_RST_BROWNOUT: return "brownout";
    default: return "other";
  }
}

}  // namespace

void setup() {
  // Holds both drivers off first, then sets them up and self-tests them.
  const uint32_t motorsStartMs = millis();
  const bool motorsOk = motors::begin();
  const uint32_t motorsMs = millis() - motorsStartMs;
  Serial.begin(115200);
  network::begin();
  webui::begin();

  // Printed after WiFi, seconds into boot: USB serial drops at a reset, and
  // anything printed before the monitor reconnects misses it, though not /log.
  robotlog::print("simple-balance-bot %s", cfg::kFirmwareVersion);
  const esp_reset_reason_t reason = esp_reset_reason();
  robotlog::print("Last reset: %s (%d)", resetReasonName(reason), (int)reason);
  robotlog::print("Motor drivers' self-test: %s, setup took %lu ms",
                  motorsOk ? "passed" : "FAILED", (unsigned long)motorsMs);

  // Core 1 is for balancing, so Arduino's loop task ends here
  // (docs/design.md, Timing).
  controltask::start();
  vTaskDelete(nullptr);
}

// Never runs, since setup() ends the task that would call it; the Arduino
// core needs it to link.
void loop() {}

#endif  // PIO_UNIT_TESTING
