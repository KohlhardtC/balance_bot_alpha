#include "Recorder.h"

#include <Arduino.h>
#include <atomic>

#include "config.h"

namespace {
Tick buffer[cfg::kRecorderEntries];
int writeIdx = 0;
int count = 0;
std::atomic<bool> paused{false};
}  // namespace

namespace Recorder {

void append(const Tick& t) {
    if (paused.load(std::memory_order_relaxed)) return;
    buffer[writeIdx] = t;
    writeIdx = (writeIdx + 1) % cfg::kRecorderEntries;
    if (count < static_cast<int>(cfg::kRecorderEntries)) ++count;
}

String download() {
    paused.store(true, std::memory_order_release);
    const int n = count;
    const int start = (writeIdx - n + cfg::kRecorderEntries) % cfg::kRecorderEntries;
    String csv;
    csv.reserve(n * 40 + 60);
    csv += "time_ms,tilt_deg,tilt_rate_dps,battery_v\n";
    for (int i = 0; i < n; ++i) {
        const Tick& t = buffer[(start + i) % cfg::kRecorderEntries];
        char line[64];
        snprintf(line, sizeof(line), "%.1f,%.2f,%.1f,%.2f\n",
                 t.timeUs / 1000.0f, t.tilt, t.tiltRate, t.batteryV);
        csv += line;
    }
    paused.store(false, std::memory_order_release);
    return csv;
}

}  // namespace Recorder
