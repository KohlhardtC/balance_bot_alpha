#pragma once

struct ImuSample {
    float ax, ay, az;  // accelerometer, m/s²
    float gx, gy, gz;  // gyroscope, deg/s
};

struct Tilt {
    float angle;  // degrees; positive = leaning forward
    float rate;   // deg/s
};
