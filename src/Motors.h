// Motors (docs/design.md): sets up and self-tests both TMC2209s over UART,
// makes the steps in hardware with FastAccelStepper, and stops at once on
// request. The only module that deals in steps, and the only one that drives
// the enable pin; everything it's given is in m/s and m/s².
#pragma once

namespace motors {

// Sets up both drivers and the step generator, with the motors off. False
// if a driver doesn't answer or doesn't hold its settings.
bool begin();

// Checks both drivers over UART, and that each one's step counter moves when
// sent a few microsteps forward and back. Runs only while the motors are off,
// so the wheels don't move; takes a few milliseconds.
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

}  // namespace motors
