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
  float accel;  // m/s² commanded to motors::drive()
  float steer;  // turn value commanded to motors::drive()
};

namespace Recorder {

void append(const Tick& t);

#ifdef ARDUINO
String download();
#endif

}  // namespace Recorder
