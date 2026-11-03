// Converts wheel travel in metres to stepper microsteps. Only Motors uses it,
// so every other module, and the gains, stay in SI units (docs/design.md, Approach).
#pragma once

namespace units {

constexpr float kPi = 3.14159265f;
constexpr int kFullStepsPerRev = 200;  // NEMA 17 (docs/facts.md)

// Microsteps that roll the wheel one metre along the floor.
constexpr float microstepsPerMetre(int microsteps, float wheelDiameterM) {
  return kFullStepsPerRev * microsteps / (kPi * wheelDiameterM);
}

// A distance (m), speed (m/s) or acceleration (m/s²) in microsteps,
// microsteps/s or microsteps/s². The conversion is the same for all three.
constexpr float toMicrosteps(float metres, int microsteps, float wheelDiameterM) {
  return metres * microstepsPerMetre(microsteps, wheelDiameterM);
}

}  // namespace units
