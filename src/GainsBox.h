#pragma once

#include "ImuTypes.h"

namespace GainsBox {

void begin();
void put(const Gains& g);
Gains latest();

}  // namespace GainsBox
