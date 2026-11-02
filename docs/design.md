# Design: simple-balance-bot, version 1

Status: second draft for Chris's review, 2026-11-02. It meets `docs/brief.md` with the hardware in `docs/facts.md`. Items marked *Proposed* need your yes or no. Click any diagram to open it full size.

## Approach

- **Built on proven parts** (kit rule 3). Each module below names the library or published algorithm it uses, and the few pieces of our own code say why.
- **The controller is B-ROBOT EVO2's:** two PID loops in cascade, the structure JJRobots' open-source stepper balancing robot uses. A speed PI loop sets the target tilt, and a tilt PD loop's output is added to the wheel speed every tick. Both loops are QuickPID, and the tilt estimate comes from x-io's Fusion library.
- **Core 1 only balances:** a 200 Hz control task at the top priority there, with the step pulses made in hardware. WiFi, the page, updates and the eye run on core 0, and reach the control task only through two one-slot FreeRTOS mailboxes that never make it wait.
- **SI units inside.** Only `Motors` converts to steps, so the gains keep their meaning if the microstep setting changes (`docs/facts.md`, open question 8).
- **Logic apart from hardware.** The supervisor, the loops' wiring, the eye animation and message handling are plain C++ with tests on the laptop.
- **Arduino core 3 on PlatformIO,** through the pioarduino platform, because the current FastAccelStepper needs it (*Proposed*, choice 1). The legacy firmware used core 2.0.17.

## Modules

| Module | Owns | Does | Built on | Lines |
|---|---|---|---|---|
| *Logic, in `lib/logic/`* | | | | |
| `TiltEstimator` | filter state | Calibrates the gyro once the robot is still, then estimates tilt and tilt rate. | x-io **Fusion**: AHRS and gyro bias tracking | 40 |
| `BalanceController` | the two loops, limits | Speed PI sets the target tilt; tilt PD sets the acceleration. | **QuickPID** ×2, B-ROBOT EVO2's cascade | 50 |
| `Supervisor` | mode, stop reason, timers, battery average | The modes and cut-offs below, the 0.5 s drive-command timeout, the battery warning. | Own code: a four-mode state machine, too small and specific for a library | 120 |
| `EyeAnimator` | blink timer | What the eye shows, from the time and the robot's status. | Own code: the old firmware's blink. Robot-eye libraries draw cartoon eyes, not your iris image. | 60 |
| `Messages` | — | Commands from the page in, status out, as JSON. | **ArduinoJson** | 30 |
| *Hardware and tasks, in `src/`* | | | | |
| `ControlTask` | the 200 Hz task, timing stats | One tick, as in the sequence diagram. Stops the motors if a tick is 50 ms late. | FreeRTOS, esp_timer; the watchdog is own code (choice 3) | 120 |
| `Imu` | I2C bus | Gyro and accelerometer at 416 Hz, ±4 g, ±500 °/s. | **Adafruit LSM6DS**, which worked in `legacy-v1` | 30 |
| `Motors` | drivers' UART, step and enable pins | Sets up and self-tests both TMC2209s; makes the steps in hardware; reports wheel speed. | **FastAccelStepper**, **TMCStepper** | 100 |
| `Mailboxes` | `CommandBox`, `StatusBox` | Latest value wins; writers never wait. | FreeRTOS one-slot queues | 20 |
| `Network` | WiFi, mDNS, updates | Joins known WiFi, else starts the hotspot; answers to `balancebot.local`; takes updates only while resting. | Arduino core: `WiFiMulti`, `ESPmDNS`, `ArduinoOTA` | 70 |
| `WebUi` | HTTP server, WebSocket | Serves the page; commands in, status out 10 times a second. | **ESPAsyncWebServer**, AsyncTCP | 70 |
| `EyeDisplay` | SPI bus, frame buffer | Draws the eye; shows the IP address at start. | **Adafruit SSD1351**, Adafruit GFX, which worked in `legacy-v1` | 70 |
| `main.cpp`, `config.h` | pins, constants | Wires the modules together and starts the tasks. | Arduino core | 100 |
| | | | **Total, estimated** | **~880** |

**Balancing, on core 1:**

[![Class diagram of the balancing modules on core 1 and the libraries they use](diagrams/balancing.svg)](diagrams/balancing.svg)

<details><summary>Diagram source (Mermaid)</summary>

<!-- diagram: balancing -->
```mermaid
classDiagram
    direction LR
    class ControlTask {
        <<core 1, 200 Hz>>
        +start()
        -tick()
        -watchdog()
        -worstPeriodUs
    }
    class Imu {
        +begin() bool
        +read() ImuSample
    }
    class TiltEstimator {
        +calibrate(ImuSample s) bool
        +update(ImuSample s) Tilt
    }
    class Supervisor {
        +update(SupervisorInput in) Decision
        +mode() Mode
        +stopReason() StopReason
    }
    class BalanceController {
        +reset()
        +update(Tilt t, float wheelSpeed, Drive d) float
        -speedLoop
        -tiltLoop
    }
    class Motors {
        +begin() bool
        +selfTest() bool
        +enable(bool on)
        +drive(float accel, float turn)
        +wheelSpeed() float
    }
    class Adafruit_LSM6DS {
        <<library>>
    }
    class Fusion {
        <<library>>
        AHRS
        gyro bias
    }
    class QuickPID {
        <<library>>
    }
    class FastAccelStepper {
        <<library>>
    }
    class TMCStepper {
        <<library>>
    }
    ControlTask --> Imu
    ControlTask --> TiltEstimator
    ControlTask --> Supervisor
    ControlTask --> BalanceController
    ControlTask --> Motors
    Imu --> Adafruit_LSM6DS
    TiltEstimator --> Fusion
    BalanceController --> QuickPID : speed PI, tilt PD
    Motors --> FastAccelStepper : steps
    Motors --> TMCStepper : driver setup
```

</details>

**The page, network and eye, on core 0:**

[![Class diagram of the page, network and eye modules on core 0 and the libraries they use](diagrams/page-network-eye.svg)](diagrams/page-network-eye.svg)

<details><summary>Diagram source (Mermaid)</summary>

<!-- diagram: page-network-eye -->
```mermaid
classDiagram
    direction LR
    class WebUi {
        <<core 0>>
        +begin()
    }
    class Network {
        <<core 0>>
        +begin()
        +ipAddress()
    }
    class EyeDisplay {
        <<core 0, lowest priority>>
        +begin()
        -drawTask()
    }
    class Messages {
        +parseCommand(json) Command
        +formatStatus(Status s) json
    }
    class EyeAnimator {
        +frame(uint32_t ms, Status s) EyeFrame
    }
    class ESPAsyncWebServer {
        <<library>>
    }
    class ArduinoJson {
        <<library>>
    }
    class ArduinoCore {
        <<built in>>
        WiFiMulti
        ESPmDNS
        ArduinoOTA
    }
    class Adafruit_SSD1351 {
        <<library>>
    }
    WebUi --> Messages
    WebUi --> ESPAsyncWebServer
    Messages --> ArduinoJson
    Network --> ArduinoCore
    EyeDisplay --> EyeAnimator
    EyeDisplay --> Adafruit_SSD1351
```

</details>

**How the two cores exchange data:**

[![Class diagram of the two mailboxes between the core 0 modules and the control task](diagrams/mailboxes.svg)](diagrams/mailboxes.svg)

<details><summary>Diagram source (Mermaid)</summary>

<!-- diagram: mailboxes -->
```mermaid
classDiagram
    direction LR
    class WebUi {
        <<core 0>>
    }
    class Network {
        <<core 0>>
    }
    class EyeDisplay {
        <<core 0>>
    }
    class CommandBox {
        <<FreeRTOS mailbox>>
        +put(Command c)
        +take() Command
    }
    class StatusBox {
        <<FreeRTOS mailbox>>
        +put(Status s)
        +latest() Status
    }
    class ControlTask {
        <<core 1>>
    }
    WebUi ..> CommandBox : commands
    Network ..> CommandBox : update starting
    WebUi ..> StatusBox : reads
    Network ..> StatusBox : reads mode
    EyeDisplay ..> StatusBox : reads
    CommandBox <.. ControlTask : takes
    StatusBox <.. ControlTask : writes
```

</details>

## Modes

[![State diagram of the four modes: Starting, Resting, Balancing, Updating](diagrams/modes.svg)](diagrams/modes.svg)

<details><summary>Diagram source (Mermaid)</summary>

<!-- diagram: modes -->
```mermaid
stateDiagram-v2
    [*] --> Starting
    Starting --> Resting : still, gyro calibrated
    Resting --> Balancing : Stand up, if battery OK<br/>and motors pass their check
    Balancing --> Resting : Stop, tilt past 25°,<br/>not upright for 3 s,<br/>battery too low, or watchdog
    Resting --> Updating : firmware upload starts
    Updating --> [*] : restart
```

</details>

- **Resting** (the page's "stopped") is the only mode that accepts Stand up, a firmware update, or anything else that writes flash.
- **Balancing** includes driving. A drive command older than 0.5 s counts as zero, so the robot stops and balances in place. If it lands on its skirt, it tries to stand back up and gives up after 3 s.
- **Stand up** first runs `Motors::selfTest()`: both drivers must answer over UART, and each one's step counter must move when stepped. That catches the driver that once ignored STEP until a power cycle (`docs/facts.md`).

## Timing

[![Sequence diagram of one 5 ms control tick](diagrams/control-tick.svg)](diagrams/control-tick.svg)

<details><summary>Diagram source (Mermaid)</summary>

<!-- diagram: control-tick -->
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
    C->>I: read() gyro and accel over I2C
    C->>X: take the newest command, if any
    C->>E: update(sample)
    E-->>C: tilt, tilt rate (Fusion)
    C->>S: update(tilt, battery, command and its age)
    S-->>C: mode, drive command
    alt Balancing
        C->>B: update(tilt, wheel speed, drive command)
        Note over B: speed PI sets the target tilt, tilt PD sets the acceleration (QuickPID)
        B-->>C: acceleration
        C->>M: drive(acceleration, turn)
    else motors off
        C->>M: enable(false)
    end
    C->>X: put status, including tick timing
    Note over M: FastAccelStepper keeps making steps in hardware between ticks.
    Note over C: A 10 ms timer stops the motors if no tick has run for 50 ms.
```

</details>

- **The control task waits only for its tick and its own I2C read,** and its work stays under 1 ms. It shares no lock with core 0 and never touches the network, the display, the UART or flash.
- **Nothing writes flash while the motors run,** because a flash write stalls both cores. Updates happen only in Resting, WiFi doesn't save credentials, and nothing else is saved at runtime.
- **Other rates:** IMU sampling 416 Hz (the old firmware used 208 Hz); battery 10 Hz, averaged over 5 s; status to the page 10 Hz; drive commands 20 Hz while a control is held; eye frames only when the picture changes (a full frame takes about 33 ms at 8 MHz, calculated).

## Controller

- **Speed loop (PI):** target tilt = Kp × (target speed − speed) + Ki × the sum of that error over time. Too slow, lean forward; too fast, lean back. The sum works out to the distance from where the robot should be, so it holds its place when stopped.
- **Tilt loop (PD):** acceleration = Kp × (tilt − target tilt) + Kd × how fast the tilt is changing.
- **The tilt loop's output is added to the wheel speed every tick,** so it acts as an acceleration. B-ROBOT's code says so in a comment. In your old firmware, the PID's output was the wheel speed itself; that's the one structural difference.
- **QuickPID settings:** timer mode at 200 Hz, derivative on measurement, anti-windup, and output limits of ±8° target tilt and ±4 m/s². The wheel speed is capped at ±0.6 m/s.
- **Driving** moves the target speed, ramped at 0.5 m/s². **Turning** adds a speed difference between the wheels. **Standing up** is the same loops starting from the skirt's tilt.
- **Gains are tuned on the bench,** in the usual order for a cascade: the tilt loop first with the speed loop off (raise Kp until it catches a lean, then add Kd until the wobble dies), then the speed loop. Each change and its reason go in `docs/decisions.md`.
- **Tilt estimate:** Fusion's AHRS with its suggested settings (gain 0.5, acceleration rejection 10°, 5 s recovery) and its gyro bias tracker. The tracker starts from the gyro's average over a second of stillness at start, a standard calibration that the old firmware's never checked for stillness. Fusion's acceleration rejection keeps the robot's own accelerations from reading as tilt.

## How the brief is met

| Done item | Delivered by | Shown by |
|---|---|---|
| 1. Balances 60 s, recovers from a push | `BalanceController`, `TiltEstimator` | Laptop: the loops' wiring, signs and limits. Robot: 60 s on a hard floor and on carpet, then a light push. |
| 2. Stands itself up | the same loops, `Supervisor` | Laptop: stand-up and give-up timing. Robot: 10 stand-ups from each skirt. |
| 3. Drives from a web page | `WebUi`, `Messages`, `BalanceController` | Laptop: command handling and drive ramps. Robot: forward, back, turn in place and stop, from a phone and from a laptop. |
| 4. Devices keep their internet | `Network` | A phone on home WiFi drives the robot and loads another website. |
| 5. Fails safe | `Supervisor`, the watchdog | Laptop: when commands stop, driving stops within 0.5 s; tilt past 25° turns the motors off; battery thresholds. Robot: close the page mid-drive. |
| 6. Shows its status | `StatusBox`, `WebUi` | The page shows tilt, battery voltage and mode, live. |
| 7. Animated eye, balance undisturbed | `EyeAnimator`, `EyeDisplay` on core 0 | The worst control tick period stays under 5.5 ms while the eye blinks and the page streams. |
| 8. Updates over WiFi | `Network` | An update installs while resting and is refused while balancing. |
| 9. Stays small | [Budgets](#budgets) | Line counts at every slice review; `pio test -e native` runs the logic tests. |

## Risks

None: the brief lists none since 2026-11-02 (`docs/decisions.md`). In Chris's view the old firmware's main problem was code too complex to debug, which this design answers with small modules on proven libraries.

## Choices to make

All *Proposed*.

1. **Steps from FastAccelStepper, on Arduino core 3.** It's a widely used library that makes the steps in hardware, with a constant-acceleration mode that fits the tilt loop's output. Its current release needs Arduino core 3.1 or later, so this also moves from the legacy's core 2.0.17 to the pioarduino platform, which ESPAsyncWebServer's install instructions also use. The first slice confirms that everything builds and the motors step. The alternative is to carry over `PulseStepper` from `legacy-v1`: 213 lines of our own code with a laptop test, proven on this robot, on core 2.0.17.
2. **Libraries,** each needing your OK: QuickPID, x-io Fusion (plain C, kept as a pinned copy in `lib/` since it isn't in PlatformIO's registry), Adafruit LSM6DS, TMCStepper (if it won't build on core 3, the maintained janelia-arduino TMC2209 library instead), ArduinoJson, ESPAsyncWebServer with AsyncTCP, and Adafruit SSD1351 with GFX. On the laptop only: Unity for tests, and mermaid-cli for the diagram images. Dropped from the old firmware: Adafruit AHRS (Fusion replaces it), LIS3MDL (the magnetometer isn't used) and AccelStepper.
3. **Own code, and why.** `Supervisor` and `EyeAnimator`, as in the table. The control watchdog, about 15 lines: FastAccelStepper keeps running at its last command, so something has to stop it if the control task stalls.
4. **Reuse the iris image** from `legacy-v1`. Its generated header doesn't count toward the line budget.
5. **Stand up and Stop are buttons on the page.** The brief doesn't say what starts a stand-up.
6. **Live gains for bench tuning:** the page can change the four loop gains while you test. Nothing is saved, so the robot restarts with the gains in `config.h`, and values you settle on get committed. About 40 lines. Without it, each change is a commit and an update over WiFi, about a minute.
7. **A trial recorder:** the last 10 s of every tick kept in RAM (64 KB) and downloaded from the page as a CSV file, so you can see what happened in a trial instead of guessing. About 60 lines.
8. **New credentials** in a git-ignored `include/secrets.h`, with a committed `secrets.example.h`.
9. **The starting values below.**

## Parameters

| Parameter | Starts at | Source |
|---|---|---|
| *Balance (7)* | | |
| Tilt loop Kp | about 1 m/s² per degree | Physics: it must exceed g, about 0.17 m/s² per degree, to catch a lean at all. Tuned on the bench. |
| Tilt loop Kd | 0, raised until the wobble dies | Bench |
| Speed loop Kp, Ki | 0 (loop off), raised once the tilt loop works | Bench |
| Target tilt limit | ±8° | Starting guess, inside the skirt's ±10°; B-ROBOT limits its target angle the same way |
| Acceleration limit | 4 m/s² | Starting guess; the motor bring-up test checks the motors manage it without skipping |
| Wheel speed limit | 0.6 m/s | Under the old cap of 0.69 m/s (3,500 microsteps/s), which was only tested unloaded |
| *Tilt estimate (3)* | | |
| Fusion gain, acceleration rejection, recovery time | 0.5, 10°, 5 s | Fusion's suggested values |
| *Driving (3)* | | |
| Top speed, speed ramp, turning | 0.3 m/s, 0.5 m/s², ±0.15 m/s per wheel | Starting guesses, raised at the bench |
| *Safety (5)* | | |
| Drive-command timeout | 0.5 s | Brief |
| Tilt cut-off | 25° | Beyond the skirt's ±10°: it has fallen over or been picked up |
| Upright timeout | 3 s, within 3° | Starting guess; the stand-up test checks it |
| Battery warning, stop | 14.0 V, 13.2 V | 3.5 and 3.3 V a cell for the 4S Li-ion pack, averaged over 5 s |
| *Motors (3)* | | |
| Microsteps, current, chopper mode | 8 with interpolation, 1.2 A RMS, SpreadCycle | The old firmware's values; SpreadCycle measured better (`docs/facts.md`) |
| *Measured once (1)* | | |
| Battery scale | — | A meter reading; fixes the 0.35 V error (open question 6) |

## Budgets

| Signal | Limit |
|---|---|
| Firmware: C++, not counting tests, generated files or library copies | ~1,500 lines (brief); estimated ~880, or ~980 with live gains and the recorder |
| The page: HTML, CSS and JavaScript | ~250 lines |
| Lines per file / per change | ~300 / ~150 |
| Tunable parameters per subsystem | 7 (kit default ~10) |
| Control tick | work under 1 ms; worst period under 5.5 ms, shown on the page |
| Flash / RAM | app under 1,408 KB / eye frame 32 KB and recorder 64 KB in internal RAM |

## Build and test

- **Layout:** `lib/logic/` (no Arduino headers), `lib/Fusion/` (pinned copy), `src/` (hardware and tasks), `src/web/index.html` (embedded at build with `board_build.embed_txtfiles`), `test/` (laptop tests), `docs/diagrams/` (generated images).
- **Build:** `pio run -e feather` · **Update over WiFi:** `pio run -e feather_ota -t upload`
- **Test:** `pio test -e native`
- **Diagram images:** `python3 tools/render_diagrams.py`, after any diagram change (needs Node)
