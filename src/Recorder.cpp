#include "Recorder.h"

#include <Arduino.h>

#include <atomic>

#include "config.h"

namespace {
Tick buffer[cfg::kRecorderEntries];
std::atomic<int> writeIdx{0};
std::atomic<int> count{0};
std::atomic<bool> paused{false};
}  // namespace

namespace Recorder {

void append(const Tick& t) {
  if (paused.load(std::memory_order_relaxed)) return;
  int idx = writeIdx.load(std::memory_order_relaxed);
  buffer[idx] = t;
  writeIdx.store((idx + 1) % cfg::kRecorderEntries, std::memory_order_relaxed);
  int n = count.load(std::memory_order_relaxed);
  if (n < static_cast<int>(cfg::kRecorderEntries)) count.store(n + 1, std::memory_order_relaxed);
}

String download() {
  paused.store(true, std::memory_order_release);
  const int n = count.load(std::memory_order_acquire);
  const int idx = writeIdx.load(std::memory_order_acquire);
  const int start = (idx - n + cfg::kRecorderEntries) % cfg::kRecorderEntries;
  String csv;
  csv.reserve(n * 60 + 80);
  csv += "time_ms,tilt_deg,tilt_rate_dps,battery_v,accel,steer\n";
  for (int i = 0; i < n; ++i) {
    const Tick& t = buffer[(start + i) % cfg::kRecorderEntries];
    char line[96];
    snprintf(line, sizeof(line), "%.1f,%.2f,%.1f,%.2f,%.4f,%.4f\n", t.time_us / 1000.0f, t.tilt,
             t.tilt_rate, t.battery_v, t.accel, t.steer);
    csv += line;
  }
  paused.store(false, std::memory_order_release);
  return csv;
}

}  // namespace Recorder
