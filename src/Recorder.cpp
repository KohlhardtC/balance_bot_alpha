#include "Recorder.h"

#include <Arduino.h>
#include <esp_heap_caps.h>

#include <atomic>

#include "config.h"

namespace {
Tick* buffer = nullptr;
std::atomic<int> writeIdx{0};
std::atomic<int> count{0};
std::atomic<bool> frozen{false};

int snapStart = 0;
int snapCount = 0;
}  // namespace

namespace Recorder {

void begin() {
  buffer = static_cast<Tick*>(
      heap_caps_malloc(cfg::kRecorderEntries * sizeof(Tick), MALLOC_CAP_SPIRAM));
}

void append(const Tick& t) {
  if (!buffer || frozen.load(std::memory_order_relaxed)) return;
  int idx = writeIdx.load(std::memory_order_relaxed);
  buffer[idx] = t;
  writeIdx.store((idx + 1) % cfg::kRecorderEntries, std::memory_order_relaxed);
  int n = count.load(std::memory_order_relaxed);
  if (n < static_cast<int>(cfg::kRecorderEntries)) count.store(n + 1, std::memory_order_relaxed);
}

int snapshot() {
  frozen.store(true, std::memory_order_release);
  snapCount = count.load(std::memory_order_acquire);
  const int idx = writeIdx.load(std::memory_order_acquire);
  snapStart = (idx - snapCount + cfg::kRecorderEntries) % cfg::kRecorderEntries;
  return snapCount;
}

int snapshotCount() { return snapCount; }

const Tick& snapshotTick(int i) {
  return buffer[(snapStart + i) % cfg::kRecorderEntries];
}

void snapshotRelease() {
  snapCount = 0;
  frozen.store(false, std::memory_order_release);
}

}  // namespace Recorder
