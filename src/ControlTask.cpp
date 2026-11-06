#include "ControlTask.h"

#include <Arduino.h>
#include <esp_timer.h>

#include <atomic>

#include "Imu.h"
#include "Motors.h"
#include "Recorder.h"
#include "RobotLog.h"
#include "StatusBox.h"
#include "TiltEstimator.h"
#include "config.h"

namespace {

// Times in µs, cut to 32 bits so reading them is atomic on this chip. They
// wrap after 71 minutes, but the differences between them stay right.
std::atomic<uint32_t> lastTickUs{0};  // written by tick(), read by the watchdog
std::atomic<uint32_t> worst_us{0};
void (*tickHook)() = nullptr;  // set before the task starts, then only read
bool stalled = false;          // only the watchdog uses it

TiltEstimator tiltEstimator(cfg::kControlRateHz, cfg::kFusionGain, cfg::kFusionAccelRejection,
                            cfg::kFusionRecoveryTime, cfg::kCalibrationSamples,
                            cfg::kCalibrationThreshold, static_cast<float>(cfg::kImuGyroRangeDps),
                            cfg::kBiasStationaryThreshold, cfg::kBiasStationaryPeriod);
bool calibrated = false;
uint32_t tickCount = 0;
float battery_v = 0.0f;

uint32_t nowUs() { return static_cast<uint32_t>(esp_timer_get_time()); }

void tick() {
  const uint32_t now = nowUs();
  const uint32_t period = now - lastTickUs;
  lastTickUs = now;
  if (period > worst_us) worst_us = period;

  if (tickHook) {
    tickHook();
    return;
  }

  ImuSample sample;
  if (!imu::read(sample)) return;

  if (!calibrated) {
    calibrated = tiltEstimator.calibrate(sample);
    return;
  }

  Tilt tilt = tiltEstimator.update(sample);
  ++tickCount;

  if (tickCount % cfg::kBatteryReadInterval == 0) {
    float rawV = analogReadMilliVolts(cfg::kPinBatterySense) * cfg::kBatteryScale / 1000.0f;
    if (battery_v < 0.1f)
      battery_v = rawV;
    else
      battery_v = battery_v * (1.0f - cfg::kBatteryFilterAlpha) + rawV * cfg::kBatteryFilterAlpha;
  }

  StatusBox::put({tilt.angle, tilt.rate, battery_v, worst_us, nullptr});
  Recorder::append({now, tilt.angle, tilt.rate, battery_v});
}

void run(void*) {
  TickType_t wake = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(cfg::kControlPeriodUs / 1000));
    tick();
  }
}

// Runs in esp_timer's task on core 0, so a stalled core 1 task can't hold it
// up. Stays stopped: only motors::enable(true) starts the motors again.
void watchdog(void*) {
  // Read the tick first: if one landed after reading the clock, the difference
  // would wrap to a huge number and stop the motors for no reason.
  const uint32_t last = lastTickUs;
  const bool late = nowUs() - last > cfg::kWatchdogTimeoutUs;
  if (late) motors::emergencyStop();
  if (late && !stalled) robotlog::event(robotlog::LogEvent::kWatchdogStop);  // once per stall
  stalled = late;
}

}  // namespace

namespace controltask {

void start(void (*onTick)()) {
  tickHook = onTick;
  lastTickUs = nowUs();
  // The stack the loop task had; setup() ends that task.
  xTaskCreatePinnedToCore(run, "control", CONFIG_ARDUINO_LOOP_STACK_SIZE, nullptr,
                          cfg::kControlTaskPriority, nullptr, cfg::kControlTaskCore);
  esp_timer_create_args_t timer = {};
  timer.callback = watchdog;
  timer.name = "watchdog";
  esp_timer_handle_t handle;
  ESP_ERROR_CHECK(esp_timer_create(&timer, &handle));
  ESP_ERROR_CHECK(esp_timer_start_periodic(handle, cfg::kWatchdogCheckUs));
}

uint32_t worstPeriodUs() { return worst_us; }

}  // namespace controltask
