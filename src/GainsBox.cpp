#include "GainsBox.h"

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace {
QueueHandle_t q = nullptr;
}  // namespace

namespace GainsBox {

void begin() { q = xQueueCreate(1, sizeof(Gains)); }

void put(const Gains& g) { xQueueOverwrite(q, &g); }

Gains latest() {
  Gains g{};
  if (q) xQueuePeek(q, &g, 0);
  return g;
}

}  // namespace GainsBox
