#pragma once

#include <cstdint>

#ifdef ARDUINO
#include <WString.h>
#endif

struct Tick {
  uint32_t time_us;
  float tilt;
  float tilt_rate;
  float battery_v;
};

namespace Recorder {

void append(const Tick& t);

#ifdef ARDUINO
String download();
#endif

}  // namespace Recorder
