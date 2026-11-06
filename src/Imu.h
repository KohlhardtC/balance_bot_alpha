#pragma once

#include "RobotTypes.h"

namespace imu {

bool begin();
bool read(ImuSample& s);

}  // namespace imu
