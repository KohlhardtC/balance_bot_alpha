#include "StatusBox.h"

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace {
QueueHandle_t q = nullptr;
QueueHandle_t ensure() {
    if (!q) q = xQueueCreate(1, sizeof(Status));
    return q;
}
}  // namespace

namespace StatusBox {

void put(const Status& s) { xQueueOverwrite(ensure(), &s); }

Status latest() {
    Status s{};
    if (q) xQueuePeek(q, &s, 0);
    return s;
}

}  // namespace StatusBox
