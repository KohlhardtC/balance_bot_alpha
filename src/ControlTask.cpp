#include "ControlTask.h"

#include <Arduino.h>
#include <esp_timer.h>

#include <atomic>

#include "BalanceController.h"
#include "DriveBox.h"
#include "Events.h"
#include "GainsBox.h"
#include "Imu.h"
#include "Motors.h"
#include "Recorder.h"
#include "RobotLog.h"
#include "StatusBox.h"
#include "Supervisor.h"
#include "TiltEstimator.h"
#include "config.h"

namespace {

std::atomic<uint32_t> lastTickUs{0};
std::atomic<uint32_t> worst_us{0};
void (*tickHook)() = nullptr;
bool stalled = false;

TiltEstimator tiltEstimator(cfg::kControlRateHz, cfg::kFusionGain, cfg::kFusionAccelRejection,
                            cfg::kFusionRecoveryTime, cfg::kCalibrationSamples,
                            cfg::kCalibrationThreshold, static_cast<float>(cfg::kImuGyroRangeDps),
                            cfg::kBiasStationaryThreshold, cfg::kBiasStationaryPeriod);

Supervisor supervisor({cfg::kTiltCutoff, cfg::kUprightThreshold, cfg::kUprightTimeoutS,
                       cfg::kSpeedCapTimeoutS, cfg::kWheelSpeedLimitMps,
                       cfg::kDriveCommandTimeoutS, cfg::kBatteryWarningV, cfg::kBatteryStopV,
                       cfg::kBatteryLowDurationS, cfg::kDriveSpeed, cfg::kDriveSpeedRamp,
                       cfg::kDriveAbortRate, cfg::kDriveTurnLimit});

BalanceController balance(cfg::kControlRateHz, cfg::kTargetTiltLimit, cfg::kAccelLimitMps2,
                          cfg::kComHeightM);

bool calibrated = false;
uint32_t tickCount = 0;
int imuFaultCount = 0;
float battery_v = 0.0f;
Mode prevMode = Mode::kStarting;
float tiltBias = 0.0f;  // degrees; IMU bias measured on the skirt at Stand Up

// The page's gains carry no tilt offset; the per-run calibrated bias is applied here.
Gains gainsWithBias() {
  Gains g = GainsBox::latest();
  g.tilt_offset = tiltBias;
  return g;
}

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
  bool imuOk = imu::read(sample);
  if (imuOk) imuFaultCount = 0;
  else if (period < cfg::kControlPeriodUs / 2) return;
  else if (++imuFaultCount < cfg::kImuFaultTicks) return;

  if (!calibrated) {
    if (!imuOk) return;
    calibrated = tiltEstimator.calibrate(sample);
    return;
  }

  Tilt tilt = imuOk ? tiltEstimator.update(sample) : Tilt{0, 0};
  ++tickCount;

  if (tickCount % cfg::kBatteryReadInterval == 0) {
    float rawV = analogReadMilliVolts(cfg::kPinBatterySense) * cfg::kBatteryScale / 1000.0f;
    if (battery_v < 0.1f)
      battery_v = rawV;
    else
      battery_v = battery_v * (1.0f - cfg::kBatteryFilterAlpha) + rawV * cfg::kBatteryFilterAlpha;
  }

  Drive drive = DriveBox::latest();
  float driveAgeS = DriveBox::ageUs() / 1e6f;

  SupervisorInput si{};
  si.tilt = tilt.angle;
  si.tilt_rate = tilt.rate;
  si.battery_v = battery_v;
  si.wheel_speed = motors::wheelSpeed();
  si.drive_speed = drive.speed;
  si.drive_turn = drive.turn;
  si.drive_age_s = driveAgeS;
  si.events = Events::take();
  si.imu_fault = imuFaultCount >= cfg::kImuFaultTicks;
  si.dt = 1.0f / cfg::kControlRateHz;

  Decision d = supervisor.update(si);

  if (d.run_self_test) {
    bool ok = motors::selfTest();
    Events::raise(ok ? kSelfTestPassed : kSelfTestFailed);
  }

  if (si.events & kGainsChanged) balance.setGains(gainsWithBias());

  if (d.mode == Mode::kBalancing && prevMode != Mode::kBalancing) {
    // Resting on a skirt at a known angle: the difference is the IMU's bias this run.
    // Reject if nearly upright — the robot must be on a skirt for the reference to be valid.
    if (std::fabs(tilt.angle) < cfg::kUprightThreshold) {
      Events::raise(kStop);
    } else {
      float skirtAngle = tilt.angle > 0 ? cfg::kFrontSkirtAngle : cfg::kBackSkirtAngle;
      tiltBias = (tilt.angle - skirtAngle) + cfg::kBalancePoint;
      balance.reset();
      balance.setGains(gainsWithBias());
      motors::enable(true);
      worst_us = 0;  // the self-test stall was during resting, not balancing
    }
  } else if (d.mode != Mode::kBalancing && prevMode == Mode::kBalancing) {
    motors::enable(false);
  }
  prevMode = d.mode;

  float accel = 0;
  float steer = 0;
  if (d.mode == Mode::kBalancing) {
    accel = balance.update(tilt, motors::wheelSpeed(), {d.drive_speed, d.drive_turn});
    steer = d.drive_turn;
    motors::drive(accel, steer);
    motors::pollDriverStatus();
    DriverStatus lds = motors::leftDriverStatus();
    DriverStatus rds = motors::rightDriverStatus();
    Recorder::append({now, tilt.angle, tilt.rate, battery_v, accel, steer,
                      motors::leftPosition(), motors::rightPosition(),
                      motors::leftWheelSpeed(), motors::rightWheelSpeed(),
                      motors::leftMoveResult(), motors::rightMoveResult(),
                      motors::leftRunning(), motors::rightRunning(),
                      lds.ot, lds.otpw, lds.cs,
                      rds.ot, rds.otpw, rds.cs, d.drive_speed});
  }

  StatusBox::put({tilt.angle, tilt.rate, battery_v, motors::wheelSpeed(),
                  motors::leftWheelSpeed(), motors::rightWheelSpeed(),
                  motors::leftPosition(), motors::rightPosition(), worst_us, nullptr,
                  d.mode, d.stop_reason, d.battery_warning, d.driving, d.drive_speed});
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
  const uint32_t last = lastTickUs;
  const bool late = nowUs() - last > cfg::kWatchdogTimeoutUs;
  if (late) motors::emergencyStop();
  if (late && !stalled) {
    robotlog::event(robotlog::LogEvent::kWatchdogStop);
    Events::raise(kWatchdogStop);
  }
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
