#pragma once

#include <cstdint>

namespace Events {

void begin();
void raise(uint32_t bits);
uint32_t take();

}  // namespace Events
