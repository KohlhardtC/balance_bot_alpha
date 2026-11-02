# Design: simple-balance-bot, version 1

Status: draft for Chris's review, 2026-11-02. It meets `docs/brief.md` with the hardware in `docs/facts.md`. Items marked *Proposed* need your yes or no. Why the controller works, and what the simulation shows, is in `docs/controller.md`.

## Approach

- **Core 1 only balances:** a 200 Hz control task at the top priority there, plus the step timer. WiFi, the page, updates and the eye run on core 0, and reach the control task only through two one-slot mailboxes that never make it wait.
- **The controller sets wheel acceleration, not speed,** from tilt, tilt rate, wheel position and wheel speed. Steppers deliver acceleration directly, and the same controller stands the robot up from its skirt. This answers brief risk 1.
- **SI units inside.** Only `Motors` converts to microsteps, so the gains keep their meaning if the microstep setting changes (`docs/facts.md`, open question 8).
- **Logic apart from hardware.** The estimator, controller, supervisor, eye animation and message parsing are plain C++ without Arduino headers, tested on the laptop, including a closed-loop test against a model of the robot.
- **Arduino on PlatformIO, pinned** to what the legacy firmware built with: `espressif32@7.0.1` (Arduino core 2.0.17) and `partitions-4MB-tinyuf2.csv`, whose two 1,408 KB app slots allow updates over WiFi.

## Modules

| Module | Owns | Does | Lines |
|---|---|---|---|
| *Logic, in `lib/logic/`* | | | |
| `TiltEstimator` | gyro bias, tilt | Calibrates the gyro once the robot is still. Complementary filter that first subtracts the commanded acceleration from the accelerometer. | 60 |
| `BalanceController` | gains, limits, speed command, targets | Wheel acceleration from four errors, built up into wheel speeds, plus turning. | 80 |
| `Supervisor` | mode, stop reason, timers, battery average | The modes and cut-offs below, the 0.5 s drive-command timeout, the battery warning. | 120 |
| `EyeAnimator` | blink timing | What the eye shows, from the time and the robot's status. | 60 |
| `Messages` | — | Parses commands from the page and formats the status sent back. | 50 |
| *Hardware and tasks, in `src/`* | | | |
| `ControlTask` | the 200 Hz task | One tick, as in the sequence diagram; measures its own timing. | 120 |
| `Imu` | I2C bus | LSM6DSOX registers, read directly: 416 Hz, ±4 g, ±500 °/s. | 50 |
| `Motors` | the drivers' UART, enable pin | Sets up and self-tests both TMC2209s; converts m/s to step rates; wheel position from steps sent. | 140 |
| `PulseStepper` | step timer | From `legacy-v1` (*Proposed*): a 20 µs timer makes the steps, and cuts the motor enable if not fed for 50 ms. | 210 |
| `Mailboxes` | `CommandBox`, `StatusBox` | One slot each, latest value wins, writers never wait. | 40 |
| `Network` | WiFi, mDNS, updates | Joins known WiFi, else starts the hotspot; answers to `balancebot.local`; updates only while resting. | 90 |
| `WebUi` | HTTP server, WebSocket | Serves the page; commands in, status out 10 times a second. | 90 |
| `EyeDisplay` | SPI bus, frame buffer | Draws the eye; shows the IP address at start. | 80 |
| `main.cpp`, `config.h` | pins, constants | Wires the modules together and starts the tasks. | 100 |
| | | **Total, estimated** | **~1,290** |

```mermaid
classDiagram
    direction TB
    class ControlTask {
        <<core 1, 200 Hz>>
        +start()
        -tick()
        -worstPeriodUs
    }
    class TiltEstimator {
        <<logic>>
        +calibrate(ImuSample s) bool
        +update(ImuSample s, float accelCommanded, float dt) Tilt
        -gyroBias
        -angle
    }
    class Supervisor {
        <<logic>>
        +update(SupervisorInput in, float dt) Decision
        +mode() Mode
        +stopReason() StopReason
    }
    class BalanceController {
        <<logic>>
        +reset(float wheelPosition)
        +update(Tilt t, float wheelPosition, Drive d, float dt) WheelSpeeds
        -gains
        -speedCommand
        -targetPosition
    }
    class Imu {
        <<hardware>>
        +begin() bool
        +read() ImuSample
    }
    class Motors {
        <<hardware>>
        +begin() bool
        +selfTest() bool
        +enable(bool on)
        +setSpeeds(WheelSpeeds w)
        +wheelPosition() float
    }
    class PulseStepper {
        <<hardware, from legacy-v1>>
        +setSpeed(float stepsPerSecond)
        +currentPosition() int32_t
    }
    class CommandBox {
        <<mailbox>>
        +put(Command c)
        +take() Command
    }
    class StatusBox {
        <<mailbox>>
        +put(Status s)
        +latest() Status
    }
    class Network {
        <<core 0>>
        +begin()
        +ipAddress() IPAddress
    }
    class WebUi {
        <<core 0>>
        +begin()
    }
    class Messages {
        <<logic>>
        +parse(text) Command
        +format(Status s) text
    }
    class EyeDisplay {
        <<core 0, lowest priority>>
        +begin()
        -drawTask()
    }
    class EyeAnimator {
        <<logic>>
        +frame(uint32_t ms, Status s) EyeFrame
    }
    ControlTask --> Imu
    ControlTask --> TiltEstimator
    ControlTask --> Supervisor
    ControlTask --> BalanceController
    ControlTask --> Motors
    Motors --> PulseStepper
    ControlTask ..> CommandBox : take
    ControlTask ..> StatusBox : put
    WebUi ..> CommandBox : put
    WebUi ..> StatusBox : latest
    WebUi --> Messages
    Network ..> CommandBox : update starting
    Network ..> StatusBox : resting?
    EyeDisplay ..> StatusBox : latest
    EyeDisplay --> EyeAnimator
```

## Modes

```mermaid
stateDiagram-v2
    [*] --> Starting
    Starting --> Resting : gyro calibrated while still
    Resting --> Balancing : Stand up, if the battery is OK and the motors pass their check
    Balancing --> Resting : Stop
    Balancing --> Resting : tilt past 25°
    Balancing --> Resting : not upright for 3 s
    Balancing --> Resting : battery too low
    Balancing --> Resting : step watchdog tripped
    Resting --> Updating : firmware upload starts
    Updating --> [*] : restart
```

- **Resting** (the page's "stopped") is the only mode that accepts Stand up, a firmware update, or anything else that writes flash.
- **Balancing** includes driving. A drive command older than 0.5 s counts as zero, so the robot stops and balances in place. If it lands on its skirt, it tries to stand back up and gives up after 3 s.
- **Stand up** first runs `Motors::selfTest()`: both drivers must answer over UART, and each one's step counter must move when stepped. That catches the driver that once ignored STEP until a power cycle.

## Timing

```mermaid
sequenceDiagram
    participant RTOS as FreeRTOS
    participant C as ControlTask
    participant I as Imu
    participant E as TiltEstimator
    participant S as Supervisor
    participant B as BalanceController
    participant M as Motors
    participant X as Mailboxes
    RTOS->>C: wake every 5 ms (vTaskDelayUntil)
    C->>I: read() gyro and accel, about 0.4 ms of I2C
    C->>X: take the newest command, if any
    C->>E: update(sample, acceleration commanded last tick)
    E-->>C: tilt, tilt rate
    C->>S: update(tilt, battery, command and its age, watchdog)
    S-->>C: mode, drive command
    alt Balancing
        C->>B: update(tilt, wheel position, drive command)
        B-->>C: left and right wheel speeds
        C->>M: setSpeeds(), which also feeds the step watchdog
    else motors off
        C->>M: enable(false)
    end
    C->>X: put status, including tick timing
    Note over M: The step timer keeps stepping at the last rates between ticks.
```

- **The control task waits only for its tick and its own I2C read.** Its work stays under 1 ms. It shares no lock with core 0 and never touches the network, the display, the UART or flash.
- **Nothing writes flash while the motors run,** because a flash write stalls both cores. Updates happen only in Resting, WiFi doesn't save credentials, and nothing else is saved at runtime.
- **If the control task stalls anyway,** the step timer cuts the motors after 50 ms and the robot drops onto its skirt.
- **Other rates:** IMU sampling 416 Hz (the old firmware used 208 Hz); battery 10 Hz, averaged over 5 s; status to the page 10 Hz; drive commands 20 Hz while a control is held; eye frames only when the picture changes (a full frame takes about 33 ms at 8 MHz, calculated).

## Controller

**Wheel acceleration = 1.36 × tilt + 0.20 × tilt rate + 7.5 × (position − target) + 12.8 × (speed − target speed)**

That's in m/s², with tilt in degrees, tilt rate in °/s, position in metres and speed in m/s. The acceleration is limited to ±4 m/s², and the wheel speed it builds up to ±0.6 m/s. Driving moves the targets; turning adds a speed difference between the wheels. The gains come from the measured robot through `tools/balance_sim.py`, not from tuning.

In the simulation it stands up from the rear skirt (−7°) in 0.5 s and from ±10° in about 1 s, in all 324 combinations of the values we had to guess, using at most 0.16 N·m per motor. `docs/controller.md` has the details, including why the old controller couldn't work.

## How the brief is met

| Done item | Delivered by | Shown by |
|---|---|---|
| 1. Balances 60 s, recovers from a push | `BalanceController`, `TiltEstimator` | Laptop: the closed-loop test holds 60 s and recovers from a 40 °/s push. Robot: 60 s on a hard floor and on carpet, then a light push. |
| 2. Stands itself up | the same controller, `Supervisor` | Laptop: stand-ups from −7° and ±10°. Robot: 10 stand-ups from each skirt. |
| 3. Drives from a web page | `WebUi`, `Messages`, `BalanceController` | Laptop: command parsing and drive shaping. Robot: forward, back, turn in place and stop, from a phone and from a laptop. |
| 4. Devices keep their internet | `Network` | A phone on home WiFi drives the robot and loads another website. |
| 5. Fails safe | `Supervisor`, the step watchdog | Laptop: when commands stop, driving stops within 0.5 s; tilt past 25° turns the motors off; battery thresholds. Robot: close the page mid-drive. |
| 6. Shows its status | `StatusBox`, `WebUi` | The page shows tilt, battery voltage and mode, live. |
| 7. Animated eye, balance undisturbed | `EyeAnimator`, `EyeDisplay` on core 0 | The worst control tick period stays under 5.5 ms while the eye blinks and the page streams. |
| 8. Updates over WiFi | `Network` | An update installs while resting and is refused while balancing. |
| 9. Stays small | [Budgets](#budgets) | Line counts at every slice review; `pio test -e native` runs the logic tests. |

## Risks

Brief risk 1 is resolved on paper (`docs/controller.md`). The old controller tied tilt to wheel speed, which can't hold the robot upright whatever the gains, and its tilt filter read the robot's own acceleration as tilt. Two parts stay open until the bench:

- **Torque margin.** The motor model is unknown. Before the first balance attempt, wind a string on a wheel and lift 400 g (0.2 N·m) at 2 turns a second without skipping. If the motors fall short, you choose between a lower acceleration limit (2 m/s² still stands it up in the simulation) and more motor current.
- **IMU drift** (open question 2). The first slice's acceptance test is the 60 s stationary check.

The design also settles open question 9 (the current is set over UART, so the trim pot stops mattering) and open question 10 (the eye runs on the other core, and its acceptance test measures the control timing).

## Choices to make

All *Proposed*.

1. **Carry over `PulseStepper`** from `legacy-v1`: 213 lines with a laptop test, and its step counts matched the old telemetry. The alternative, the FastAccelStepper library, times steps more precisely but is new to this robot. A yes gets its line in `docs/decisions.md`.
2. **Reuse the iris image** and the old blink timing. The image is art, and its generated header doesn't count toward the line budget.
3. **Libraries.** Keep TMCStepper and Adafruit SSD1351 with GFX, which worked on this robot. Add ESPAsyncWebServer and AsyncTCP (ESP32Async, whose current release supports Arduino core 2.x) for the page's WebSocket; the built-in server with the page polling needs no new library but drives more jerkily. Drop Adafruit AHRS, LSM6DS, LIS3MDL and AccelStepper. On the laptop only: Unity for tests and numpy for the simulation.
4. **Stand up and Stop are buttons on the page.** The brief doesn't say what starts a stand-up.
5. **A trial recorder,** which the brief doesn't mention: the last 10 s of every tick kept in RAM (64 KB) and downloaded from the page as a CSV file. Bench runs can then be debugged by hypothesis and compared with the simulation. About 60 lines.
6. **No settings stored on the robot.** Changing a gain means a commit and an update over WiFi, about a minute. That avoids flash writes and runtime knobs, at the cost of slower tuning at the bench.
7. **New credentials** in a git-ignored `include/secrets.h`, with a committed `secrets.example.h`.
8. **The starting values below.**

## Parameters

| Parameter | Starts at | Source |
|---|---|---|
| *Balance (7)* | | |
| Gains: tilt, tilt rate, position, speed | 1.36, 0.20, 7.5, 12.8 | Calculated by `tools/balance_sim.py` |
| Acceleration limit | 4 m/s² | Simulation: 2–6 m/s² all stand up. The torque check sets it. |
| Wheel speed limit | 0.6 m/s | Under the old cap of 0.69 m/s (3,500 microsteps/s), which was only tested unloaded |
| Tilt filter time constant | 1 s | Simulation: 0.3–3 s all work |
| *Driving (3)* | | |
| Top speed, speed ramp, turning | 0.3 m/s, 0.5 m/s², ±0.15 m/s per wheel | Starting guesses, raised at the bench |
| *Safety (5)* | | |
| Drive-command timeout | 0.5 s | Brief |
| Tilt cut-off | 25° | Beyond the skirt's ±10°: it has fallen over or been picked up |
| Upright timeout | 3 s, within 3° | The simulation is upright within 1.1 s |
| Battery warning, stop | 14.0 V, 13.2 V | 3.5 and 3.3 V a cell for the 4S Li-ion pack, averaged over 5 s |
| *Motors (3)* | | |
| Microsteps, current, chopper mode | 8 with interpolation, 1.2 A RMS, SpreadCycle | The old firmware's values; SpreadCycle measured better (`docs/facts.md`) |
| *Measured once (2)* | | |
| Battery scale | — | A meter reading; fixes the 0.35 V error (open question 6) |
| IMU mounting offset | — | Average tilt reading while balancing in place (`docs/controller.md`) |

## Budgets

| Signal | Limit |
|---|---|
| Firmware: C++, not counting tests or generated files | ~1,500 lines (brief); estimated ~1,290, or ~1,350 with the recorder |
| The page: HTML, CSS and JavaScript | ~250 lines |
| Lines per file / per change | ~300 / ~150 |
| Tunable parameters per subsystem | 7 (kit default ~10) |
| Control tick | work under 1 ms; worst period under 5.5 ms, shown on the page |
| Flash / RAM | app under 1,408 KB / eye frame 32 KB and recorder 64 KB in internal RAM |

## Build and test

- **Layout:** `lib/logic/` (no Arduino headers), `src/` (hardware and tasks), `src/web/index.html` (embedded at build with `board_build.embed_txtfiles`), `test/` (laptop tests), `tools/balance_sim.py`.
- **Build:** `pio run -e feather` · **Update over WiFi:** `pio run -e feather_ota -t upload`
- **Test:** `pio test -e native` · **Simulation:** `python3 tools/balance_sim.py` (needs numpy)
