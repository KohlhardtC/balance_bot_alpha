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
float speed = 0;                  // m/s; only the control task touches it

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
}

// Everything but the step counter's later readings, which selfTest() adds.
drivercheck::Readback readBack(TMC2209Stepper& d) {
  const uint16_t count = d.MSCNT();
  return {d.test_connection() == 0, d.version(), d.GCONF(), d.microsteps(), d.intpol(),
          d.rms_current(), {count, count, count}};
}

// Sets one wheel turning at mps (m/s, signed); FastAccelStepper ramps to it.
void setWheel(FastAccelStepper* s, float mps) {
  const uint32_t milliHz = lroundf(toSteps(fabsf(mps)) * 1000);
  if (milliHz == 0) {
    s->stopMove();
    return;
  }
  s->setSpeedInMilliHz(milliHz);
  mps > 0 ? s->runForward() : s->runBackward();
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
  for (int i = 0; i < 2; ++i) {
    // A wheel still coasting to a stop ignores single steps, so it fails.
    if (steppers[i]->isRunning()) return false;
    drivercheck::Readback r = readBack(drivers[i]);
    for (int k = 0; k < cfg::kSelfTestMicrosteps; ++k) steppers[i]->forwardStep(true);
    r.stepCount[1] = drivers[i].MSCNT();
    for (int k = 0; k < cfg::kSelfTestMicrosteps; ++k) steppers[i]->backwardStep(true);
    r.stepCount[2] = drivers[i].MSCNT();
    ok = drivercheck::passed(r, cfg::kMicrosteps, cfg::kMotorCurrentMa) && ok;
  }
  return ok;
}

void enable(bool on) {
  if (!on) return emergencyStop();
  speed = 0;
  stopped = false;
  digitalWrite(cfg::kPinDriverEnable, LOW);
}

void drive(float accel, float turn) {
  if (stopped) return;
  const float dt = cfg::kControlPeriodUs * 1e-6f;
  speed = fminf(fmaxf(speed + accel * dt, -cfg::kWheelSpeedLimitMps), cfg::kWheelSpeedLimitMps);
  setWheel(steppers[0], speed + turn);
  setWheel(steppers[1], speed - turn);
}

void emergencyStop() {
  stopped = true;
  digitalWrite(cfg::kPinDriverEnable, HIGH);  // the drivers stop at once
  for (FastAccelStepper* s : steppers) {
    if (s) s->forceStop();
  }
}

float wheelSpeed() { return stopped ? 0 : speed; }

}  // namespace motors
