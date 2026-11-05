#pragma once

#include "ImuTypes.h"
#include <Fusion.h>
#include <cmath>

class TiltEstimator {
 public:
    TiltEstimator(float sampleRate, float gain, float accelRejection,
                  float recoveryTime, int calibrationSamples,
                  float calibrationThreshold)
        : calTarget_(calibrationSamples), calThreshold_(calibrationThreshold) {
        FusionAhrsInitialise(&ahrs_);
        FusionAhrsSettings s{};
        s.sampleRate = sampleRate;
        s.convention = FusionConventionNwu;
        s.gain = gain;
        s.gyroscopeRange = 500.0f;
        s.accelerationRejection = accelRejection;
        s.magneticRejection = 0.0f;
        s.rejectionTimeout = static_cast<unsigned int>(recoveryTime * sampleRate);
        FusionAhrsSetSettings(&ahrs_, &s);

        FusionBiasInitialise(&bias_);
        FusionBiasSettings bs{};
        bs.sampleRate = sampleRate;
        bs.stationaryThreshold = 3.0f;
        bs.stationaryPeriod = 3.0f;
        FusionBiasSetSettings(&bias_, &bs);
    }

    bool calibrate(const ImuSample& s) {
        if (calibrated_) return true;
        FusionVector g = remapGyro(s);
        float mag = std::sqrt(g.axis.x * g.axis.x +
                              g.axis.y * g.axis.y +
                              g.axis.z * g.axis.z);
        if (mag > calThreshold_) {
            calSamples_ = 0;
            calSum_ = {};
            return false;
        }
        calSum_.axis.x += g.axis.x;
        calSum_.axis.y += g.axis.y;
        calSum_.axis.z += g.axis.z;
        if (++calSamples_ < calTarget_) return false;

        float inv = 1.0f / calSamples_;
        FusionVector offset{};
        offset.axis.x = calSum_.axis.x * inv;
        offset.axis.y = calSum_.axis.y * inv;
        offset.axis.z = calSum_.axis.z * inv;
        FusionBiasSetOffset(&bias_, offset);
        calibrated_ = true;
        return true;
    }

    Tilt update(const ImuSample& s) {
        FusionVector gyro = FusionBiasUpdate(&bias_, remapGyro(s));
        FusionVector accel = remapAccel(s);
        FusionAhrsUpdateNoMagnetometer(&ahrs_, gyro, accel);
        FusionEuler euler = FusionQuaternionToEuler(
            FusionAhrsGetQuaternion(&ahrs_));
        return {-euler.angle.roll, -gyro.axis.x};
    }

 private:
    static constexpr float kGravity = 9.80665f;

    FusionVector remapGyro(const ImuSample& s) const {
        FusionVector raw{};
        raw.axis.x = s.gx;
        raw.axis.y = s.gy;
        raw.axis.z = s.gz;
        return FusionRemap(raw, FusionRemapAlignmentPXPZNY);
    }

    FusionVector remapAccel(const ImuSample& s) const {
        FusionVector raw{};
        raw.axis.x = s.ax / kGravity;
        raw.axis.y = s.ay / kGravity;
        raw.axis.z = s.az / kGravity;
        return FusionRemap(raw, FusionRemapAlignmentPXPZNY);
    }

    FusionAhrs ahrs_{};
    FusionBias bias_{};
    int calSamples_ = 0;
    int calTarget_;
    float calThreshold_;
    FusionVector calSum_{};
    bool calibrated_ = false;
};
