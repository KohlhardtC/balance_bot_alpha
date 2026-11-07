// Motors (docs/design.md): sets up and self-tests both TMC2209s over UART,
// makes the steps in hardware with FastAccelStepper, and stops at once on
// request. The only module that deals in steps, and the only one that drives
// the enable pin; everything it's given is in m/s and m/s².
#pragma once

#include <cstdint>

struct DriverStatus {
  bool ot;      // overtemperature shutdown (>150 °C)
  bool otpw;    // overtemperature pre-warning (>120 °C)
  uint8_t cs;   // actual current scale 0–31
};

namespace motors {

// Sets up both drivers and the step generator, with the motors off. False
// if a driver doesn't answer or doesn't hold its settings.
bool begin();

// Checks over UART that both drivers answer and hold their settings. Runs
// only while the motors are off.
bool selfTest();

// On: clears an emergency stop and enables the drivers at zero speed.
// Off: the same as emergencyStop().
void enable(bool on);

// Called once a control tick. Changes the speed by accel (m/s²) over one
// tick, capped at kWheelSpeedLimitMps, and turns each wheel at that speed
// plus or minus turn (m/s). Does nothing while the motors are off.
void drive(float accel, float turn);

// Disables both drivers and stops the step generator. Safe to call from any
// task, such as the watchdog's timer; stays stopped until enable(true).
void emergencyStop();

// The speed drive() last set (m/s), before turn. There are no encoders, so
// this is the speed commanded, not measured; 0 while stopped.
float wheelSpeed();

// Per-wheel commanded speeds (m/s): base speed ± turn. For diagnosing
// left/right asymmetry; 0 while stopped.
float leftWheelSpeed();
float rightWheelSpeed();

// Open-loop step positions (STEP edges generated, not encoder counts).
// Monotonically increasing in magnitude while running; useful for detecting
// a motor that stops producing steps.
int32_t leftPosition();
int32_t rightPosition();

// Last MoveResultCode from FastAccelStepper's runForward/runBackward.
// 0 (AQE_OK) means the command was queued; positive codes mean retry needed.
int8_t leftMoveResult();
int8_t rightMoveResult();

// Whether FastAccelStepper's queue is actively producing steps.
bool leftRunning();
bool rightRunning();

// Reads DRV_STATUS from one driver every 100 calls, alternating left/right.
// Each read takes ~4 ms over UART, so the calling tick stretches to ~9 ms.
void pollDriverStatus();

// Cached DRV_STATUS fields, updated by pollDriverStatus().
DriverStatus leftDriverStatus();
DriverStatus rightDriverStatus();

}  // namespace motors
