// Pins and constants for simple-balance-bot (docs/design.md).
// No Arduino headers, so the laptop tests can include it too.
#pragma once

namespace cfg {

constexpr const char* kFirmwareVersion = "0.1.0";

// Pins (docs/facts.md)
constexpr int kPinDriverEnable = 11;  // both drivers; active low, so HIGH is off

// Wheels and motors (docs/facts.md, docs/design.md "Parameters")
constexpr float kWheelDiameterM = 0.100f;  // measured by Chris
constexpr int kMicrosteps = 8;

}  // namespace cfg
