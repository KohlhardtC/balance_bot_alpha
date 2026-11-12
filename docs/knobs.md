# Knobs

Every named constant, enum value, `#if` and build flag in the firmware, and why it's there. `tools/check.py` fails if the code has one that isn't listed here, or this list has one the code no longer has. Adding a knob needs Chris's OK (kit rule 7); the commit that adds it adds its line here, so it shows up in review. Delete a line when its knob goes.

| Name | What it is, and where it was approved |
|---|---|
| `kFirmwareVersion` | Shown on the page; bumped to check updates over WiFi (slice 1) |
| `kHostname` | `balancebot`, the name in `balancebot.local` (slice 1 plan) |
| `kHotspotSsid` | `BalanceBot`, the fallback hotspot's name (slice 1 plan) |
| `kWifiJoinTimeoutMs` | 15 s of trying known WiFi before the hotspot starts (slice 1 plan) |
| `kPinDriverEnable` | GPIO 11, both drivers' enable pin (`docs/facts.md`) |
| `kPinStep` | GPIO 5 and 9, left and right STEP (`docs/facts.md`) |
| `kPinDir` | GPIO 6 and 10, left and right DIR (`docs/facts.md`) |
| `kPinDriverUartRx` | GPIO 17, the drivers' shared UART (`docs/facts.md`) |
| `kPinDriverUartTx` | GPIO 18, through 1 kΩ (`docs/facts.md`) |
| `kDriverUartBaud` | 115200, as the drivers were read in slice 0 (`docs/facts.md`) |
| `kDriverAddress` | 0 left, 1 right, set by MS1/MS2 (`docs/facts.md`) |
| `kSenseResistorOhm` | 0.11 Ω from the legacy config, unconfirmed (`docs/facts.md`) |
| `kMotorCurrentMa` | 1,200 mA RMS (design, Parameters) |
| `kDirHighIsForward` | Each wheel's DIR level for forward; mirror-mounted, so one is reversed. Confirmed by slice 2's check 4 (`docs/facts.md`) |
| `kGconf` | The drivers' GCONF: SpreadCycle, current from UART, trim pot ignored (design, Parameters; read back in slice 0) |
| `kTmc2209Version` | 0x21, what a TMC2209 reports; a fixed fact, not a setting |
| `kWheelSpeedLimitMps` | 0.6 m/s per wheel (design, Parameters) |
| `kMinWheelSpeedMps` | 0.01 m/s; clamp prevents FastAccelStepper pause chains at tiny speeds near zero crossings (stall diagnosis, 2026-11-06) |
| `kAccelLimitMps2` | 4 m/s², FastAccelStepper's ramp (design, Parameters) |
| `kControlPeriodUs` | 5,000 µs, the 200 Hz control tick (design, Timing) |
| `kControlTaskCore` | Core 1 for the control task (design, Timing) |
| `kControlTaskPriority` | 23, under the system's IPC task (design, Timing) |
| `kWatchdogTimeoutUs` | 50 ms with no tick stops the motors (design, Timing) |
| `kWatchdogCheckUs` | The watchdog looks every 5 ms, so the worst stop is about 55 ms (design, Timing; `docs/decisions.md`, 2026-11-05) |
| `kStepperTaskCore` | Core 0 for FastAccelStepper's task, so core 1 only balances (`docs/decisions.md`, 2026-11-04) |
| `kLogBytes` | 4 KB of internal RAM for the log, a guess (`docs/slices.md`, slice 2.5) |
| `kLogLineBytes` | 128, the longest log line, a guess (`docs/decisions.md`, 2026-11-05) |
| `kLogEventSlots` | 16 event records waiting for `/log` to read them, a guess (`docs/decisions.md`, 2026-11-05) |
| `LogEvent::kWatchdogStop` | The watchdog stopped the motors; the first log event (`docs/slices.md`, slice 2.5) |
| `kWheelDiameterM` | 100 mm, measured (`docs/facts.md`) |
| `kMicrosteps` | 8 (design, Parameters) |
| `kPi` | Used by `Units`; a fixed fact, not a setting |
| `kFullStepsPerRev` | 200, the motors' full steps per turn; a fixed fact, not a setting |
| `kPinImuSda` | GPIO 3, I2C data for the LSM6DSOX (`docs/facts.md`) |
| `kPinImuScl` | GPIO 4, I2C clock for the LSM6DSOX (`docs/facts.md`) |
| `kImuI2cClockHz` | 400 kHz I2C bus speed (explain-back review, 2026-11-05) |
| `kImuI2cTimeoutMs` | 3 ms I2C timeout (explain-back review, 2026-11-05) |
| `kImuDataRateHz` | 416 Hz, LSM6DSOX output data rate; static_assert in Imu.cpp ties it to the enum (explain-back review, 2026-11-05) |
| `kImuAccelRangeG` | 4 g accelerometer range; static_assert in Imu.cpp ties it to the enum (explain-back review, 2026-11-05) |
| `kImuGyroRangeDps` | 500 deg/s gyro range, shared with TiltEstimator's Fusion settings (explain-back review, 2026-11-05) |
| `kFusionGain` | 0.5, Fusion's suggested AHRS gain (design, Parameters) |
| `kFusionAccelRejection` | 10 deg, acceleration rejection threshold (design, Parameters) |
| `kFusionRecoveryTime` | 5 s, recovery from rejection (design, Parameters) |
| `kCalibrationSamples` | 200 (~1 s at 200 Hz), still samples to calibrate the gyro (design, TiltEstimator) |
| `kControlRateHz` | Derived from `kControlPeriodUs` (1 000 000 / period); the sample rate TiltEstimator needs (explain-back review, 2026-11-05) |
| `kCalibrationThreshold` | 2.0 deg/s, max gyro rate to count as still during calibration; raised from 1.0 when energised steppers' noise floor hit 1.3 deg/s (`docs/slices.md`, slice 3 results) |
| `kBiasStationaryThreshold` | 3.0 deg/s, Fusion's bias tracker stationary threshold (explain-back review, 2026-11-05) |
| `kBiasStationaryPeriod` | 3.0 s, Fusion's bias tracker stationary period (explain-back review, 2026-11-05) |
| `kPinBatterySense` | GPIO 8, ADC input through 100k/20k divider (`docs/facts.md`) |
| `kBatteryScale` | 6.08, the divider ratio calibrated from meter reading of 15.86 V at J8 (`docs/slices.md`, slice 3 results) |
| `kBatteryFilterAlpha` | 0.02, EMA weight for new battery readings (explain-back review, 2026-11-05) |
| `kBatteryReadInterval` | 20 ticks between ADC reads, ~10 Hz at 200 Hz tick (explain-back review, 2026-11-05) |
| `kDrvPollInterval` | 100 ticks (~500 ms) between DRV_STATUS UART reads; each read takes ~4 ms, stretching one control tick to ~9 ms (stall diagnosis, 2026-11-06) |
| `kRecorderEntries` | 12000, 60 s of ticks at 200 Hz, ~600 KB in PSRAM (design, Mailboxes) |
| `kStatusBroadcastUs` | 100 ms (10 Hz) WebSocket status broadcast period (explain-back review, 2026-11-05) |
| `kStatusBufBytes` | 384 bytes, JSON status message buffer; raised from 320 to prevent silent truncation with a fault string (explain-back review, 2026-11-06) |
| `kGravity` | 9.80665 m/s²; a fixed fact, not a setting |
| `CONFIG_ASYNC_TCP_RUNNING_CORE` | Keeps the web server's network task on core 0 (design, Timing) |
| `ARDUINO_EVENT_RUNNING_CORE` | Moves Arduino's WiFi event task to core 0 (`docs/decisions.md`, 2026-11-04) |
| `#ifndef PIO_UNIT_TESTING` | Leaves `main.cpp` out of bench test builds, which have their own `setup()` (`docs/decisions.md`, 2026-11-04) |
| `#if __has_include("secrets.h")` | Stops the build with a clear message when `secrets.h` is missing (design, choice 8) |
| `#ifdef ARDUINO` | Guards Arduino-only code (WString, etc.) so laptop tests can include the header |
| `Type::kNone` | The "no command" sentinel in Messages::Command (slice 4) |
| `Type::kStandUp` | Stand up command from the page (slice 4) |
| `Type::kStop` | Stop command from the page (slice 4) |
| `Type::kGains` | Live gains command from the page (slice 4) |
| `Type::kDrive` | Drive command from the page (slice 6) |
| `Mode::kStarting` | Supervisor mode: boot in progress (design, Modes) |
| `Mode::kResting` | Supervisor mode: idle, motors off (design, Modes) |
| `Mode::kBalancing` | Supervisor mode: actively balancing (design, Modes) |
| `Mode::kUpdating` | Supervisor mode: OTA update in progress (design, Modes) |
| `Mode::kFault` | Supervisor mode: unrecoverable fault (design, Modes) |
| `StopReason::kNone` | No stop reason (design, Modes) |
| `StopReason::kButton` | Stopped by the user's Stop button (design, Modes) |
| `StopReason::kTiltCutoff` | Tilt exceeded 25° (design, Parameters — Safety) |
| `StopReason::kUprightTimeout` | Not upright for 3 s (design, Parameters — Safety) |
| `StopReason::kSpeedCap` | At speed cap while not upright for 0.5 s (design, Parameters — Safety) |
| `StopReason::kBatteryLow` | Battery below stop threshold for 5 s (design, Parameters — Safety) |
| `StopReason::kImuFault` | IMU stopped responding (design, Parameters — Safety) |
| `StopReason::kWatchdog` | Watchdog stopped the motors (design, Timing) |
| `Event::kStandUp` | Event bit: stand up command from the page (design, Mailboxes: Events) |
| `Event::kStop` | Event bit: stop command from the page (design, Mailboxes: Events) |
| `Event::kGainsChanged` | Event bit: live gains changed from the page (design, Mailboxes: Events) |
| `Event::kUpdateStarting` | Event bit: OTA update starting (design, Mailboxes: Events) |
| `Event::kSelfTestPassed` | Event bit: motor self-test passed (design, Mailboxes: Events) |
| `Event::kSelfTestFailed` | Event bit: motor self-test failed (design, Mailboxes: Events) |
| `Event::kWatchdogStop` | Event bit: watchdog triggered stop (design, Mailboxes: Events) |
| `Event::kUpdateFailed` | Event bit: OTA update failed, returns to Resting (design, Modes: Updating → Resting) |
| `kTiltKp` | 1.0 m/s² per degree; tilt loop proportional gain, tuned on carpet 2026-11-06 (design, Parameters — Balance) |
| `kTiltKd` | 0.1 m/s² per (deg/s); tilt loop derivative gain, tuned on carpet 2026-11-06 (design, Parameters — Balance) |
| `kSpeedKp` | 2.0 deg per (m/s); speed loop proportional gain, tuned on hard floor 2026-11-06 (design, Parameters — Balance) |
| `kSpeedKi` | 0.2 deg per (m·s); speed loop integral gain, tuned on hard floor 2026-11-06 (design, Parameters — Balance) |
| `kBalancePoint` | 0.0°; mechanical CG offset from axle — the true tilt where the robot balances with zero IMU bias (tilt calibration, 2026-11-06) |
| `kFrontSkirtAngle` | 11.4°; bias-corrected true angle when resting on the front skirt (tilt calibration, 2026-11-06) |
| `kBackSkirtAngle` | -11.4°; bias-corrected true angle when resting on the back skirt (tilt calibration, 2026-11-06) |
| `kTargetTiltLimit` | 5°; speed loop's output limit (design, Parameters — Balance) |
| `kTiltCutoff` | 25°; beyond this, motors off (design, Parameters — Safety) |
| `kUprightThreshold` | 5°; upright if \|tilt\| < this; raised from 3° because the controller recovers well past 3° and the old value triggered premature speed-cap stops (slice 5 tuning) |
| `kUprightTimeoutS` | 3 s not upright before stopping (design, Parameters — Safety) |
| `kSpeedCapTimeoutS` | 1.0 s at speed cap while not upright; raised from 0.5 because the controller recovers from most transients in under 1 s but 0.5 s killed it mid-recovery (slice 5 tuning) |
| `kDriveCommandTimeoutS` | 0.5 s; stale drive commands count as zero (design, Parameters — Safety) |
| `kDriveSpeed` | 0.3 m/s; target speed when driving forward/back — replaces balance-point shift; the speed loop's integral finds the lean angle for any surface (`docs/decisions.md`, 2026-11-08; slice 7.5) |
| `kDriveSpeedRamp` | 0.5 m/s²; how fast the speed target ramps up/down (slice 7.5) |
| `kComHeightM` | 0.20 m; centre-of-mass height above axle, used for body-speed feedback in the speed loop (slice 7.5) |
| `kDriveAbortRate` | 80 deg/s; tilt-rate spike that zeros the drive target for 0.5 s, preventing push-into-obstacle (`docs/decisions.md`, 2026-11-08; slice 7.5) |
| `kDriveTurnLimit` | 0.15 m/s per wheel; turning speed limit (design, Parameters — Driving; slice 6) |
| `kImuFaultTicks` | 3 missed IMU samples before fault (design, Parameters — Safety) |
| `kBatteryWarningV` | 14.0 V; warn on the page (design, Parameters — Safety) |
| `kBatteryStopV` | 13.2 V; stop balancing (design, Parameters — Safety) |
| `kBatteryLowDurationS` | 5 s below stop threshold before stopping (design, Parameters — Safety) |
| `kPinOledSck` | GPIO 36, SPI clock for the SSD1351 (`docs/facts.md`) |
| `kPinOledMosi` | GPIO 35, SPI data for the SSD1351 (`docs/facts.md`) |
| `kPinOledDc` | GPIO 15, data/command select (`docs/facts.md`) |
| `kPinOledRst` | GPIO 16, display reset (`docs/facts.md`) |
| `kPinOledCs` | GPIO 12, left OLED chip select (`docs/facts.md`) |
| `kOledSpiHz` | 8 MHz SPI clock, from the legacy config (slice 7, `docs/decisions.md` 2026-11-07) |
| `kOledRotation` | 3, 90° counterclockwise, from the legacy config (slice 7) |
| `kOledWidth` | 128 pixels (`docs/facts.md`) |
| `kOledHeight` | 128 pixels (`docs/facts.md`) |
| `kEyeBlinkMinMs` | 5000 ms, minimum interval between blinks; from the legacy firmware (slice 7) |
| `kEyeBlinkMaxMs` | 10000 ms, maximum interval between blinks; from the legacy firmware (slice 7) |
| `kEyeFrameIntervalMs` | 35 ms, minimum time between frames; from the legacy firmware (slice 7) |
| `kEyeIpDisplayMs` | 5000 ms, how long to show the IP address at start (slice 7) |
| `kBatteryIconFullV` | 15.5 V; above this, battery icon shows full (`docs/decisions.md` 2026-11-07) |
| `kBatteryIconLowV` | 14.5 V; below this, battery icon shows low (`docs/decisions.md` 2026-11-07) |
| `kWifiRssiStrong` | −50 dBm; above this, WiFi icon shows 3 bars (slice 7.5) |
| `kWifiRssiWeak` | −70 dBm; below this, WiFi icon shows 1 bar (slice 7.5) |
| `WifiSignal::kStrong` | WiFi signal state: 3 bars, strong (slice 7.5) |
| `WifiSignal::kGood` | WiFi signal state: 2 bars, good (slice 7.5) |
| `WifiSignal::kWeak` | WiFi signal state: 1 bar, weak (slice 7.5) |
| `WifiSignal::kNone` | WiFi signal state: disconnected or hotspot, red icon (slice 7.5) |
| `BatteryIcon::kFull` | Battery icon state: full charge (slice 7) |
| `BatteryIcon::kMid` | Battery icon state: mid charge (slice 7) |
| `BatteryIcon::kLow` | Battery icon state: low, in the warning zone (slice 7) |
| `BatteryIcon::kCritical` | Battery icon state: critical, below warning (slice 7) |
| `BlinkPhase::kOpen` | Eye is open, waiting for the next blink (slice 7, EyeAnimator internal) |
| `BlinkPhase::kClosing` | Eyelid closing (slice 7, EyeAnimator internal) |
| `BlinkPhase::kHeld` | Eyelid held closed (slice 7, EyeAnimator internal) |
| `BlinkPhase::kOpening` | Eyelid opening (slice 7, EyeAnimator internal) |
| `GazePhase::kCenter` | Iris centered, waiting for next gaze (slice 7 animation) |
| `GazePhase::kMovingOut` | Iris sliding toward gaze target (slice 7 animation) |
| `GazePhase::kHolding` | Iris held at gaze target (slice 7 animation) |
| `GazePhase::kMovingBack` | Iris sliding back to center (slice 7 animation) |
| `kBlinkCloseMs` | 210 ms to close the eyelid; doubled from 105 for smoother motion (slice 7 animation) |
| `kBlinkHoldMs` | 140 ms the eyelid stays closed; doubled from 70 for smoother motion (slice 7 animation) |
| `kBlinkOpenMs` | 280 ms to reopen the eyelid; doubled from 140 for smoother motion (slice 7 animation) |
| `kNumGazeDirections` | 4, the number of gaze directions: left, right, down-left, down-right (slice 7 animation) |
| `kGazeMinIntervalMs` | 15000 ms, minimum time between random gaze shifts (slice 7 animation) |
| `kGazeMaxIntervalMs` | 25000 ms, maximum time between random gaze shifts (slice 7 animation) |
| `kGazeMaxPixels` | 10 px, how far the iris shifts during a gaze (slice 7 animation) |
| `kGazeTransitMs` | 500 ms, smoothstep slide to/from gaze target (slice 7 animation) |
| `kGazeHoldMs` | 1500 ms, how long the iris holds at the gaze target (slice 7 animation) |
| `kBlack` | RGB565 color 0x0000, used by EyeDisplay for background and eyelid (slice 7) |
| `kWhite` | RGB565 color 0xFFFF, used by EyeDisplay for text and icons (slice 7) |
| `kRed` | RGB565 color 0xF800, used by EyeDisplay for warning icons (slice 7) |
| `kIrisBlue` | RGB565 color 0x64B8 (RGB 100,150,200), replaces kGreen for healthy/connected icons — blends with the iris image (slice 7 polish) |
| `kYellow` | RGB565 color 0xFFE0, used by EyeDisplay for low-battery icon (slice 7) |
| `kIconSize` | 16 pixels, the width and height of each status icon (`docs/decisions.md` 2026-11-07) |
| `kIconY` | 0, top-right corner for the icon row (slice 7) |
| `kIcon1X` | 112 (128−16), battery icon position (slice 7) |
| `kIcon2X` | 98 (128−32+2), WiFi icon nudged 2px right to equalize visual gaps between icons (slice 7 polish) |
| `kIcon3X` | 80 (128−48), health icon position (slice 7) |
| `kIrisOffsetY` | 10 pixels, iris center shifted down to clear the status icon row (slice 7 polish) |
| `kPupilRadius` | 16 px, measured from the iris asset; inner edge of the iris ring (slice 7 polar texture) |
| `kIrisRadius` | 58 px, measured from the iris asset; outer edge of the iris ring (slice 7 polar texture) |
| `kIrisRingWidth` | 42 px (iris − pupil radius); radial depth of the polar texture (slice 7 polar texture) |
| `kAngleSteps` | 256, angular resolution of the polar iris texture (slice 7 polar texture) |
| `kCenterX` | 64.0, iris center X on the 128px display; derived from kOledWidth (slice 7 polar renderer) |
| `kCenterY` | 64.0, iris center Y on the 128px display; derived from kOledHeight (slice 7 polar renderer) |
| `kIrisCenterY` | 74.0 (kCenterY + kIrisOffsetY), iris vertical center for distance checks (slice 7 sclera renderer) |
| `kPupilR2` | 256 (16²), squared pupil radius for fast distance check (slice 7 polar renderer) |
| `kIrisR2` | 3364 (58²), squared iris radius for fast distance check (slice 7 polar renderer) |
| `kAngleScale` | kAngleSteps / 2π, converts radians to polar texture angle index (slice 7 polar renderer) |
| `kScleraHalf` | 100 (kScleraSize / 2), sclera texture center for coordinate mapping (slice 7 sclera renderer) |
| `kInflateFlags` | tinfl flags for decompressing zlib-compressed assets at boot; a fixed combination, not a setting (slice 7 bitmap assets) |
| `kScleraSize` | 200 px, sclera texture side length; must exceed screen + max pan (slice 7 sclera renderer) |
| `kGazePanScale` | 2.0, sclera pixels panned per gaze pixel; drives the eyeball rotation illusion (slice 7 sclera renderer) |
| `kUpperLidOpen` | 140, upper eyelid threshold when eye is open (0-255); from Uncanny Eyes bitmap eyelid maps (slice 7 bitmap assets) |
| `kLowerLidOpen` | 240, lower eyelid threshold when eye is open (0-255); from Uncanny Eyes bitmap eyelid maps (slice 7 bitmap assets) |
| `kLidGazeTrack` | 2.0, threshold units per gaze pixel; upper lid follows vertical gaze (slice 7 bitmap assets) |
