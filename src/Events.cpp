#include "Events.h"

#include <freertos/FreeRTOS.h>
#include <freertos/event_groups.h>

namespace {
EventGroupHandle_t eg = nullptr;
}  // namespace

namespace Events {

void begin() { eg = xEventGroupCreate(); }

void raise(uint32_t bits) { xEventGroupSetBits(eg, bits); }

uint32_t take() {
  const uint32_t all = 0x00FFFFFF;  // 24 usable bits in FreeRTOS event groups
  return xEventGroupClearBits(eg, all);
}

}  // namespace Events
