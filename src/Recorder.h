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
  float accel;      // m/s² commanded to motors::drive()
  float steer;      // turn value commanded to motors::drive()
  int32_t left_pos;   // step edges generated (motors::leftPosition())
  int32_t right_pos;  // step edges generated (motors::rightPosition())
  float left_speed;   // m/s commanded to left wheel
  float right_speed;  // m/s commanded to right wheel
  int8_t left_rc;     // MoveResultCode from FastAccelStepper (0 = OK)
  int8_t right_rc;    // MoveResultCode from FastAccelStepper (0 = OK)
  bool left_running;  // FastAccelStepper queue actively producing steps
  bool right_running; // FastAccelStepper queue actively producing steps
};

namespace Recorder {

void begin();
void append(const Tick& t);

#ifdef ARDUINO
int snapshot();
int snapshotCount();
const Tick& snapshotTick(int i);
void snapshotRelease();
#endif

}  // namespace Recorder
