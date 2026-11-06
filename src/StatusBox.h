#pragma once

#include "RobotTypes.h"

namespace StatusBox {

void begin();
void put(const Status& s);
Status latest();

}  // namespace StatusBox
