// ControlTask (docs/design.md, Timing): the 200 Hz task pinned to core 1, and
// the watchdog that stops the motors if it stalls. It never prints, and never
// touches the network, the display or flash; the watchdog logs through
// robotlog::event(), which doesn't wait.
#pragma once

#include <cstdint>

namespace controltask {

// Starts the task and the watchdog. Call once, after motors::begin().
// onTick, if given, runs in the task once a tick; the bench tests use it to
// command the motors, or to hold the task up. The firmware passes nothing.
void start(void (*onTick)() = nullptr);

// The longest time between two ticks since start (µs).
uint32_t worstPeriodUs();

}  // namespace controltask
