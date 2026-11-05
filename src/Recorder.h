#pragma once

#include <cstdint>

#ifdef ARDUINO
#include <WString.h>
#endif

struct Tick {
    uint32_t timeUs;
    float tilt;
    float tiltRate;
    float batteryV;
};

namespace Recorder {

void append(const Tick& t);

#ifdef ARDUINO
String download();
#endif

}  // namespace Recorder
