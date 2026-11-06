#pragma once

#include "RobotTypes.h"

namespace GainsBox {

void begin();
void put(const Gains& g);
Gains latest();

}  // namespace GainsBox
