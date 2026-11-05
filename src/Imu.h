#pragma once

#include "ImuTypes.h"

namespace imu {

bool begin();
bool read(ImuSample& s);

}  // namespace imu
