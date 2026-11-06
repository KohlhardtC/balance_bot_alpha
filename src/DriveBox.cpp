#include "DriveBox.h"

#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include <atomic>

namespace {
QueueHandle_t q = nullptr;
std::atomic<uint32_t> lastPutUs{0};
}  // namespace

namespace DriveBox {

void begin() { q = xQueueCreate(1, sizeof(Drive)); }

void put(const Drive& d) {
  lastPutUs = static_cast<uint32_t>(esp_timer_get_time());
  xQueueOverwrite(q, &d);
}

Drive latest() {
  Drive d{};
  if (q) xQueuePeek(q, &d, 0);
  return d;
}

uint32_t ageUs() {
  uint32_t last = lastPutUs;
  if (last == 0) return UINT32_MAX;
  return static_cast<uint32_t>(esp_timer_get_time()) - last;
}

}  // namespace DriveBox
