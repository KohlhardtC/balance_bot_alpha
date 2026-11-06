#pragma once

#include <cstdint>

#include "RobotTypes.h"

namespace DriveBox {

void begin();
void put(const Drive& d);
Drive latest();
uint32_t ageUs();

}  // namespace DriveBox
