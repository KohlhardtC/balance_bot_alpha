#include "Imu.h"

#include <Adafruit_LSM6DSOX.h>
#include <Wire.h>

#include "Units.h"
#include "config.h"

namespace {
Adafruit_LSM6DSOX sensor;
}

namespace imu {

bool begin() {
  Wire.begin(cfg::kPinImuSda, cfg::kPinImuScl);
  Wire.setClock(cfg::kImuI2cClockHz);
  Wire.setTimeOut(cfg::kImuI2cTimeoutMs);
  if (!sensor.begin_I2C(LSM6DS_I2CADDR_DEFAULT, &Wire)) return false;
  static_assert(cfg::kImuDataRateHz == 416, "update the LSM6DS enum below");
  sensor.setAccelDataRate(LSM6DS_RATE_416_HZ);
  sensor.setGyroDataRate(LSM6DS_RATE_416_HZ);
  static_assert(cfg::kImuAccelRangeG == 4, "update the LSM6DS enum below");
  sensor.setAccelRange(LSM6DS_ACCEL_RANGE_4_G);
  static_assert(cfg::kImuGyroRangeDps == 500, "update the LSM6DS enum below");
  sensor.setGyroRange(LSM6DS_GYRO_RANGE_500_DPS);
  return true;
}

bool read(ImuSample& s) {
  if (!sensor.accelerationAvailable()) return false;
  sensors_event_t accel, gyro, temp;
  if (!sensor.getEvent(&accel, &gyro, &temp)) return false;
  const float r2d = 180.0f / units::kPi;
  s = {accel.acceleration.x, accel.acceleration.y, accel.acceleration.z,
       gyro.gyro.x * r2d,    gyro.gyro.y * r2d,    gyro.gyro.z * r2d};
  return true;
}

}  // namespace imu
