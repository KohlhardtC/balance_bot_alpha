// RobotLog (docs/design.md): the newest lines the robot logged since it started,
// read at balancebot.local/log. It doesn't write to serial. Named RobotLog
// because log() is in math.h.
#pragma once

#include <Arduino.h>

#include <cstdint>

namespace robotlog {

enum class LogEvent : uint8_t { kWatchdogStop };

// Adds a time-stamped line. It formats text, so the control task and the
// watchdog must use event() instead.
void print(const char* format, ...) __attribute__((format(printf, 1, 2)));

// Queues an event with the time. Never waits or formats; if the queue is full,
// the event is lost.
void event(LogEvent e);

// Turns queued events into lines, then returns the whole log.
String text();

}  // namespace robotlog
