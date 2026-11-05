#include "RobotLog.h"

#include <cstdarg>
#include <cstdio>

#include "LogBuffer.h"
#include "config.h"

namespace {

struct EventRecord {
  uint32_t ms;
  robotlog::LogEvent event;
};

LogBuffer<cfg::kLogBytes> buffer;
portMUX_TYPE bufferLock = portMUX_INITIALIZER_UNLOCKED;
// Made here, not in a begin(), because the bench tests run the watchdog too.
QueueHandle_t events = xQueueCreate(cfg::kLogEventSlots, sizeof(EventRecord));

// The lock covers only the buffer: serial takes a semaphore and can wait,
// which isn't allowed inside a spinlock.
void addLine(const char* line) {
  portENTER_CRITICAL(&bufferLock);
  buffer.add(line);
  portEXIT_CRITICAL(&bufferLock);
  Serial.println(line);
}

// Writes the time, as seconds since boot, and returns its length.
int stamp(char* line, uint32_t ms) {
  return snprintf(line, cfg::kLogLineBytes, "%lu.%03lu ", (unsigned long)(ms / 1000),
                  (unsigned long)(ms % 1000));
}

const char* eventName(robotlog::LogEvent e) {
  switch (e) {
    case robotlog::LogEvent::kWatchdogStop: return "Watchdog stop: the control task stalled";
  }
  return "Unknown event";
}

}  // namespace

namespace robotlog {

void print(const char* format, ...) {
  char line[cfg::kLogLineBytes];
  const int length = stamp(line, millis());
  va_list args;
  va_start(args, format);
  vsnprintf(line + length, sizeof(line) - length, format, args);
  va_end(args);
  addLine(line);
}

void event(LogEvent e) {
  const EventRecord record = {static_cast<uint32_t>(esp_timer_get_time() / 1000), e};
  xQueueSend(events, &record, 0);
}

String text() {
  EventRecord record;
  while (xQueueReceive(events, &record, 0) == pdTRUE) {
    char line[cfg::kLogLineBytes];
    const int length = stamp(line, record.ms);
    snprintf(line + length, sizeof(line) - length, "%s", eventName(record.event));
    addLine(line);
  }
  // Reserved first, so nothing is allocated inside the spinlock.
  String copy;
  copy.reserve(cfg::kLogBytes);
  portENTER_CRITICAL(&bufferLock);
  copy.concat(buffer.text().data(), buffer.text().size());
  portEXIT_CRITICAL(&bufferLock);
  return copy;
}

}  // namespace robotlog
