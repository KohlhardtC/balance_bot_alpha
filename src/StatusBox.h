#pragma once

#include "ImuTypes.h"

namespace StatusBox {

void put(const Status& s);
Status latest();

}  // namespace StatusBox
