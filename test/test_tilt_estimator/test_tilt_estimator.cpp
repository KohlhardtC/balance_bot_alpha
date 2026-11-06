#include <unity.h>
#include <TiltEstimator.h>
#include <cmath>

static constexpr float kG = 9.80665f;
static constexpr float kSampleRate = 200.0f;

static TiltEstimator make() {
    return TiltEstimator(kSampleRate, 0.5f, 10.0f, 5.0f, 200, 1.0f, 500.0f, 3.0f, 3.0f);
}

// Sensor frame for a given body-frame tilt about X (forward lean).
// Body accel when tilted θ from vertical: (0, −g sinθ, g cosθ).
// Inverse remap body→sensor (PXPZNY⁻¹): sensor = (body.x, −body.z, body.y).
static ImuSample sensorAt(float angleDeg) {
    float rad = angleDeg * (3.14159265f / 180.0f);
    float bx = 0.0f;
    float by = -kG * std::sin(rad);
    float bz =  kG * std::cos(rad);
    return {bx, -bz, by, 0, 0, 0};
}

static void calibrate(TiltEstimator& te) {
    ImuSample upright = sensorAt(0.0f);
    for (int i = 0; i < 200; ++i)
        te.calibrate(upright);
}

// After enough samples, a converged AHRS at the given angle should read
// close to that angle.
static void converge(TiltEstimator& te, float angleDeg) {
    ImuSample s = sensorAt(angleDeg);
    for (int i = 0; i < 2000; ++i)
        te.update(s);
}

void test_calibration_needs_enough_samples() {
    TiltEstimator te = make();
    ImuSample upright = sensorAt(0.0f);
    for (int i = 0; i < 199; ++i)
        TEST_ASSERT_FALSE(te.calibrate(upright));
    TEST_ASSERT_TRUE(te.calibrate(upright));
}

void test_calibration_resets_on_motion() {
    TiltEstimator te = make();
    ImuSample upright = sensorAt(0.0f);
    for (int i = 0; i < 100; ++i)
        te.calibrate(upright);
    ImuSample moving = upright;
    moving.gx = 5.0f;
    te.calibrate(moving);
    // Counter reset; need 200 more still samples.
    for (int i = 0; i < 199; ++i)
        TEST_ASSERT_FALSE(te.calibrate(upright));
    TEST_ASSERT_TRUE(te.calibrate(upright));
}

void test_upright_reads_near_zero() {
    TiltEstimator te = make();
    calibrate(te);
    converge(te, 0.0f);
    Tilt t = te.update(sensorAt(0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1.0f, 0.0f, t.angle);
}

void test_forward_lean_positive() {
    TiltEstimator te = make();
    calibrate(te);
    converge(te, 10.0f);
    Tilt t = te.update(sensorAt(10.0f));
    TEST_ASSERT_FLOAT_WITHIN(2.0f, 10.0f, t.angle);
}

void test_backward_lean_negative() {
    TiltEstimator te = make();
    calibrate(te);
    converge(te, -10.0f);
    Tilt t = te.update(sensorAt(-10.0f));
    TEST_ASSERT_FLOAT_WITHIN(2.0f, -10.0f, t.angle);
}

void test_remap_gravity_on_y() {
    // The spike read: sensor (0, −9.81, −0.26). After remap to body frame
    // (PXPZNY): (0, −0.26, 9.81) — Z is up. Verify through the estimator:
    // upright should give tilt near 0.
    TiltEstimator te = make();
    ImuSample spike = {0.00f, -9.81f, -0.26f, 0, 0, 0};
    for (int i = 0; i < 200; ++i)
        te.calibrate(spike);
    for (int i = 0; i < 2000; ++i)
        te.update(spike);
    Tilt t = te.update(spike);
    TEST_ASSERT_FLOAT_WITHIN(2.0f, 0.0f, t.angle);
}

void setUp() {}
void tearDown() {}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_calibration_needs_enough_samples);
    RUN_TEST(test_calibration_resets_on_motion);
    RUN_TEST(test_upright_reads_near_zero);
    RUN_TEST(test_forward_lean_positive);
    RUN_TEST(test_backward_lean_negative);
    RUN_TEST(test_remap_gravity_on_y);
    return UNITY_END();
}
