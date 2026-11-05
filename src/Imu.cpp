#include "Imu.h"
#include <Adafruit_LSM6DSOX.h>
#include <Wire.h>
#include "config.h"

namespace {
Adafruit_LSM6DSOX sensor;
}

namespace imu {

bool begin() {
    Wire.begin(cfg::kPinImuSda, cfg::kPinImuScl);
    Wire.setClock(400000);
    Wire.setTimeOut(3);
    if (!sensor.begin_I2C(LSM6DS_I2CADDR_DEFAULT, &Wire)) return false;
    sensor.setAccelDataRate(LSM6DS_RATE_416_HZ);
    sensor.setGyroDataRate(LSM6DS_RATE_416_HZ);
    sensor.setAccelRange(LSM6DS_ACCEL_RANGE_4_G);
    sensor.setGyroRange(LSM6DS_GYRO_RANGE_500_DPS);
    return true;
}

bool read(ImuSample& s) {
    if (!sensor.accelerationAvailable()) return false;
    sensors_event_t accel, gyro, temp;
    if (!sensor.getEvent(&accel, &gyro, &temp)) return false;
    const float r2d = 180.0f / 3.14159265f;
    s = {accel.acceleration.x, accel.acceleration.y, accel.acceleration.z,
         gyro.gyro.x * r2d, gyro.gyro.y * r2d, gyro.gyro.z * r2d};
    return true;
}

}  // namespace imu
