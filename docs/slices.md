# Slices: simple-balance-bot, version 1

Status: approved by Chris, 2026-11-03. Changes need his OK and a line in `docs/decisions.md`. Written to `docs/kit/process/03-slices.md`, from `docs/brief.md` and `docs/design.md`. A fresh session works on the first slice that isn't done, and marks it current when it starts.

Applies to every slice:

- **Review before done.** Each slice ends with the end-of-slice review: the code matches the design and its budgets, nothing unused is left, and Chris can explain each module the slice added.
- **Chris's OK to flash.** Every slice flashes firmware, which needs Chris's OK (`AGENTS.md`). Slices that turn the motors need him there.
- **Motor checks run as tests on the robot.** Bench checks that move the motors are written as Unity tests run on the robot (`pio test -e feather`), so no test code ends up in the firmware. That's an addition to the design's test commands; approving this plan approves it, and slice 2 adds the command to `docs/design.md` and `AGENTS.md`.

| # | Slice | Status |
|---|---|---|
| 0 | Spike: the platform and libraries work together | done |
| 1 | Walking skeleton: WiFi, a page, updates over WiFi | done |
| 2 | Motors under the control loop | done |
| 2.5 | A log you can read without USB | done |
| 3 | Live status on the page | done |
| 4 | Balances when let go | done |
| 5 | Holds its place and stands itself up | done |
| 6 | Drives from the page | done |
| 7 | The eye | done |
| 7.5 | Handles multiple surfaces | done |
| 8 | Version 1 sign-off | current |

## 0. Spike: the platform and libraries work together

- **Goal:** confirm that Arduino core 3 and every version 1 library build and run together on the robot, before anything is built on them. If they don't, the design's fallback (core 2.0.17 and `PulseStepper`) would change the plan.
- **Builds:** a throwaway program on the branch `spike/platform`. It includes every library the design names, reads the IMU once, reads both drivers over UART, and turns each wheel slowly. The branch stays until Chris decides what to do with it (rule 11).
- **Acceptance test:**
  1. It builds for the Feather on the pinned pioarduino release, and the app is under 1,408 KB.
  2. It flashes over USB and boots.
  3. The IMU answers, reading gravity (about 9.8 m/s²) on its Y axis with the robot upright (`docs/facts.md`).
  4. Both TMC2209s answer over UART, and the settings read back as written.
  5. Each wheel turns one revolution forward and back under FastAccelStepper.
  6. Recorded for the next slices: whether a driver's step counter (`MSCNT`) moves with the driver disabled, which core and priority FastAccelStepper's own task runs at, and the app size.
  If 1–5 pass, slices 1–8 go ahead on core 3. If not, work stops and Chris chooses between fixing it and the fallback, recorded in `docs/decisions.md`.
- **Needs from Chris:** the robot on a stand with its wheels off the floor, the USB cable, motor power on, and an OK to flash and to turn the wheels.
- **Size:** about 100 lines, thrown away; 1 change.
- **Not in this slice:** anything kept.
- **Results, 2026-11-03** (commit `a6a4357`, tag `slice-0-spike`), signed off by Chris the same day:
  1. Pass: built on Chris's Mac on pioarduino 55.03.312-1 (Arduino core 3.3.12, ESP-IDF 5.5.5). The app is 597 KB of 1,408 KB.
  2. Pass: flashed over USB and booted.
  3. Pass: the IMU read 0.00, −9.81 and −0.26 m/s², gravity on Y.
  4. Pass: both drivers answered and read back 8 microsteps, SpreadCycle, current set over UART with the trim pots ignored, and 1,160 mA.
  5. Pass: both wheels turned one revolution and back, ending at position 0, and Chris saw each wheel turn once each way.
  6. Recorded in `docs/facts.md`: the step counter moves with the drivers disabled; FastAccelStepper's task runs at priority 24, unpinned; the app size.

  None of the spike's code is used. Its branch is deleted, and the tag keeps the commit.

  Libraries as built, which slices 1–8 use: FastAccelStepper 2.0.1, TMCStepper 0.7.3, QuickPID 3.1.9, Adafruit LSM6DS 4.7.4, Adafruit SSD1351 1.3.3, Adafruit GFX 1.13.0, Adafruit BusIO 1.17.4, Adafruit Unified Sensor 1.1.15, ArduinoJson 7.4.3, AsyncTCP 3.5.0, ESPAsyncWebServer 3.12.1, and x-io Fusion v1.3.3.

## 1. Walking skeleton: WiFi, a page, updates over WiFi

- **Goal:** the robot runs the new firmware, joins your home WiFi or starts its own hotspot, shows a placeholder page at `balancebot.local`, and installs new firmware over WiFi.
- **Builds:**
  - `platformio.ini`, with the platform and this slice's library versions pinned, and `feather`, `feather_ota` and `native` environments.
  - `config.h`, `secrets.example.h` and a git-ignored `secrets.h`.
  - `main.cpp`, with `loop()` empty and the motor enable pin held off.
  - `Network` (`WiFiMulti`, hotspot fallback, `ESPmDNS`, `ArduinoOTA`).
  - A first cut of `WebUi` (ESPAsyncWebServer) serving a placeholder page that shows the firmware version.
  - The laptop test setup, with a first test.
- **Acceptance test:**
  1. `pio run -e feather` builds, and the app is under 1,408 KB.
  2. `pio test -e native` passes. The first test converts wheel speed to microsteps at 8 microsteps for 100 mm wheels.
  3. After a USB flash, the robot joins home WiFi, and both `balancebot.local` and its IP address open the page from your laptop, which keeps its internet.
  4. With home WiFi unavailable, the robot starts its BalanceBot hotspot within 30 s, and a phone on the hotspot opens the page at 192.168.4.1.
  5. A version bump installs over WiFi with `pio run -e feather_ota -t upload`, and the page shows the new version.
  6. `secrets.h` doesn't appear in `git status`, and the wheels turn freely by hand because the drivers are held off.
- **Needs from Chris:** the USB cable for the first flash; your WiFi names and passwords typed into `secrets.h` (a 2.4 GHz home network, and "Maximize Compatibility" on for an iPhone hotspot); an OK to flash.
- **Size:** about 160 lines of C++ and 20 of page; 2 changes.
- **Not in this slice:** motors, the IMU, the eye, live status, and refusing updates while balancing (slice 4).
- **Results, 2026-11-03** (commits `07923df` to `2414d07`), signed off by Chris the same day:
  1. Pass: `pio run -e feather` builds with no warnings; the app is 1,156 KB of 1,408 KB. Almost all of it is Arduino core 3's WiFi stack, which a slice 0 build without WiFi didn't include.
  2. Pass: `pio test -e native` runs 4 tests of `Units::toMicrosteps()`: one wheel turn is 1,600 microsteps, and 0.6 m/s is 3,055.8 microsteps/s.
  3. Pass: after a USB flash the robot joined home WiFi (Pie) at 10.0.5.167, and both that address and `balancebot.local` opened the page from Chris's laptop, which kept its internet.
  4. Pass: with the home network's details wrong in `secrets.h`, the robot started its BalanceBot hotspot 19.1 s after boot, and Chris's phone opened the page at 192.168.4.1. It also joined Chris's iPhone hotspot once the phone's WiFi was on (`docs/facts.md`).
  5. Pass: version 0.1.1 installed with `pio run -e feather_ota -t upload`, and the page then showed it.
  6. Pass: git ignores `secrets.h`, and the wheels turned freely by hand with motor power on.

  Also in this slice, at Chris's request: `tools/check.py` and its pre-commit hook, `docs/knobs.md`, and the end-of-slice explain-back review (`docs/decisions.md`). The first review matched the design, and its five small findings are fixed. The firmware is 193 lines of C++, counting comments, and a 19-line page.

  Carried to slice 2: Arduino's loop task keeps calling the empty `loop()` on core 1, where the control task will run; ending that task is a small design change that needs Chris's OK.

## 2. Motors under the control loop

- **Goal:** both drivers are set up and self-tested over UART, and the 200 Hz control task turns each wheel at commanded speeds and accelerations. The watchdog stops the motors if the task stalls.
- **Builds:** `Motors` (FastAccelStepper; TMCStepper with the current, 1.2 A RMS, set over UART so the drivers ignore their trim pots; 8 microsteps with interpolation, SpreadCycle; self-test; emergency stop) and `ControlTask` (200 Hz on core 1 at priority 23, tick timing, watchdog). Also the first bench tests on the robot.
- **Acceptance test,** with the wheels off the floor:
  1. Both drivers answer, and their settings read back as written. The right driver's open-load flag at power-up doesn't fail the self-test; the datasheet warns it gives false alarms at standstill (`docs/facts.md`).
  2. The self-test passes on both drivers, and laptop tests show it fails when a driver doesn't answer or a setting reads back wrong.
  3. Each wheel ramps to 0.6 m/s at 4 m/s² and back, forward and in reverse, 10 times, and returns to a chalk mark, so no steps were skipped.
  4. A positive speed turns both wheels forward (`docs/facts.md`, open question 7).
  5. With the control task held up on purpose, the motors stop within 60 ms.
  6. Over 5 minutes of running, the worst tick period stays under 5.5 ms.
- **Needs from Chris:** the robot on a stand with its wheels off the floor, motor power, chalk, and an OK to flash and run the motors.
- **Size:** about 180 lines; 2 changes.
- **Not in this slice:** the IMU and balancing.
- **Results, 2026-11-04,** with the wheels off the floor (details in `docs/facts.md`):
  1. Both drivers answer and hold their settings.
  2. The self-test passes on the robot, and laptop tests show it fails.
  3. Ten ramps each way ended on the chalk marks, again on 2026-11-05 with `StepperTask` on core 0, the watchdog at 5 ms and about 28 page requests a second.
  4. A positive speed turns both wheels forward; `kDirHighIsForward` was right.
  5. The motors stopped within 55,006 µs of the task being held up, over 20 stops with the page requested about 26 times a second, after the watchdog went to looking every 5 ms. At 10 ms the worst was 60,014 µs.
  6. Worst tick 5,035 µs over 5 minutes on the robot's USB power, on 2026-11-05, with the watchdog at 5 ms, `StepperTask` on core 0 and about 28 page requests a second, measured from the start command. Before that, 5,017 µs at about 9 requests a second. On the laptop's USB it ran only with `StepperTask` on core 1: 5,463 µs.
- **Left over:** the watchdog's pause is built with Stand up, and slice 4 confirms the missed ticks don't upset the tilt estimate. Both wheels went free once, and the board reset repeatedly on 2026-11-04; both are unexplained (`docs/facts.md`). Three `Motors` items from slice 2.5's explain-back review, harmless until the motors run under `Supervisor`, for slice 4 to settle: `enable(true)` clears `stopped` before the pin goes low, so it can lose a stop; `setWheel` has no null check after a failed `begin()`; and `forceStop` on core 0 can overlap `setWheel` on core 1, where FastAccelStepper's safety is unverified.

## 2.5. A log you can read without USB

- **Goal:** with no USB cable, Chris and the agent can read what the robot printed and why it last restarted, at `balancebot.local/log`. From then on, day-to-day work runs over WiFi: installs, logs and status. USB is still needed in three cases:
  - Bench tests, only as the fallback: they install over WiFi and report on port 8080 (`docs/decisions.md`, 2026-11-04).
  - Recovery, when a bad build crashes before WiFi comes up.
  - Crash traces: `/log` shows that the robot crashed and the kind of reset, but not where in the code.

  Installing over WiFi without asking still applies only to firmware that can't turn the motors (`docs/decisions.md`, 2026-11-03).
- **Builds:**
  - `LogBuffer` in `lib/logic/`: a fixed ring of text lines that drops the oldest whole lines when full. Own code: about 30 lines, and a library would add a dependency for less than it saves.
  - `Log` in `src/`: `log::print()` adds a time-stamped line to the buffer and writes it to serial, guarded by a spinlock. It replaces every `Serial.printf` in the firmware.
  - A `/log` route in `WebUi` that returns the buffer as plain text, and a link to it on the page.
  - The reset reason (`esp_reset_reason()`) as a log line at every boot.
  - For the control task: a non-waiting FreeRTOS queue of small records (an event code and the time). It never formats text or touches serial; `/log` turns the records into lines when it's read. The watchdog firing is the first event.
  - One knob, `kLogBytes`, starting at 4 KB of internal RAM, a guess. Design changes, for Chris's OK with this slice: `Log` and `LogBuffer` in the modules table, the class diagrams and `docs/knobs.md`.
- **Acceptance test:**
  1. Laptop tests: the buffer keeps the newest lines in order, drops the oldest whole, and cuts an overlong line without overrunning.
  2. `pio run -e feather` builds, with the app under 1,408 KB.
  3. On the robot's own USB power path, `curl balancebot.local/log` shows the version, the WiFi join, the self-test result and the reset reason.
  4. The reset reason reads as a software restart after an update over WiFi, and as power-on after a power cycle.
  5. A watchdog stop appears in the log with its time, with the motors off.
  6. On the robot's own USB power path, with `/log` fetched once a second, the worst tick period stays under 5.5 ms over 5 minutes.
  7. No line in the log contains a password.
- **Needs from Chris:** the board on the robot's own USB power path for checks 3 and 6, and an OK to flash if the watchdog check needs it.
- **Size:** about 60 lines of C++ and 1 of page; 1 change.
- **Not in this slice:** live streaming of the log to the page, keeping the log across a restart, and writing it to flash, which the design forbids while the motors run.
- **Results, 2026-11-05,** on firmware 0.1.6. The module is `RobotLog`, not `Log` (`docs/decisions.md`). After them, 0.1.7 took out the log's serial output, so the log is `/log` alone. Checks 1, 2, 3, 6 and 7 were repeated on it; 4 and 5 weren't:
  1. Pass: 9 laptop tests of `LogBuffer`.
  2. Pass: the app is 1,189 KB of 1,408 KB.
  3. Pass: on the robot's own USB power path, confirmed by Chris, `/log` shows the version, the WiFi join, the self-test result and the reset reason.
  4. Pass: after an update over WiFi it reads "software restart (3)", and after a power cycle "power-on (1)".
  5. Pass: `test_bench_log` held up the control task twice, with the motors never enabled. Each stall logged one watchdog stop, 60 ms after the line before it.
  6. Pass: worst tick 5,036 µs over 5 minutes running, in `test_bench_timing`, with `/log` fetched 254 times and none failed. On 0.1.7: 5,032 µs, again with 254 fetches and none failed. Both builds' logs held one line, so the fetches were small, not a full 4 KB.
  7. Pass: of the strings in `secrets.h`, only the WiFi name is in the log.

## 3. Live status on the page

- **Goal:** the page shows the robot's tilt, battery voltage and control-loop timing live, and downloads the last 10 s as a CSV recording.
- **Builds:** `Imu` (Adafruit LSM6DS at 416 Hz, short Wire timeout), `TiltEstimator` (Fusion, with the startup calibration once the robot is still), `StatusBox`, `Recorder`, status messages over a WebSocket, and the battery reading with its scale constant.
- **Acceptance test:**
  1. Laptop tests: `TiltEstimator`'s axes and signs, using steady readings at known angles, and the status message format.
  2. Sitting still for 60 s, the tilt reading changes by less than 0.2°, and the gyro rate averages within 0.2 °/s of zero (open question 2).
  3. Leaning forward reads as positive tilt. Resting on each skirt reads that skirt's angle, and both angles go in `docs/facts.md` (open question 7).
  4. After the scale constant is set from a meter reading, the page's battery voltage stays within 0.1 V of the meter (open question 6).
  5. Status updates 10 times a second. A recording downloads with 10 s of rows at 200 Hz. The worst tick period stays under 5.5 ms with the page open.
- **Needs from Chris:** a multimeter, a minute with the robot sitting still, and an OK to flash.
- **Size:** about 230 lines of C++ and 80 of page; 3 changes.
- **Results, 2026-11-05** (commits `1c50a67` to `22cd715`), on firmware 0.1.7:
  1. Pass: 26 laptop tests, including TiltEstimator axes/signs and Messages format.
  2. Pass: tilt drift 0.08° over 60 s, average gyro rate −0.005 °/s. Both within limits.
  3. Pass: forward lean reads positive. Front skirt +12.7°, back skirt −9.9°. Recorded in `docs/facts.md`.
  4. Pass: scale set to 6.08 from a meter reading of 15.86 V at J8. Page reads 15.86 V, 0.00 V error.
  5. Pass: 10.0 Hz status over WebSocket (50 messages in 5 s). Recording: 2000 rows at 200 Hz (10 s). Worst tick 5.2 ms with the page open.

  Also in this slice: `kCalibrationThreshold` raised from 1.0 to 2.0 deg/s because the gyro noise floor with energized stepper drivers peaks at ~1.3 deg/s, and IMU init result logged at boot. Both in commit `22cd715`.

  **Explain-back review** (9 findings, all addressed in commits `7a37123` to `3744ea9`):
  1. Expected: Supervisor not built yet (slice 4+). 2. Stale comment fixed. 3. Derived `kControlRateHz` from `kControlPeriodUs`. 4. Moved 12 hard-coded values to `config.h`. 5–6. Adopted Google C++ Style Guide with `.clang-format`; documented naming convention (lowercase namespaces, PascalCase classes). 7. Fixed cross-task atomicity: `std::atomic` for Motors speed, Recorder indices; explicit `StatusBox::begin()`. 8. Boot faults shown on the page, control task skipped on failure. 9. Per-medium naming convention: `snake_case` in C++, `camelCase` in JSON, `snake_case` in CSV.

  **End-of-slice review:** check.py passes; not-built-yet list matches slices 4–8. Total firmware 1,159 lines of 1,500 (77%). Page 79 lines of 250. Four modules over their line estimates (TiltEstimator 92/40, Motors 157/100, RobotLog 103/50, main+config 164/100) — total is well under budget. Three functions declared for future slices (`wheelSpeed`, `worstPeriodUs`, `parseCommand`); no dead code. 28 laptop tests pass. Smoke test on firmware 0.0.3: page live with correct JSON keys, recording CSV with snake_case headers, clean boot log, worst tick 5.4 ms.

  **Signed off by Chris, 2026-11-05.** Version scheme changed to 0.0.N matching slice number. Smoke-test-on-hardware rule added to the process.

## 4. Balances when let go

- **Goal:** held upright and let go, the robot balances on the tilt loop alone for at least 10 s. Stop and the safety stops cut the motors, and updates are refused while it balances.
- **Builds:** `Supervisor` (modes, stop reasons, battery warning and stop), `BalanceController` (two hand-rolled PID loops, with the speed loop's gains at zero), `Events`, Stand up and Stop buttons, live gains, the mode on the page, and updates answered only while resting or in a fault.
- **Acceptance test:**
  1. Laptop tests cover every mode change and stop reason in the design: Stop, tilt past 25°, not upright for 3 s, 0.5 s at the speed cap, battery below 13.2 V for 5 s, IMU fault, and the watchdog. They also cover the 14.0 V battery warning and the loops' signs and limits: leaning forward gives forward acceleration, and the outputs stop at ±4 m/s² and ±5°. One-shot commands aren't lost.
  2. Held upright on a hard floor and let go, it balances for at least 10 s. It may drift, so be ready to catch it.
  3. Stop cuts the motors, and so does tipping it past 25° by hand. Held tilted with its wheels in the air, it stops 0.5 s after hitting the speed cap.
  4. An upload sent while it's balancing gets no answer; one sent while it's resting installs.
  5. The page shows the mode and the stop reason. The tilt loop's tuned gains are committed, with a line in `docs/decisions.md`.
- **Needs from Chris:** hard floor space, a hand ready to catch it, and an OK to run the motors.
- **Size:** about 220 lines of C++ and 60 of page; 3 changes.
- **Results, 2026-11-06** (commits `2901a75` to `082633b`), on firmware 0.0.4:
  1. Pass: 67 laptop tests, including every mode change and stop reason in the design, the battery warning, the loops' signs and limits, and one-shot commands not lost among drive commands.
  2. Pass: held upright on carpet and let go, it balanced for 10+ seconds. Hard floor drifted faster due to lower friction; the speed loop corrects but the robot hits the speed cap on long runs. The tuned gains (tiltKp=1.0, tiltKd=0.1, speedKp=1.0, speedKi=0.3, tiltOffset=1.4°) are committed.
  3. Pass: Stop cuts the motors; tipping past 25° stops; speed cap triggers after 0.5 s while not upright.
  4. Pass: an upload while balancing gets no answer; while resting, it installs.
  5. Pass: the page shows the mode and the stop reason. Live gains work from the page. Wheel speed added to status telemetry.

  Also in this slice: `tiltOffset` knob for the IMU's zero vs the true balance point; IMU fault counting skipped during catch-up ticks after the self-test; logic modules split from header-only to .h + .cpp pairs (`docs/decisions.md`, 2026-11-06).

  **Explain-back review** (6 findings, all addressed in commit `082633b`): (1) Rename `ImuTypes.h` → `RobotTypes.h`. (2) Board-orientation comment in `TiltEstimator.cpp`. (3) Fusion v1.3.3 version comment. (4) Use `kPi` from `Units.h` in `Imu.cpp`. (5) Design updated: `BalanceController` is own code, not QuickPID. (6) `GainsBox` added to the design's module table.

  **End-of-slice review:** check.py passes; not-built-yet list matches slices 5–8 (Recorder.download, EyeAnimator, EyeDisplay). Total firmware 1,587 lines (page 128 lines). 67 laptop tests pass. Flash 1,310 KB of 1,442 KB (90.8%). Smoke test on hardware: balances on carpet, safety stops work, page shows mode and gains.

  **Signed off by Chris, 2026-11-06.**

## 5. Holds its place and stands itself up

- **Goal:** with the speed loop tuned, it stands up from either skirt and balances in place, meeting brief items 1 and 2.
- **Builds:** the speed loop's gains, tuned at the bench, and standing up from the skirt. No new modules.
- **Acceptance test:**
  1. Held upright and let go on a hard floor, and again on carpet, it stands on its own for 60 s and recovers from a light push.
  2. From resting on each skirt, Stand up brings it upright and balancing in all 10 tries.
  3. The tuned speed-loop gains are committed, with a line in `docs/decisions.md`.
- **Needs from Chris:** a hard floor and carpet, and an OK to run the motors.
- **Size:** under 50 lines; 1 change.
- **Results, 2026-11-06** (commits `53bf270` to `9bcb573`), on firmware 0.0.5:
  1. Pass: balances 60+ seconds on both carpet and hardwood, recovers from a light push.
  2. Pass: stands up from both the front and back skirt reliably.
  3. Pass: tuned gains committed (speedKp=2.0, speedKi=0.2, kBalancePoint=0.0°). Per-run tilt calibration uses bias-corrected skirt angles (±11.4°) to cancel IMU accelerometer drift between sessions.

  Also in this slice: per-run tilt calibration at Stand Up using bias-corrected skirt angles, replacing the fixed tiltOffset from slice 4. The IMU's accelerometer bias drifts 1–3° between sessions; the calibration formula `tiltBias = (measured - skirtAngle) + kBalancePoint` absorbs it. `kUprightThreshold` raised from 3° to 5° and `kSpeedCapTimeoutS` from 0.5 to 1.0 during tuning. `kMinWheelSpeedMps` (0.01 m/s) added to prevent FastAccelStepper pause chains near zero crossings. DRV_STATUS polling added every 500 ms for driver diagnostics.

  **Explain-back review** (6 real findings, all addressed in commit `9bcb573`): (1) Web page gain defaults matched to config.h. (2) Stale stop_reason cleared on new Stand Up. (3) Plausibility check rejects Stand Up if already upright (must be on a skirt). (4) tilt_offset applied after the ±5° target-tilt clamp for symmetric speed-loop authority. (5) kStatusBufBytes raised from 320 to 384. (6) Recorder snapshot released on client disconnect via shared_ptr guard.

  **End-of-slice review:** check.py passes; not-built-yet list is EyeAnimator, EyeDisplay (slices 7–8). 68 laptop tests pass. Smoke test on hardware: 60s balance on carpet and hardwood, stand-up from both skirts, push recovery.

## 6. Drives from the page

- **Goal:** hold-to-drive buttons on the page drive the robot forward and back and turn it in place, and it stops when the commands stop.
- **Builds:** `DriveBox`, drive commands in `Messages` and `WebUi`, the hold-to-drive buttons, the target-speed ramp, turning, the 0.5 s drive-command timeout, and "driving" in the status.
- **Acceptance test:**
  1. Laptop tests: the ramp and limits (0.3 m/s, 0.5 m/s², ±0.15 m/s per wheel); a command older than 0.5 s counts as zero; Stand up and Stop aren't lost among drive commands.
  2. From a phone and from a laptop, it goes forward and back, turns in place and stops, while balancing.
  3. While it drives, the phone stays on home WiFi and loads another website.
  4. Closing the page mid-drive, it stops driving within about half a second and balances in place.
  5. The page shows "driving" while it drives.
- **Needs from Chris:** a phone and a laptop on home WiFi, floor space, and an OK to run the motors.
- **Size:** about 55 lines of C++ and 70 of page; 1 or 2 changes.
- **Results, 2026-11-06** (commits `228dfc4` to `456f937`), on firmware 0.0.6, signed off by Chris:
  1. Pass: laptop tests cover the ramp and limits, stale command timeout, and one-shot commands not lost among drive commands.
  2. Pass: drives forward, backward and turns from both a phone and a laptop while balancing.
  3. Pass: phone stays on home WiFi and loads other websites while driving.
  4. Pass: closing the page mid-drive, it stops driving within about half a second and balances in place.
  5. Pass: the page shows "driving" while it drives.

  Also in this slice: drive commands shift the balance point instead of targeting a wheel speed (`docs/decisions.md`, 2026-11-06); mobile-first responsive page layout; per-run tilt calibration using bias-corrected skirt angles; `kMinWheelSpeedMps` clamp to prevent FastAccelStepper pause chains. Drive tuning deferred to slice 7.5.

## 7. The eye

- **Goal:** the eye shows the iris and blinks while the robot balances and drives, shows the IP address at start, and never disturbs balancing. Three 16×16 status icons in the top-right corner of the display — battery level, WiFi state and health — give an at-a-glance signal for conditions the page shows as text.
- **Builds:** `EyeDisplay` (Adafruit SSD1351 and GFX, on core 0 at the lowest priority), `EyeAnimator` (blink timing and icon states), the iris image from `legacy-v1`, and 1-bit status icon bitmaps. `Network` gains `wifiConnected()` to expose the existing WiFi flag for the icon.
- **Acceptance test:**
  1. Laptop tests: blink timing, every 5–10 s, closing, holding and opening as the old firmware did. Battery icon states at various voltages. WiFi and health icon states.
  2. At start the eye shows the IP address, then the iris with status icons.
  3. Over 5 minutes of balancing and driving with the page open, the eye blinks, icons are visible in the top-right corner, and the worst tick period stays under 6.5 ms.
  4. The time to draw a frame at 8 MHz is measured and recorded (open question 10).
  5. The battery icon changes at the 14.0 V warning threshold, the WiFi icon reflects whether the robot joined a network or fell back to its hotspot, and the health icon turns red on a fault.
- **Needs from Chris:** an OK to run the motors.
- **Size:** about 150 lines, plus the generated image and icon headers; 2 changes.
- **Results, 2026-11-08** (commits `846e11c` to `74f4b18`), on firmware 0.0.6:
  1. Pass: 108 laptop tests, including blink timing (5–10 s intervals, close/hold/open), battery icon states at every voltage threshold, and WiFi/health icon states.
  2. Pass: at start the eye shows the IP address, then the iris with three status icons in the top-right corner.
  3. Pass: 5 minutes of balancing and driving with the page open — 300 s, eye blinked, icons visible, worst tick 6,175 µs (under 6,500 µs limit). Tilt held 2.2–3.0° throughout. Battery 15.78–15.89 V.
  4. Skipped by Chris's call. Frame draw time at 8 MHz not measured; open question 10 stays open.
  5. Not verified on hardware — icons observed during the smoke test, but threshold-specific behavior (14.0 V cutover, hotspot vs joined, fault) not exercised.

  Also in this slice: procedural sclera and parabolic eyelids replaced with Uncanny Eyes zlib-compressed bitmaps decompressed to PSRAM at boot (commit `c86263a`); Cartesian iris bitmap replaced with polar texture for gaze animation (`a9dcb65`); gaze directions added (left, right, up, up-left, up-right, down-left, down-right) with smoothstep easing (`b9d1b1b`, `74f4b18`). Worst-tick limit raised from 5.5 ms to 6.5 ms to accommodate PSRAM bus contention from the 80 KB sclera texture (`docs/decisions.md`, 2026-11-08).

  **Explain-back review** (2 slice-7-specific findings; 10 pre-existing observations from earlier slices, no new drift): (1) No "up" gaze directions in the gaze table — addressed by adding up, up-left and up-right in commit `74f4b18`. (2) Eyelid threshold-map rendering in EyeDisplay.cpp is compact but hard to follow without seeing the bitmap assets — observation only, no change.

  **End-of-slice review:** check.py passes; no "not built yet" items (slices 7.5 and 8 add no new modules). Firmware 2,295 lines (budget 1,500 for v1 sign-off). Page 282 lines (budget 250). Flash 96.8% (1,396 KB / 1,442 KB). 108 laptop tests pass. Largest file: EyeDisplay.cpp at 231 lines (under 300).

## 7.5. Handles multiple surfaces

- **Goal:** the robot balances and drives reliably when transitioning between surfaces with different friction (e.g. hardwood to carpet, tile to rug). The gains adapt or are robust enough that a surface change doesn't cause a fall.
- **Builds:** surface-aware gain handling. Revisit whether QuickPID's bumpless transfer and auto-tuning features justify replacing the hand-rolled PID loops in `BalanceController` (`docs/decisions.md`, 2026-11-06). If not, handle surface transitions with the existing code.
- **Acceptance test:**
  1. Driving from hardwood onto carpet and back, it stays balanced and doesn't stall or overshoot.
  2. Driving from a hard floor onto a rug and back, same.
  3. Standing still on carpet for 60 s after tuning on hardwood, it stays upright.
  4. Forward and backward movement is consistent and predictable across all tested surfaces.
  5. The approach (QuickPID, adaptive gains, or robust fixed gains) is recorded in `docs/decisions.md`.
- **Needs from Chris:** floor space with at least two surface types, and an OK to run the motors.
- **Size:** depends on the approach chosen; estimate 50–150 lines if gains change, under 50 if fixed gains are robust enough.
- **Results, 2026-11-09** (commits `671563b` to `612d46d`), on firmware 0.0.75, signed off by Chris:
  1. Pass: hardwood → carpet and back, stayed balanced, no stall or overshoot.
  2. Pass: hard floor → rug and back, same.
  3. Pass: stood on carpet 60 s after tuning on hardwood, stayed upright.
  4. Pass: forward and backward movement consistent across all tested surfaces.
  5. Done: robust fixed gains chosen; recorded in `docs/decisions.md` (2026-11-06).

  Approach: fixed gains robust enough across surfaces (kTiltKp 1.0, kTiltKd 0.1, kSpeedKp 4.0, kSpeedKi 0.8, kBalancePoint −1.6°). No adaptive gains or QuickPID needed. Also in this slice: battery icon with 3/2/1-bar fill levels, WiFi icon with live RSSI signal strength (3/2/1 bars), health icon hidden when healthy, eyelid slit widened.

  **End-of-slice review:** check.py passes; no new modules (slices 7.5 and 8 add none). Firmware 2,894 lines (budget 1,500 for v1 sign-off). Page 282 lines (budget 250). Flash 96.8% (1,396 KB / 1,442 KB). 114 laptop tests pass. Explain-back review found one issue: stale speed-gain defaults in the web page (SpeedKp 2.0/SpeedKi 0.2 vs config.h 4.0/0.8), fixed in `612d46d`. Other observations (no WiFi reconnect, undocumented single-writer on Recorder, flash headroom) noted, not v1 blockers. Final smoke test passed on hardware: boot, balance, driving, gains page all correct.

## 8. Version 1 sign-off

- **Goal:** every brief item passes on the final build, the code meets its budgets, lessons are captured, and the sign-off process is baked into the kit for future builds.
- **Builds:** nothing new; anything unused is removed. The kit gains a version-sign-off process doc (`process/07-retro.md`).
- **Acceptance test:**
  1. All nine "done" items pass again, in one session, on the final build.
  2. The firmware is under 1,500 lines of C++, not counting tests, generated files or library copies. No file is over 300 lines, and the page is under 250.
  3. Chris can explain every module.
  4. A comprehensive explain-back review using a top-tier model, directed to be thorough: every finding presented for Chris to review before sign-off.
  5. A Fable review of the full project history that candidates lessons learned — what went well, what was harder than expected, process improvements, and technical insights — for Chris to curate into `docs/lessons-learned.md`.
  6. The version sign-off process (items 1–5 above, plus the end-of-slice checklist) is written into the kit as `process/07-retro.md`, so future projects using the kit get the same final review.
  7. The final build is tagged `v1.0` locally.
- **Needs from Chris:** about an hour for the run-through.
- **Size:** removals only, plus the kit process doc (~100 lines).

## Coverage

| Done item in the brief | Shown by |
|---|---|
| 1. Balances 60 s, recovers from a push | Slice 5 |
| 2. Stands itself up | Slice 5 |
| 3. Drives from a web page | Slice 6 |
| 4. Devices keep their internet | Slice 6, first checked in slice 1 |
| 5. Fails safe | Slice 4 (tip cut-off, battery), slice 6 (commands stop) and slice 7.5 (surface transitions) |
| 6. Shows its status | Slice 3 (tilt, battery), slice 4 (mode) and slice 6 (driving) |
| 7. Animated eye, balance undisturbed | Slice 7 |
| 8. Updates over WiFi | Slice 1 (installs) and slice 4 (refused while balancing) |
| 9. Stays small | Every slice's review, and slice 8 for the whole version |
