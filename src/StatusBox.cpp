#include "StatusBox.h"

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace {
QueueHandle_t q = nullptr;
}  // namespace

namespace StatusBox {

void begin() { q = xQueueCreate(1, sizeof(Status)); }

void put(const Status& s) { xQueueOverwrite(q, &s); }

Status latest() {
  Status s{};
  if (q) xQueuePeek(q, &s, 0);
  return s;
}

}  // namespace StatusBox
