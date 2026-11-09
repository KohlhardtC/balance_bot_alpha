// Pins and constants for simple-balance-bot (docs/design.md).
// No Arduino headers, so the laptop tests can include it too.
#pragma once

#include <cstddef>
#include <cstdint>

namespace cfg {

constexpr const char* kFirmwareVersion = "0.0.75";

// Network (docs/design.md, Network). Passwords live in secrets.h.
constexpr const char* kHostname = "balancebot";     // balancebot.local
constexpr const char* kHotspotSsid = "BalanceBot";  // the fallback hotspot
constexpr uint32_t kWifiJoinTimeoutMs = 15000;      // then start the hotspot

// Log (docs/design.md, RobotLog). All three sizes are guesses.
constexpr size_t kLogBytes = 4096;     // internal RAM; oldest lines drop when full
constexpr size_t kLogLineBytes = 128;  // longer lines are cut
constexpr size_t kLogEventSlots = 16;  // events waiting for /log; more are lost

// Pins (docs/facts.md). Arrays are {left, right}.
constexpr int kPinDriverEnable = 11;  // both drivers; active low, so HIGH is off
constexpr int kPinStep[2] = {5, 9};
constexpr int kPinDir[2] = {6, 10};
constexpr int kPinDriverUartRx = 17;
constexpr int kPinDriverUartTx = 18;  // through 1 kΩ to the shared UART line

// Drivers (docs/facts.md, docs/design.md "Parameters")
constexpr uint32_t kDriverUartBaud = 115200;
constexpr uint8_t kDriverAddress[2] = {0, 1};  // set by MS1/MS2 at power-up
constexpr float kSenseResistorOhm = 0.11f;     // from the legacy config, unconfirmed
constexpr uint16_t kMotorCurrentMa = 1200;     // RMS
// The motors are mounted mirror-image, so one wheel's DIR is reversed.
// Confirmed by slice 2's check 4 (docs/facts.md).
constexpr bool kDirHighIsForward[2] = {true, false};

// Wheels and motors (docs/facts.md, docs/design.md "Parameters")
constexpr float kWheelDiameterM = 0.100f;  // measured by Chris
constexpr int kMicrosteps = 8;
constexpr float kWheelSpeedLimitMps = 0.6f;  // cap on the shared speed, before turn is added
constexpr float kMinWheelSpeedMps = 0.01f;   // clamp: avoids multi-second pause chains in FastAccelStepper
constexpr float kAccelLimitMps2 = 4.0f;      // FastAccelStepper's ramp

// Battery (docs/facts.md, docs/design.md "Parameters")
constexpr int kPinBatterySense = 8;           // ADC input, 100k/20k divider
constexpr float kBatteryScale = 6.08f;        // divider ratio, set from meter reading
constexpr float kBatteryFilterAlpha = 0.02f;  // EMA weight for new readings
constexpr int kBatteryReadInterval = 20;      // ticks between ADC reads

// IMU (docs/facts.md, docs/design.md "Parameters")
constexpr int kPinImuSda = 3;
constexpr int kPinImuScl = 4;
constexpr uint32_t kImuI2cClockHz = 400000;
constexpr uint8_t kImuI2cTimeoutMs = 3;
constexpr int kImuDataRateHz = 416;
constexpr int kImuAccelRangeG = 4;
constexpr int kImuGyroRangeDps = 500;

// Tilt estimator (docs/design.md, Fusion settings and TiltEstimator)
constexpr float kFusionGain = 0.5f;
constexpr float kFusionAccelRejection = 10.0f;    // degrees
constexpr float kFusionRecoveryTime = 5.0f;       // seconds
constexpr int kCalibrationSamples = 200;          // ~1 s at 200 Hz
constexpr float kCalibrationThreshold = 2.0f;     // deg/s; still if below
constexpr float kBiasStationaryThreshold = 3.0f;  // deg/s, Fusion's bias tracker
constexpr float kBiasStationaryPeriod = 3.0f;     // seconds

// Control task (docs/design.md, Timing)
constexpr uint32_t kControlPeriodUs = 5000;
constexpr float kControlRateHz = 1000000.0f / kControlPeriodUs;
constexpr int kControlTaskCore = 1;
constexpr int kControlTaskPriority = 23;        // the system's IPC task outranks it
constexpr int kStepperTaskCore = 0;             // FastAccelStepper's own task
constexpr uint32_t kWatchdogTimeoutUs = 50000;  // no tick for this long stops the motors
constexpr uint32_t kWatchdogCheckUs = 5000;     // how often the watchdog looks

// Recorder (docs/design.md, Mailboxes)
constexpr size_t kRecorderEntries = 12000;  // 60 s at 200 Hz, ~600 KB in PSRAM

// Balance gains (docs/design.md, Parameters — Balance). The tilt loop is
// tuned first, with the speed loop off (Kp and Ki at zero).
constexpr float kTiltKp = 1.0f;           // m/s² per degree; tuned on carpet, 2026-11-06
constexpr float kTiltKd = 0.1f;           // m/s² per (deg/s); tuned on carpet, 2026-11-06
constexpr float kSpeedKp = 4.0f;          // deg per (m/s); halved from 8 to reduce startup oscillation, 2026-11-09
constexpr float kSpeedKi = 0.8f;          // deg per (m·s); raised 4x to match kp, 2026-11-09
constexpr float kBalancePoint = -1.6f;      // degrees; CoM forward of axle, interpolated from drift data, 2026-11-09
constexpr float kFrontSkirtAngle = 11.4f;   // degrees, bias-corrected true angle (docs/facts.md)
constexpr float kBackSkirtAngle = -11.4f;   // degrees, bias-corrected true angle (docs/facts.md)
constexpr float kTargetTiltLimit = 5.0f;  // degrees; speed loop's output limit

// Safety thresholds (docs/design.md, Parameters — Safety)
constexpr float kTiltCutoff = 25.0f;           // degrees; beyond this, motors off
constexpr float kUprightThreshold = 5.0f;      // degrees; "upright" if |tilt| < this
constexpr float kUprightTimeoutS = 3.0f;       // seconds not upright before stopping
constexpr float kSpeedCapTimeoutS = 1.0f;      // seconds at speed cap while not upright
constexpr float kDriveCommandTimeoutS = 0.5f;  // seconds; stale commands count as zero
constexpr float kDriveSpeed = 0.3f;            // m/s; target speed when driving
constexpr float kDriveSpeedRamp = 0.5f;        // m/s²; how fast the speed target ramps
constexpr float kComHeightM = 0.20f;           // metres; centre-of-mass height above axle
constexpr float kDriveAbortRate = 80.0f;       // deg/s; tilt-rate spike that zeros the drive
constexpr float kDriveTurnLimit = 0.15f;       // m/s per wheel; turning speed limit
constexpr int kImuFaultTicks = 3;              // missed IMU samples before fault
constexpr float kBatteryWarningV = 14.0f;      // volts; warn on the page
constexpr float kBatteryStopV = 13.2f;         // volts; stop balancing
constexpr float kBatteryLowDurationS = 5.0f;   // seconds below stop threshold

// OLED eye display (docs/facts.md, docs/design.md "EyeDisplay")
constexpr int kPinOledSck = 36;
constexpr int kPinOledMosi = 35;
constexpr int kPinOledDc = 15;
constexpr int kPinOledRst = 16;
constexpr int kPinOledCs = 12;           // left OLED; right (GPIO 14) not fitted
constexpr uint32_t kOledSpiHz = 8000000; // 8 MHz, from the legacy config
constexpr uint8_t kOledRotation = 3;     // 90° counterclockwise
constexpr int kOledWidth = 128;
constexpr int kOledHeight = 128;
constexpr uint32_t kEyeBlinkMinMs = 5000;    // from the legacy firmware
constexpr uint32_t kEyeBlinkMaxMs = 10000;
constexpr uint32_t kEyeFrameIntervalMs = 35; // minimum time between frames
constexpr uint32_t kEyeIpDisplayMs = 5000;   // how long to show the IP at start
constexpr uint32_t kGazeMinIntervalMs = 15000;
constexpr uint32_t kGazeMaxIntervalMs = 25000;
constexpr int8_t kGazeMaxPixels = 10;
constexpr uint32_t kGazeTransitMs = 500;
constexpr uint32_t kGazeHoldMs = 1500;

// Sclera and eyelids (Uncanny Eyes bitmap assets, decompressed to PSRAM)
constexpr int kScleraSize = 200;          // sclera texture, pixels per side
constexpr float kGazePanScale = 2.0f;     // sclera pan per gaze pixel
constexpr int kUpperLidOpen = 90;         // upper eyelid threshold when open (0-255)
constexpr int kLowerLidOpen = 200;        // lower eyelid threshold when open (0-255)
constexpr float kLidGazeTrack = 2.0f;     // threshold shift per gaze pixel (vertical)

constexpr float kBatteryIconFullV = 15.5f;   // above this, battery icon shows full
constexpr float kBatteryIconLowV = 14.5f;    // below this, battery icon shows low

constexpr int8_t kWifiRssiStrong = -50;   // dBm; above this = 3 bars
constexpr int8_t kWifiRssiWeak = -70;     // dBm; below this = 1 bar

// WebUi (docs/design.md, Status broadcast)
constexpr uint32_t kStatusBroadcastUs = 100000;  // 10 Hz
constexpr size_t kStatusBufBytes = 384;

}  // namespace cfg
