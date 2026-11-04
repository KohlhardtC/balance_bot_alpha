// ControlTask (docs/design.md, Timing): the 200 Hz task pinned to core 1, and
// the watchdog that stops the motors if it stalls. It never prints, and never
// touches the network, the display or flash.
#pragma once

#include <cstdint>

namespace controltask {

// Starts the task and the watchdog. Call once, after motors::begin().
void start();

// The longest time between two ticks since start (µs).
uint32_t worstPeriodUs();

}  // namespace controltask
