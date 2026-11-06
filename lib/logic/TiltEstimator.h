#pragma once

#include <Fusion.h>

#include "RobotTypes.h"

class TiltEstimator {
 public:
  TiltEstimator(float sampleRate, float gain, float accelRejection, float recoveryTime,
                int calibrationSamples, float calibrationThreshold, float gyroRange,
                float biasStationaryThreshold, float biasStationaryPeriod);

  bool calibrate(const ImuSample& s);
  Tilt update(const ImuSample& s);

 private:
  static constexpr float kGravity = 9.80665f;

  FusionVector remapGyro(const ImuSample& s) const;
  FusionVector remapAccel(const ImuSample& s) const;

  FusionAhrs ahrs_{};
  FusionBias bias_{};
  int calSamples_ = 0;
  int calTarget_;
  float calThreshold_;
  FusionVector calSum_{};
  bool calibrated_ = false;
};
