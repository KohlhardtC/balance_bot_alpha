#include "Motors.h"

#include <Arduino.h>
#include <FastAccelStepper.h>
#include <TMCStepper.h>

#include <atomic>
#include <cmath>

#include "DriverCheck.h"
#include "Units.h"
#include "config.h"

namespace {

HardwareSerial driverUart(1);
TMC2209Stepper drivers[2] = {
    TMC2209Stepper(&driverUart, cfg::kSenseResistorOhm, cfg::kDriverAddress[0]),
    TMC2209Stepper(&driverUart, cfg::kSenseResistorOhm, cfg::kDriverAddress[1])};
FastAccelStepperEngine engine;
FastAccelStepper* steppers[2] = {nullptr, nullptr};

std::atomic<bool> stopped{true};  // written by any task, read by the control task
std::atomic<float> speed{0};     // m/s; enable() resets it, then drive() owns it
std::atomic<float> leftMps{0};   // per-wheel commanded speed for telemetry
std::atomic<float> rightMps{0};
std::atomic<int8_t> leftRc{0};   // last MoveResultCode from runForward/runBackward
std::atomic<int8_t> rightRc{0};

constexpr int kDrvPollInterval = 100;  // ticks between DRV_STATUS reads (~500 ms)
int drvPollCounter = 0;
int drvPollWhich = 0;  // 0 = left, 1 = right
DriverStatus drvCache[2] = {{false, false, 0}, {false, false, 0}};

float toSteps(float metres) {
  return units::toMicrosteps(metres, cfg::kMicrosteps, cfg::kWheelDiameterM);
}

// Writes the version 1 settings (docs/design.md, Parameters). toff 5 is
// the datasheet's starting value; 0 would switch the outputs off.
void configure(TMC2209Stepper& d) {
  d.begin();
  d.GCONF(drivercheck::kGconf);
  d.toff(5);
  d.rms_current(cfg::kMotorCurrentMa);
  d.microsteps(cfg::kMicrosteps);
  d.intpol(true);
  d.TCOOLTHRS(0);
  d.SGTHRS(0);
}

// Four register reads, at about 4 ms each (docs/facts.md). IOIN and CHOPCONF
// are decoded here because the library's getters read the register again for
// each field; rms_current() has to, for the driver's current range.
drivercheck::Readback readBack(TMC2209Stepper& d) {
  TMC2209_n::IOIN_t io{0};
  io.sr = d.IOIN();
  TMC2208_n::CHOPCONF_t chop{0};
  chop.sr = d.CHOPCONF();
  const bool answered = io.sr != 0 && io.sr != 0xFFFFFFFF;
  return {answered,    io.version,     d.GCONF(), uint16_t(256 >> chop.mres),
          chop.intpol, d.rms_current()};
}

void haltSteppers() {
  for (FastAccelStepper* s : steppers) {
    if (s) s->forceStop();
  }
}

// Sets one wheel turning at mps (m/s, signed); FastAccelStepper ramps to it.
// Returns the MoveResultCode from runForward/runBackward, or 0 for stopMove.
int8_t setWheel(FastAccelStepper* s, float mps) {
  if (!s) return 0;
  const float absMps = fabsf(mps);
  const float clamped = absMps < cfg::kMinWheelSpeedMps ? cfg::kMinWheelSpeedMps : absMps;
  const uint32_t milliHz = lroundf(toSteps(clamped) * 1000);
  if (milliHz == 0) {
    s->stopMove();
    return 0;
  }
  s->setSpeedInMilliHz(milliHz);
  return static_cast<int8_t>(mps > 0 ? s->runForward() : s->runBackward());
}

}  // namespace

namespace motors {

bool begin() {
  pinMode(cfg::kPinDriverEnable, OUTPUT);
  digitalWrite(cfg::kPinDriverEnable, HIGH);  // off first
  driverUart.begin(cfg::kDriverUartBaud, SERIAL_8N1, cfg::kPinDriverUartRx, cfg::kPinDriverUartTx);
  engine.init(cfg::kStepperTaskCore);
  for (int i = 0; i < 2; ++i) {
    configure(drivers[i]);
    steppers[i] = engine.stepperConnectToPin(cfg::kPinStep[i]);
    if (!steppers[i]) return false;
    steppers[i]->setDirectionPin(cfg::kPinDir[i], cfg::kDirHighIsForward[i]);
    steppers[i]->setAcceleration(lroundf(toSteps(cfg::kAccelLimitMps2)));
  }
  return selfTest();
}

bool selfTest() {
  if (!stopped) return false;
  bool ok = true;
  for (TMC2209Stepper& d : drivers) {
    ok = drivercheck::passed(readBack(d), cfg::kMicrosteps, cfg::kMotorCurrentMa) && ok;
  }
  return ok;
}

void enable(bool on) {
  if (!on) return emergencyStop();
  digitalWrite(cfg::kPinDriverEnable, LOW);
  speed = 0;
  stopped = false;
}

void drive(float accel, float turn) {
  if (stopped) return;
  const float dt = cfg::kControlPeriodUs * 1e-6f;
  speed = fminf(fmaxf(speed + accel * dt, -cfg::kWheelSpeedLimitMps), cfg::kWheelSpeedLimitMps);
  float l = speed + turn;
  float r = speed - turn;
  leftMps = l;
  rightMps = r;
  leftRc = setWheel(steppers[0], l);
  if (stopped) { haltSteppers(); return; }
  rightRc = setWheel(steppers[1], r);
  if (stopped) haltSteppers();
}

void emergencyStop() {
  stopped = true;
  digitalWrite(cfg::kPinDriverEnable, HIGH);  // the drivers stop at once
  haltSteppers();
}

float wheelSpeed() { return stopped ? 0.0f : speed.load(); }
float leftWheelSpeed() { return stopped ? 0.0f : leftMps.load(); }
float rightWheelSpeed() { return stopped ? 0.0f : rightMps.load(); }

int32_t leftPosition() { return steppers[0] ? steppers[0]->getCurrentPosition() : 0; }
int32_t rightPosition() { return steppers[1] ? steppers[1]->getCurrentPosition() : 0; }

int8_t leftMoveResult() { return leftRc.load(); }
int8_t rightMoveResult() { return rightRc.load(); }

bool leftRunning() { return steppers[0] && steppers[0]->isRunning(); }
bool rightRunning() { return steppers[1] && steppers[1]->isRunning(); }

void pollDriverStatus() {
  if (stopped) return;
  if (++drvPollCounter < kDrvPollInterval) return;
  drvPollCounter = 0;
  TMC2208_n::DRV_STATUS_t status{0};
  status.sr = drivers[drvPollWhich].DRV_STATUS();
  drvCache[drvPollWhich] = {status.ot, status.otpw, status.cs_actual};
  drvPollWhich ^= 1;
}

DriverStatus leftDriverStatus() { return drvCache[0]; }
DriverStatus rightDriverStatus() { return drvCache[1]; }

}  // namespace motors
