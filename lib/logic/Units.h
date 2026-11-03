// Converts wheel travel in metres to stepper microsteps. Only Motors uses it,
// so every other module, and the gains, stay in SI units (docs/design.md, Approach).
#pragma once

namespace units {

constexpr float kPi = 3.14159265f;
constexpr int kFullStepsPerRev = 200;  // NEMA 17 (docs/facts.md)

// A distance (m), speed (m/s) or acceleration (m/s²) in microsteps,
// microsteps/s or microsteps/s². The conversion is the same for all three:
// one wheel turn rolls pi × the diameter and takes 200 × microsteps.
constexpr float toMicrosteps(float metres, int microsteps, float wheelDiameterM) {
  return metres * kFullStepsPerRev * microsteps / (kPi * wheelDiameterM);
}

}  // namespace units
