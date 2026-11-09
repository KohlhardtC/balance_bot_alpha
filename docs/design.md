# Design: simple-balance-bot, version 1

Status: approved by Chris, 2026-11-02, with the fresh-eyes review's fixes added the same day (`docs/decisions.md`). Changes from here on need his OK and a line in `docs/decisions.md`. Click any diagram to open it full size.

## Approach

- **Built on proven parts** (kit rule 3). Each module below names the library or published algorithm it uses, and the few pieces of our own code say why.
- **The controller is B-ROBOT EVO2's:** two PID loops in cascade, the structure JJRobots' open-source stepper balancing robot uses. A speed PI loop sets the target tilt, and a tilt PD loop's output is added to the wheel speed every tick. Both loops are hand-rolled PID controllers (small enough that a library adds more than it saves), and the tilt estimate comes from x-io's Fusion library.
- **Core 1 only balances:** a 200 Hz control task pinned to core 1, with the step pulses made in hardware. WiFi, the page, updates and the eye run as tasks pinned to core 0. Data crosses between the cores only through FreeRTOS objects that never make the control task wait: mailboxes (one-slot queues that keep only the latest value) for drive commands and status, and an event group for one-shot commands such as Stand up.
- **SI units inside.** Only `Motors` converts to steps, so the gains keep their meaning if the microstep setting changes (`docs/facts.md`, open question 8).
- **Logic apart from hardware.** The supervisor, the loops' wiring, the eye animation and message handling are plain C++ with tests on the laptop.
- **Arduino core 3.1 or later on PlatformIO,** through the pioarduino platform, because the current FastAccelStepper needs it. The legacy firmware used core 2.0.17.

## Modules

| Module | Owns | Does | Built on | Lines |
|---|---|---|---|---|
| *Logic, in `lib/logic/`* | | | | |
| `TiltEstimator` | filter state | Calibrates the gyro once the robot is still, then estimates tilt and tilt rate. | x-io **Fusion**: AHRS and gyro bias tracking | 40 |
| `BalanceController` | the two loops, limits | Speed PI sets the target tilt; tilt PD sets the acceleration. | Own code: two PID loops matching B-ROBOT EVO2's cascade, small enough that a library adds more than it saves | 50 |
| `Supervisor` | mode, stop reason, timers, battery average | The modes and stop reasons below, the 0.5 s drive-command timeout, the battery warning. | Own code: a five-mode state machine, too small and specific for a library | 120 |
| `EyeAnimator` | blink timer, icon states | What the eye and status icons show, from the time and the robot's status: blink timing, battery level, WiFi state, and fault indicator. | Own code: the old firmware's blink plus icon logic. Robot-eye libraries draw cartoon eyes, not your iris image. | 70 |
| `Messages` | — | Commands from the page in, status out, as JSON. | **ArduinoJson** | 30 |
| `Units` | — | Converts metres, m/s and m/s² to microsteps, for `Motors` alone. | Own code: one formula, 200 full steps × microsteps per wheel circumference | 20 |
| `LogBuffer` | the log's text | Keeps the newest whole lines in a fixed block of memory, dropping the oldest and cutting an overlong line. | Own code: about 30 lines, and a library would add a dependency for less than it saves | 30 |
| *Hardware and tasks, in `src/`* | | | | |
| `ControlTask` | the 200 Hz task, timing stats, status LED | One tick, as in the sequence diagram. Reads the battery every 20th tick (GPIO 8 is on ADC1, which WiFi doesn't use). Lights the LED while the motors are on. A watchdog stops the motors if a tick is 50 ms late. | FreeRTOS, esp_timer; the watchdog is own code (choice 3) | 120 |
| `Imu` | I2C bus | Gyro and accelerometer at 416 Hz, ±4 g, ±500 °/s. A failed read, or no new sample for 3 ticks, is a fault. | **Adafruit LSM6DS**, which worked in `legacy-v1` | 40 |
| `Motors` | drivers' UART, step pins, enable pin | Sets up and self-tests both TMC2209s over UART, only while the motors are off. Makes the steps in hardware, reports wheel speed, polls DRV_STATUS for thermal faults while balancing, and stops at once on request. | **FastAccelStepper**, **TMCStepper** | 110 |
| `Mailboxes` | `DriveBox`, `Events`, `GainsBox`, `StatusBox` | Latest drive command, gains and status; one-shot commands as flags that stay set until taken. Writers never wait. | FreeRTOS one-slot queues and an event group | 40 |
| `Recorder` | a 600 KB ring buffer in PSRAM | Keeps the last 60 s of balancing ticks (tilt, accel, steer, per-motor positions and speeds, step-generation diagnostics, DRV_STATUS thermal/current fields); records only while balancing so the buffer freezes when balancing ends. The page downloads it as a chunked CSV. | `heap_caps_malloc` (PSRAM) | 60 |
| `RobotLog` | the `LogBuffer`, its spinlock, the event queue | `print()` adds a time-stamped line; the log doesn't write to serial. `event()` queues a small record without waiting or formatting, for the watchdog and later the control task. `text()` turns queued records into lines and returns the log for `/log`. Named `RobotLog` because `log` clashes with `log()` from `math.h`. | FreeRTOS queue, a spinlock | 50 |
| `Network` | WiFi, mDNS, updates | Joins known WiFi, else starts the hotspot; answers to `balancebot.local`; answers an upload only while resting or in a fault. `wifiConnected()` tells the eye whether it joined a network. | Arduino core: `WiFiMulti`, `ESPmDNS`, `ArduinoOTA` | 80 |
| `WebUi` | HTTP server, WebSocket | Serves the page; commands and live gains in, status out 10 times a second. | **ESPAsyncWebServer**, AsyncTCP | 90 |
| `EyeDisplay` | SPI bus, frame buffer | Draws the eye with status icons; shows the IP address at start. Reads status from `StatusBox` and WiFi state from `Network`. | **Adafruit SSD1351**, Adafruit GFX, which worked in `legacy-v1` | 70 |
| `main.cpp`, `config.h` | pins, constants | Wires the modules together and starts the tasks. | Arduino core | 100 |
| | | | **Total, estimated** | **~1,090** |

**Balancing, on core 1:**

[![Class diagram of the balancing modules on core 1 and the libraries they use](diagrams/balancing.svg)](diagrams/balancing.svg)

<details><summary>Diagram source (Mermaid)</summary>

<!-- diagram: balancing -->
```mermaid
classDiagram
    direction LR
    class ControlTask {
        <<core 1, 200 Hz>>
        +start(onTick)
        +worstPeriodUs() uint32_t
        -tick()
        -watchdog()
    }
    class Imu {
        +begin() bool
        +read(ImuSample s) bool
    }
    class TiltEstimator {
        +calibrate(ImuSample s) bool
        +update(ImuSample s) Tilt
    }
    class Supervisor {
        +Supervisor(SupervisorConfig cfg)
        +update(SupervisorInput in) Decision
        +mode() Mode
        +stopReason() StopReason
    }
    class BalanceController {
        +reset()
        +update(Tilt t, float wheelSpeed, Drive d) float
        +setGains(Gains g)
        -speedLoop
        -tiltLoop
    }
    class Motors {
        +begin() bool
        +selfTest() bool
        +enable(bool on)
        +drive(float accel, float turn)
        +emergencyStop()
        +wheelSpeed() float
        +leftWheelSpeed() float
        +rightWheelSpeed() float
        +leftPosition() int32_t
        +rightPosition() int32_t
        +leftMoveResult() int8_t
        +rightMoveResult() int8_t
        +leftRunning() bool
        +rightRunning() bool
        +pollDriverStatus()
        +leftDriverStatus() DriverStatus
        +rightDriverStatus() DriverStatus
    }
    class Units {
        +toMicrosteps(float metres) float
    }
    class DriverCheck {
        +passed(Readback r) bool
    }
    class Adafruit_LSM6DS {
        <<library>>
    }
    class Fusion {
        <<library>>
        AHRS
        gyro bias
    }
    class FastAccelStepper {
        <<library>>
    }
    class TMCStepper {
        <<library>>
    }
    class esp_timer {
        <<built in>>
    }
    ControlTask --> Imu
    ControlTask --> TiltEstimator
    ControlTask --> Supervisor
    ControlTask --> BalanceController
    ControlTask --> Motors
    ControlTask --> esp_timer : watchdog
    Imu --> Adafruit_LSM6DS
    Imu --> Units : rad to deg
    TiltEstimator --> Fusion
    Motors --> FastAccelStepper : steps
    Motors --> TMCStepper : driver setup
    Motors --> Units : metres to microsteps
    Motors --> DriverCheck : self-test verdict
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
        +wifiConnected() bool
        +wifiRssi() int8_t
    }
    class EyeDisplay {
        <<core 0, lowest priority>>
        +begin(IPAddress ip)
        -drawTask()
    }
    class Messages {
        +parseCommand(json) Command
        +formatStatus(Status s) json
        +modeName(Mode m) char*
        +stopReasonName(StopReason r) char*
    }
    class EyeAnimator {
        +EyeAnimator(EyeAnimatorConfig cfg)
        +begin(uint32_t now_ms)
        +frame(uint32_t ms, Status s, int8_t wifi_rssi) EyeFrame
    }
    class RobotLog {
        +print(format)
        +event(LogEvent e)
        +text() String
    }
    class LogBuffer {
        +add(line)
        +text() string_view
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
    class esp_timer {
        <<built in>>
    }
    WebUi --> Messages
    WebUi --> ESPAsyncWebServer
    WebUi --> esp_timer : 10 Hz status
    Messages --> ArduinoJson
    Network --> ArduinoCore
    WebUi --> RobotLog : /log
    Network --> RobotLog : prints
    RobotLog --> LogBuffer
    EyeDisplay --> EyeAnimator
    EyeDisplay --> Adafruit_SSD1351
    EyeDisplay --> Network : wifi state
```

</details>

**How the two cores exchange data:**

[![Class diagram of the mailboxes, event group and recorder between the core 0 modules and the control task](diagrams/mailboxes.svg)](diagrams/mailboxes.svg)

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
    class DriveBox {
        <<FreeRTOS mailbox>>
        +begin()
        +put(Drive d)
        +latest() Drive
        +ageUs() uint32_t
    }
    class Events {
        <<FreeRTOS event group>>
        +begin()
        +raise(Event e)
        +take() EventSet
    }
    class GainsBox {
        <<FreeRTOS mailbox>>
        +begin()
        +put(Gains g)
        +latest() Gains
    }
    class StatusBox {
        <<FreeRTOS mailbox>>
        +begin()
        +put(Status s)
        +latest() Status
    }
    class Recorder {
        <<PSRAM ring buffer>>
        +begin()
        +append(Tick t)
        +snapshot() int
        +snapshotCount() int
        +snapshotTick(int i) Tick
        +snapshotRelease()
    }
    class ControlTask {
        <<core 1>>
    }
    class RobotLog {
        <<FreeRTOS queue>>
        +event(LogEvent e)
    }
    WebUi ..> DriveBox : drive
    WebUi ..> Events : stand up, stop, gains
    WebUi ..> GainsBox : gains values
    Network ..> Events : update starting
    WebUi ..> StatusBox : reads
    Network ..> StatusBox : reads mode
    GainsBox <.. ControlTask : reads
    EyeDisplay ..> StatusBox : reads
    WebUi ..> Recorder : chunked download via snapshot
    DriveBox <.. ControlTask : reads
    DriveBox ..> esp_timer : age
    Events <.. ControlTask : takes
    StatusBox <.. ControlTask : writes
    Recorder <.. ControlTask : appends (balancing only)
    RobotLog <.. ControlTask : watchdog stop
```

</details>

## Modes

[![State diagram of the five modes: Starting, Resting, Balancing, Updating and Fault](diagrams/modes.svg)](diagrams/modes.svg)

<details><summary>Diagram source (Mermaid)</summary>

<!-- diagram: modes -->
```mermaid
stateDiagram-v2
    [*] --> Starting
    Starting --> Resting : still, gyro calibrated
    Starting --> Fault : IMU or drivers don't answer
    Resting --> Balancing : Stand up, if battery OK<br/>and motors pass their check
    Resting --> Fault : motors fail their check
    Balancing --> Resting : Stop, tilt past 25°, not upright for 3 s,<br/>0.5 s at the speed cap, battery too low,<br/>or watchdog
    Balancing --> Fault : IMU fault
    Resting --> Updating : firmware upload starts
    Fault --> Updating : firmware upload starts
    Updating --> Resting : upload fails
    Updating --> [*] : restart
```

</details>

- **Resting** (the page's "stopped") is the only mode that accepts Stand up.
- **Balancing** includes driving. A drive command older than 0.5 s counts as zero, so the robot stops and balances in place. If it lands on its skirt it tries to stand back up, and gives up after 3 s, or after 0.5 s pinned at the speed cap, so a stuck robot can't drive off at full speed.
- **Fault** means something didn't answer: the IMU, a driver, or the self-test. The motors stay off and the page and eye show the reason. A power cycle clears it, since a restart over WiFi doesn't reset the drivers (`docs/facts.md`).
- **Updating:** `Network` answers an upload only while the status says Resting or Fault, so an upload sent while the robot balances goes unanswered. When one starts, its handler raises the update event and waits until the status shows Updating, with the motors off, before anything is written to flash.
- **Stand up** first runs `Motors::selfTest()` in the control task, while the motors are still off; it's the only time the control task uses the UART. Both drivers must answer and still hold their settings. It takes 32 ms (`docs/facts.md`), so the control task misses about six ticks and the watchdog is paused while it runs; that pause is built with Stand up. It sends no steps, so nothing at startup checks that the step signal reaches a driver (`docs/decisions.md`, 2026-11-04).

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
    C->>X: newest drive command, and any events
    opt every 20th tick
        C->>C: read the battery voltage (ADC1)
    end
    C->>E: update(sample)
    E-->>C: tilt, tilt rate (Fusion)
    C->>S: update(tilt, battery, drive and its age, events, faults)
    S-->>C: mode, drive command
    alt Stand up requested, motors still off
        C->>M: selfTest() over UART, 32 ms, watchdog paused
    else Balancing
        C->>B: update(tilt, wheel speed, drive command)
        Note over B: speed PI sets the target tilt, tilt PD sets the acceleration
        B-->>C: acceleration
        C->>M: drive(acceleration, turn)
    else motors off
        C->>M: enable(false)
    end
    C->>X: put status, including tick timing
    Note over M: FastAccelStepper keeps making steps in hardware between ticks.
    Note over C: A 5 ms timer stops the motors if no tick has run for 50 ms.
```

</details>

- **The control task waits only for its tick and its own I2C read,** with Wire's timeout set to a few milliseconds instead of the default 50 ms. Its work stays under 1 ms while balancing, except every 100th tick (~500 ms) when it reads one driver's DRV_STATUS over UART (~4 ms) to detect thermal faults. It never takes a blocking lock: the mailboxes and event group are guarded by a spinlock held for microseconds. It touches the UART for the self-test (motors off) and for periodic DRV_STATUS polling (while balancing), and never touches the network, the display or flash. **It never prints:** USB serial can block it. It and the watchdog report through `robotlog::event()`, which doesn't wait or format text; `/log` turns the records into lines when it's read, so they can sit out of order among other lines, each with its own time.
- **Nothing writes flash while the motors run.** A flash write stalls both cores and holds off most interrupts, so no watchdog could act during one; this rule is the protection. Updates happen only in Resting or Fault, `WiFi.persistent(false)` stops WiFi saving credentials, and the radio's calibration data is written only at first boot, during Starting.
- **The watchdog guards a stalled control task, not a stalled chip.** A 5 ms timer calls `Motors::emergencyStop()` if no tick has run for 50 ms, and logs one event per stall. `Motors` alone drives the enable pin.
- **Core placement is set, not assumed.** `setup()` ends Arduino's loop task. The control task is pinned to core 1 at priority 23, where the system's IPC task outranks it. The network, page and eye tasks are pinned to core 0, and AsyncTCP and Arduino's WiFi event task are built to run there (`CONFIG_ASYNC_TCP_RUNNING_CORE=0`, `ARDUINO_EVENT_RUNNING_CORE=0`). FastAccelStepper's own task, which only refills the step queues, is pinned to core 0 at priority 24, above WiFi, so nothing on core 1 but system tasks outranks the control task.
- **Core 1's allow-list:** the control task, and the system's `ipc1` and idle task, which must be there. Nothing else is pinned to core 1. Three system tasks are unpinned and can run on either core: `usbd` and `arduino_usb_events` at priority 24, and `Tmr Svc` at 1. They stay that way unless slice 2's check 6 shows harm (`docs/decisions.md`, 2026-11-04). Anything new on core 1 needs Chris's OK and a line here.
- **Other rates:** IMU sampling 416 Hz, so the sample read each tick is at most 2.4 ms old (4.8 ms at the old firmware's 208 Hz). Battery 10 Hz, averaged over 5 s. Status to the page 10 Hz; drive commands 20 Hz while a control is held. Eye frames only when the picture changes; a full frame takes about 33 ms at 8 MHz (calculated).

## Controller

- **Speed loop (PI):** target tilt = Kp × (target speed − body speed) + Ki × the sum of that error over time. Body speed = wheel speed + CoM height × tilt rate, so the loop reacts within one tick to a push or bump. Too slow, lean forward; too fast, lean back. The sum works out to the distance from where the robot should be, so it holds its place when stopped, and it also makes up for a slightly mis-mounted IMU.
- **Tilt loop (PD):** acceleration = Kp × (tilt − target tilt) + Kd × how fast the tilt is changing.
- **The tilt loop's output is added to the wheel speed every tick,** so it acts as an acceleration. B-ROBOT's code says so in a comment. Seen another way, that's a standard PID whose output is the wheel speed, with its I term doing most of the work. In your old firmware, the same kind of PID drove the wheel speed with Ki at 0.
- **PID settings:** 200 Hz; derivative on measurement, meaning the D term uses the change in tilt rather than the change in error; anti-windup; output limits of ±5° target tilt and ±4 m/s². The wheel speed is capped at ±0.6 m/s.
- **Driving** moves the target speed, ramped at 0.5 m/s². **Turning** adds a speed difference between the wheels. **Standing up** is the same loops starting from the skirt's tilt.
- **Gains are tuned on the bench,** in the usual order for a cascade: the tilt loop first with the speed loop off (raise Kp until it catches a lean, then add Kd until the wobble dies), then the speed loop. Each change and its reason go in `docs/decisions.md`.
- **Tilt estimate:** Fusion's AHRS with its suggested settings (gain 0.5, acceleration rejection 10°, 5 s recovery) and its gyro bias tracker. The tracker starts from the gyro's average over a second of stillness at start, the standard calibration, done only once the robot is still. Fusion's acceleration rejection keeps the robot's own accelerations from reading as tilt.

## How the brief is met

| Done item | Delivered by | Shown by |
|---|---|---|
| 1. Balances 60 s, recovers from a push | `BalanceController`, `TiltEstimator` | Laptop: the loops' wiring, signs and limits. Robot: 60 s on a hard floor and on carpet, then a light push. |
| 2. Stands itself up | the same loops, `Supervisor` | Laptop: stand-up and give-up timing. Robot: 10 stand-ups from each skirt. |
| 3. Drives from a web page | `WebUi`, `Messages`, `BalanceController` | Laptop: command handling and drive ramps. Robot: forward, back, turn in place and stop, from a phone and from a laptop. |
| 4. Devices keep their internet | `Network` | A phone on home WiFi drives the robot and loads another website. |
| 5. Fails safe | `Supervisor`, `Imu`, the watchdog | Laptop: when commands stop, driving stops within 0.5 s; tilt past 25°, 0.5 s at the speed cap and IMU faults turn the motors off; battery thresholds. Robot: close the page mid-drive. Below 13.2 V it stops balancing and refuses Stand up; the electronics still draw a little, and the BMS's own cut-off protects the cells after that. |
| 6. Shows its status | `StatusBox`, `WebUi` | The page shows tilt, battery voltage and mode, live. |
| 7. Animated eye, balance undisturbed | `EyeAnimator`, `EyeDisplay` on core 0 | The worst control tick period stays under 5.5 ms while the eye blinks and the page streams. |
| 8. Updates over WiFi | `Network` | An update installs while resting and goes unanswered while balancing. |
| 9. Stays small | [Budgets](#budgets) | Line counts at every slice review; `pio test -e native` runs the logic tests. |

## Risks

None: the brief lists none since 2026-11-02 (`docs/decisions.md`). In Chris's view the old firmware's main problem was code too complex to debug, which this design answers with small modules on proven libraries.

## Choices

Approved by Chris, 2026-11-02.

1. **Steps from FastAccelStepper, on Arduino core 3.** It's a widely used library that makes the steps in hardware, with a constant-acceleration mode that fits the tilt loop's output. Its current release needs Arduino core 3.1 or later, so the project moves from the legacy's core 2.0.17 to the pioarduino platform, which ESPAsyncWebServer's install instructions also use. The first slice confirms that everything builds and the motors step. `PulseStepper` stays in `legacy-v1` as the fallback.
2. **Libraries:** x-io Fusion v1.3.3 (plain C, kept as a pinned copy in `lib/` since it isn't in PlatformIO's registry; includes `FusionBias`, which was removed in the v2 rewrite), Adafruit LSM6DS, TMCStepper (if it won't build on core 3, the maintained janelia-arduino TMC2209 library instead), ArduinoJson, ESPAsyncWebServer with AsyncTCP, and Adafruit SSD1351 with GFX, all at exact versions pinned in `platformio.ini` in the first slice. On the laptop only: Unity for tests, and mermaid-cli for the diagram images. Dropped from the old firmware: Adafruit AHRS (Fusion replaces it), LIS3MDL (the magnetometer isn't used) and AccelStepper.
3. **Own code, and why.** `BalanceController` (two PID loops, small enough that a library adds more than it saves), `Supervisor` and `EyeAnimator`, as in the table. The control watchdog, about 15 lines: FastAccelStepper keeps running at its last command, so something has to stop it if the control task stalls.
4. **Reuse the iris image** from `legacy-v1`. Its generated header doesn't count toward the line budget.
5. **Stand up and Stop are buttons on the page.**
6. **Live gains for bench tuning:** the page can change the four loop gains while you test. Nothing is saved, so the robot restarts with the gains in `config.h`, and values you settle on get committed.
7. **A trial recorder:** the last 60 s of balancing ticks kept in PSRAM and downloaded from the page as a CSV file, so you can see what happened in a trial instead of guessing. Recording stops when balancing ends, preserving the data until downloaded.
8. **New credentials** in a git-ignored `include/secrets.h`, with a committed `secrets.example.h`.
9. **The starting values below.**

## Parameters

| Parameter | Starts at | Source |
|---|---|---|
| *Balance (7)* | | |
| Tilt loop Kp | about 1 m/s² per degree | Physics: it must exceed g, about 0.17 m/s² per degree, to catch a lean at all. Tuned on the bench. |
| Tilt loop Kd | 0, raised until the wobble dies | Bench |
| Speed loop Kp, Ki | 0 (loop off), raised once the tilt loop works | Bench |
| Target tilt limit | ±5° | Starting guess, inside the rear skirt's 7° so the speed loop never asks for a lean the skirt would stop; B-ROBOT limits its target angle the same way |
| Acceleration limit | 4 m/s² | Starting guess; the motor bring-up test checks the motors manage it without skipping |
| Wheel speed limit | 0.6 m/s | Under the old cap of 0.69 m/s (3,500 microsteps/s), which was only tested unloaded |
| *Tilt estimate (3)* | | |
| Fusion gain, acceleration rejection, recovery time | 0.5, 10°, 5 s | Fusion's suggested values |
| *Driving (3)* | | |
| Top speed, speed ramp, turning | 0.3 m/s, 0.5 m/s², ±0.15 m/s per wheel | Starting guesses, raised at the bench |
| *Safety (8)* | | |
| Drive-command timeout | 0.5 s | Brief |
| Tilt cut-off | 25° | Beyond the skirt angles in `docs/facts.md` (about 7–10°): it has fallen over or been picked up |
| Upright timeout | 3 s, within 3° | Starting guess; the stand-up test checks it |
| Speed-cap timeout | 0.5 s at the cap while not upright | Starting guess; limits a stuck robot to about 30 cm of travel |
| IMU fault | no new sample for 3 ticks (15 ms) | Starting guess |
| Battery warning, stop | 14.0 V, 13.2 V | Starting guesses at 3.5 and 3.3 V a cell for the 4S Li-ion pack, averaged over 5 s; the old firmware warned at 13.6 V |
| *Motors (3)* | | |
| Microsteps, current, chopper mode | 8 with interpolation, 1.2 A RMS, SpreadCycle | The old firmware's values; SpreadCycle measured better (`docs/facts.md`). The current is set over UART, so the drivers ignore their trim pots (`I_scale_analog` off, `pdn_disable` and `mstep_reg_select` on); the real current also depends on the 0.11 Ω sense resistor, which isn't confirmed. |
| *Measured once (1)* | | |
| Battery scale | — | A meter reading; fixes the 0.35 V error (open question 6) |

## Budgets

| Signal | Limit |
|---|---|
| Firmware: C++, not counting tests, generated files or library copies | ~1,500 lines (brief); estimated ~1,010 |
| The page: HTML, CSS and JavaScript | ~250 lines, budgeted apart from the brief's 1,500 by choice |
| Lines per file / per change | ~300 / ~250 |
| Tunable parameters per subsystem | ~10 (kit default); the most is safety's 8 |
| Control tick | work under 1 ms; worst period under 5.5 ms, shown on the page |
| Flash / RAM | app under 1,408 KB / eye frame 32 KB and log 4 KB in internal RAM, recorder 600 KB in PSRAM |

## Build and test

- **Layout:** `lib/logic/` (no Arduino headers), `lib/Fusion/` (pinned copy), `src/` (hardware and tasks), `src/web/index.html` (embedded at build with `board_build.embed_txtfiles`), `test/` (laptop tests), `docs/diagrams/` (generated images).
- **Prerequisite:** PlatformIO running on Python 3.10–3.14; the Arduino core 3 platform refuses older ones, including macOS's built-in Python. One way: `uv tool install --python 3.13 platformio`, then use `~/.local/bin/pio`.
- **Build:** `pio run -e feather` · **Update over WiFi:** `pio run -e feather_ota -t upload`
- **Test:** `pio test -e native`
- **Bench tests on the robot:** `pio test -e feather_ota -f test_bench_motors --without-testing` (or `-f test_bench_timing`), then `curl balancebot.local:8080` for the result. `-f test_bench_log` never enables the motors, so it needs no OK, and reports at `balancebot.local/log`. They install over WiFi and turn the motors by themselves once installed, so they need Chris's OK, with him there. `pio test -e feather` runs them over USB, the fallback. They command the motors through `controltask::start(onTick)`, which the firmware calls with nothing, so no test code ends up in the firmware.
- **Design and knob check:** `python3 tools/check.py`, run before every commit by `tools/hooks/pre-commit` (once per clone: `git config core.hooksPath tools/hooks`). It fails when the code has a module, public function or dependency the class diagrams don't show, or a constant, enum value, `#if` or build flag missing from `docs/knobs.md`.
- **Diagram images:** `python3 tools/render_diagrams.py`, after any diagram change (needs Node)
