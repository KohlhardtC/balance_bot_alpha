# Facts

What we know about the robot, and how we know it. Most of it was carried over from the frozen legacy project (tag `legacy-v1`): its config (`firmware/include/RobotConfig.h`), wiring docs (`firmware/docs/`) and test diary (`firmware/docs/balance-next-steps.md`). **Open questions** are things the old project believed but never established. The design or a spike resolves them; nothing gets built on them until then.

## Measured

### Body and wheels

- Wheel diameter 100 mm, so one wheel turn covers about 314 mm of floor. *Measured by Chris, 2026-11-02.*
- Total mass 2,212 g. *Measured by Chris, 2026-11-02.*
- Centre of mass about 25 cm above the floor, which puts it about 20 cm above the axle. Total height about 62 cm. *Measured by Chris, 2026-11-02; the axle sits at half the wheel diameter.*

### Controller and pins

- Adafruit Feather ESP32-S3 with 2 MB PSRAM and 4 MB flash. *Board definition in the legacy PlatformIO setup.*
- These pins come from the legacy config and match the wiring docs. The motors, drivers and IMU all worked on them.

| Function | GPIO |
|---|---|
| Left STEP / DIR | 5 / 6 |
| Right STEP / DIR | 9 / 10 |
| Driver enable, both drivers, active low | 11 |
| TMC2209 UART RX / TX (TX through 1 kΩ) | 17 / 18 |
| IMU I2C SDA / SCL | 3 / 4 |
| OLED SPI SCK / MOSI / DC / RST | 36 / 35 / 15 / 16 |
| OLED chip select, left / right (only the left OLED is fitted) | 12 / 14 |
| Battery sense (A5) | 8 |
| Status LED | 13 |

### Platform

- Arduino core 3.3.12 on ESP-IDF 5.5.5 (pioarduino platform 55.03.312-1) builds and runs every version 1 library together on the robot. The slice 0 spike's app was 597 KB of the 1,408 KB update slot, and the 2 MB of PSRAM is detected. *Slice 0 spike, 2026-11-03.*
- Building needs PlatformIO running on Python 3.10–3.14, which the platform checks at startup. The copy that came with VS Code ran on macOS's Python 3.9 and failed. *Chris's Mac, 2026-11-03.*
- FastAccelStepper 2.0.1 runs its own task, `StepperTask`, at priority 24, the highest there is. It isn't pinned to a core unless `engine.init()` is given one, and it wakes every 4 ms to refill the step queues. *Spike readback and the library's source, 2026-11-03.*

- What runs on each core, listed on the robot with WiFi joined and the motors off. Core 1: `StepperTask` and `ipc1` at priority 24, `arduino_events` at 19, `loopTask` and its idle task. Core 0: `wifi` at 23, `esp_timer` at 22, `sys_evt`, `tiT`, `async_tcp`, `mdns`, `update`, `ipc0` and its idle task. Unpinned, so they can run on either core: `usbd` and `arduino_usb_events` at priority 24, and `Tmr Svc` at 1. Core 1's interrupts are the step generator (RMT), the drivers' UART, the system tick and the cross-core signal; USB and the timer tasks' interrupts are on core 0. No network interrupt is named on core 1. *Slice 2 audit, 2026-11-04.*
- `selfTest()`, with no steps, took 48 ms with its duplicate reads: 12 reads, about 4 ms each. With 4 reads per driver it takes 32 ms. A fourth read remains because `rms_current()` re-reads CHOPCONF for the current range. *Slice 2, 2026-11-04.*
- With the control task doing no work and the motors off, the worst tick period is 5,059–5,073 µs, idle and across 2,369 page requests in 60 s. Listing the tasks with `uxTaskGetSystemState()` delays a tick by about 1 ms (6,019 µs), so a task listing must never be left in the firmware or run during a timing check. *Slice 2, throwaway build, 2026-11-04.*
- With the control task suspended for 200 ms, the watchdog fired 55 ms after the last tick, with the motors off. *Slice 2, throwaway build, 2026-11-04.*
- The current "read back" over UART is mostly the library's own copy: IRUN sits in a write-only register, so only the range bit (`vsense`) comes from the driver. *TMCStepper's source and the register's access type, 2026-11-04.*
- With change 2's firmware the task list matches the design: `control` at priority 23 and `StepperTask` on core 1, `arduino_events` moved to core 0 by the build flag, and `loopTask` gone. *Slice 2, listed on the robot with WiFi joined and the motors off, 2026-11-04.*

### Network and tools

- The robot joins a known network only if it shows up in a scan during the 15 s after start; it doesn't retry once it has fallen back to its hotspot. With the core's debug log on (`PLATFORMIO_BUILD_FLAGS="-DCORE_DEBUG_LEVEL=4"`, a full rebuild, never committed), `WiFiMulti` lists every network each scan finds. *Slice 1, 2026-11-03.*
- An iPhone hotspot is visible to the robot only with the phone's WiFi on but not joined to a network, and "Maximize Compatibility" on. With the phone's WiFi off, the robot's scans never saw it, though Chris's Mac still could. *Slice 1, 2026-11-03.*
- A cloud agent session's shell on Chris's Mac runs in a Linux virtual machine (172.16.10.x) behind the Mac. It can open the robot's page, but an ArduinoOTA upload from it times out ("No response from device"): the robot connects back to the address it saw, the Mac's, where nothing listens. It also can't reach USB. A local Claude Code session runs natively and has neither problem. *Slice 2, 2026-11-03.*
- The board's serial port is its built-in USB, which drops at a reset; lines printed in the first second or two after boot are lost before the monitor reconnects. *Slice 2, 2026-11-03.*
- On Chris's Mac, `curl balancebot.local` spends about 5 s looking up the name, while `curl -4 balancebot.local` takes 10 ms, so a curl with a timeout of 5 s or less fails though the robot is fine. The wait going away with `-4` points at the IPv6 lookup; that's a guess at the cause. *Slice 2.5, 2026-11-05.*
- At about 11:00 on 2026-11-05 the Claude desktop app's agent shell lost the local network: the robot and 10.0.4.27 failed at once with "No route to host", while the router still answered. The robot's own log showed no restart, the in-app browser and Chris's terminal reached it, and the Local Network setting was on. Cause unknown. So check the log from another route before blaming the robot. The app's Terminal panel, which runs Chris's login shell, could still install and run bench tests. *Slice 2.5, 2026-11-05.*
- The Claude desktop app needs macOS's Local Network permission (System Settings → Privacy & Security → Local Network) for its browser pane to reach the robot; without it, public sites load but the robot's IP and `balancebot.local` don't. *Slice 1, 2026-11-03.*

### IMU

- Adafruit 4565 FeatherWing: LSM6DSOX accel and gyro at I2C `0x6A`, LIS3MDL magnetometer at `0x1C`. The old firmware ran I2C at 400 kHz and the IMU at 208 Hz, ±4 g, ±500 °/s. *Config and code; live readings logged.*
- Upright, gravity reads on the IMU's Y axis (−9.76 m/s² in a logged sample), and tilt is rotation about X. *Code defaults, matched by logged readings.*
- A stale saved gyro offset gave a false −3.2 °/s at rest and made the angle drift. Recalibrating fixed it. The old calibration never checked that the robot was still. *Live readings, 2026-09-22.*
- On a stand, about 1.5° from vertical, it read 0.00, −9.81 and −0.26 m/s². The uncalibrated gyro read 0.25, −0.28 and −1.05 °/s at rest. Fusion assumes Z points up, so its output is off by 90° until the IMU's axes are remapped, which Fusion's `FusionRemap` does. *Slice 0 spike, 2026-11-03.*

### Motors and drivers

- Two NEMA 17 steppers, 200 full steps per revolution, mounted mirror-image. Two BIGTREETECH TMC2209 drivers on STEP/DIR share one single-wire UART at 115200 baud: left address 0, right address 1, set by MS1/MS2 at power-up. Both answer UART readbacks. *Config, wiring doc and readbacks.*
- The config says the sense resistor is 0.11 Ω; the fitted part isn't confirmed. The old firmware set motor current over UART, 100 to 1200 mA RMS. *Config.*
- A hardware timer with a 20 µs tick delivered the commanded step counts. Generating steps from the main loop fell short: 26–27 of about 35 steps per 10 ms at 3,500 microsteps/s. *Step-count telemetry, not checked against actual wheel motion.*
- In the old firmware, a full driver-status read over UART interrupted stepping. *Code behaviour.*
- Starting a move abruptly at 3,000 microsteps/s or more could stall a motor; a 0.1 s ramp up to 3,500 didn't. *Owner observation, repeated 10 times with the wheels unloaded.*
- SpreadCycle recovered far better than StealthChop: the closest approach to upright was about 0.07° versus 4.65°, at 1200 mA and 4 microsteps. *Fixed-speed trial data.*
- The right driver sometimes flags open load (`0x080`) at power-up. A power cycle usually clears it, and the datasheet warns of false alarms at standstill. Once, it ignored STEP entirely until a full power cycle; a reboot over WiFi doesn't cut driver power. *Driver readbacks and trial logs; root cause unknown.* Chris believes that trouble came from a motor wiring fault, which he fixed when he extended the motor wires for the current board mount; not confirmed by a test. *Chris, 2026-11-04.*
- Over UART both drivers answer as TMC2209s (version 0x21) and read back the version 1 settings. GCONF reads 0x1C4: SpreadCycle, `pdn_disable`, `mstep_reg_select` and the multistep filter on, and `I_scale_analog` off, so the trim pot is ignored. Microsteps read 8, and current reads 1,160 mA for the 1,200 mA requested, the nearest step. No fault flags were set at that power-up (DRV_STATUS 0x800A0000). *Slice 0 spike, 2026-11-03.*
- A driver's step counter (MSCNT) counts STEP pulses even while the driver is disabled: 8 microsteps moved it by 256 on both drivers, enabled or not. *Slice 0 spike, 2026-11-03.*
- With interpolation on, a driver's step counter glides to its new position instead of jumping, so a reading taken too soon lands between 8-microstep positions (16 + 32k). After a lone step following a long pause, it took about 80 ms to cover 32 counts (right driver: 272, 275 at 4 ms, 293 at 54 ms, 304 at 104 ms). After 8 steps through `move()`, it had settled by the first reading, at 4 ms. *Slice 2, timed readings with the drivers disabled, 2026-11-03.*
- Sent 8 steps forward and back through FastAccelStepper's `move()`, with the drivers disabled, both counters moved exactly 256 each way: no step lost on a change of direction. An earlier run with `forwardStep()` / `backwardStep()` moved 256 forward and 224 back. That may have been the single-step call or a reading taken mid-glide; it's unresolved, and the firmware no longer uses those calls. *Slice 2, 2026-11-03.*
- The left driver's counter changed across a restart with no steps sent (1008 to 993), while the right's didn't (272). Cause unknown; a glitch on the STEP pin at reset is a guess. *Slice 2, 2026-11-03.*
- Each register read over the drivers' UART takes about 4 ms. `motors::begin()`, which includes the self-test, takes 88 ms. *Slice 2, 2026-11-04.*
- With `kDirHighIsForward` at left true, right false, a positive speed turns both wheels forward: the top of each wheel moves towards the front. The opposite values turned both backward. *Slice 2's check 4, 2026-11-04.*
- Ten ramps each way to 0.6 m/s at 4 m/s², both wheels together, ended on the chalk marks, so no steps were skipped that a mark would show. *Slice 2's check 3, wheels off the floor, 2026-11-04.*
- With the wheels at 0.2 m/s and the control task held up, the motors stopped 51 to 56 ms after the last tick, depending on where the 10 ms watchdog check falls. *Slice 2's check 5, 2026-11-04.*
- Over 5 minutes with the wheels swinging between ±0.3 m/s and 11,010 page requests, on USB from the laptop, the worst tick period was 5,463 µs, against about 5,070 µs with the motors off. The extra 400 µs isn't explained. On the robot's USB power it was 5,338 µs with the page idle, and 5,551 µs across 10,840 page requests, about 35 a second and well above real use. All with `StepperTask` on core 1. *Slice 2's check 6, 2026-11-04.*
- With `StepperTask` on core 0, the same 5-minute run on the robot's USB power, with 2,990 page requests (about 9 a second), had a worst tick period of 5,017 µs, under the 5,059 µs of an empty tick with it on core 1. So it was the task delaying the ticks. The ramps still ended on their chalk marks, and the watchdog stopped the motors at 56 ms, but those two ran with WiFi off. *Slice 2's check 6, 2026-11-04.*
- Once, about 5 s into a run on the robot's USB power, both wheels stopped and turned freely, while the firmware still reported running and the tick timing stayed normal (worst 5,386 µs). So the drivers lost motor power or cut their outputs; the firmware didn't ask for it. It came minutes after the board's power was pulled mid-run. The next two 5-minute runs, on the laptop's USB and on the robot's, were fine. Cause unknown; battery voltage and driver temperature weren't measured. If it comes back, read the drivers' status and the battery. *Slice 2, 2026-11-04.*
- On 2026-11-04, on the robot's USB power, the board reset repeatedly from 14:55 to 16:23 and then stopped, with the same motor test passing four times after 16:39 (check 5: 55 ms). Resets came near the end of the direction test or the start of check 5, and once within 4 s of a slow ramp. Reset reasons, read twice: power-on (1) and brownout (9), so no firmware crash in those two; nothing was measured. Motor chatter was heard only during the resets. The first run came about 3 hours after the pack went on the charger. Cause unknown; a freshly charged pack is a guess. *Bench runs, 2026-11-04.*
- On 2026-11-05 the same motor test passed six times in a row, on the robot's USB power, with the pack at 16.28 V raw before the first run (GPIO 8, uncorrected). Sampled about once a second, the pack fell only to 16.10 V under the motors. So a well-charged pack alone doesn't bring the resets back; how charged it was on 2026-11-04 wasn't measured. Chris heard no chatter. *Slice 2, 2026-11-05.*
- A 15-minute soak on 2026-11-05 ran the motor test's whole sequence 59 times, with the main page requested about 27 times a second (24,740 requests, none failed), and didn't reset. The drivers' heat sinks warmed but stayed comfortable to touch. Check 5's worst stop was 60,014 µs, just over the 60 ms limit, against 55 ms in every earlier run; only the worst was kept, so how often is unknown. With 50 ms allowed and a look every 10 ms, the design's own worst case is about 60 ms. *Slice 2, 2026-11-05.*
- Two tasks reading GPIO 8 at once gave false low readings: exactly 3/4 or 2/4 of the true value, as if some reads returned 0 (a guess at the cause). The soak's page and its main task did this. Keep the battery to one reader. *Slice 2, 2026-11-05.*
- With the watchdog looking every 5 ms, a 5-minute soak under the same page load made 20 stops, the worst 55,006 µs, with no reset. With one task reading GPIO 8, read about every millisecond during ramps, the false lows went and the lowest reading was 15.63 V raw. *Slice 2, 2026-11-05.*
- The worst tick since boot comes from startup, before the wheels move: 5,474 and 5,511 µs in two runs, above the 5,035 µs worst while running. Cause not looked into. *Slice 2, 2026-11-05.*
- Under FastAccelStepper, each wheel turned one revolution forward and back at 800 steps/s, and its step count came back to 0. *Slice 0 spike, 2026-11-03.*

### Power and wiring

- The pack is 4S Li-ion: 16.8 V full, 14.8 V nominal. *Chris confirmed, 2026-11-02; the wiring diagram's LiFePO₄ label is wrong.*
- The board gets its power only through its USB port, from a laptop or from the robot's own USB power path. Pulling a laptop's cable turns the board off, even with the battery in; moving it to the robot's path restarts it. *Chris, 2026-11-04; a slice 2 bench run stopped dead when the cable was pulled.*
- Both drivers' VM and the 5 V regulator's input share the pack rail from the XT60. The regulator (rated 5–30 V in) feeds J3, which is the robot's USB power path, and pin 1 of both EYESPI connectors. The schematic shows no bulk capacitor on that rail: the only capacitor is C1, 0.1 µF on the sense node. The driver modules do carry capacitors, rating unknown. *BalanceRobot.kicad_sch and Chris, 2026-11-04; read from an image.*
- The Feather's reset line goes to an unused expansion port. *Chris, 2026-11-05.*
- Battery sense: a 100 kΩ / 20 kΩ divider into GPIO 8, so pack voltage is 6 × pin voltage. *Config and wiring doc.*
- JBD SP04S010A BMS, common-port, switching the negative side. *Wiring diagram; the build isn't verified against it.*
- Loose power wiring has twice caused faults that looked like firmware bugs (WiFi dropping, driver errors). Check the wiring before debugging code. *Owner diagnosis, 2026-06-24 and 2026-07-01.*

### Behaviour

- After recalibration, one 10 s balance trial held upright from an 11° start, ending at 0.02°. It used the old speed-from-tilt controller with Kp 1000, Ki 0, Kd 10, max 3,500 microsteps/s. *Log and owner confirmation, 2026-09-22.*
- In the June–July trials, launching from the skirt usually overshot through upright to the opposite skirt; no stable launch was achieved. *Trial logs.*
- Chris has seen the old firmware stand the robot up from its skirt. *Owner observation.*
- Resting on the rear skirt reads about −7°, and skirt launches started at about ±9.4–10.2°. There's no contact switch. *Logged angles.*
- With Fusion v1.3.3 and the new calibration, resting on the front skirt reads +12.7° and on the back skirt −9.9° (slice 3, 2026-11-05). A second session read +13.6° front and −9.2° back (2026-11-06). Both pairs include that session's IMU bias. The bias-corrected true skirt angles are ±11.4°, computed as half the front-minus-back span: (13.6 − (−9.2)) / 2 = 11.4. Forward lean is positive. *Slice 3 and slice 5 calibration.*
- After a cutoff, the robot can coast toward upright with the motors off, which looks like success. Judge trials only while the motors are on. *Trial log, July.*

## Open questions

1. **Closed by Chris, 2026-11-02:** why the old firmware didn't balance reliably. In his view the main cause was code too complex to debug, so the rewrite answers it with small code built on proven libraries, not by finding the old cause (`docs/decisions.md`).
2. **Resolved:** residual IMU drift after Fusion calibration is 0.08° over 60 s, average gyro rate −0.005 °/s. Both well within the 0.2° / 0.2 °/s limits. *Slice 3, 2026-11-05.*
3. **Torque margin, missed steps and wheel slip** are unmeasured. With no encoders, speed is only estimated from the steps sent.
4. **Resolved:** wheel diameter, mass and centre-of-mass height were measured on 2026-11-02 (see Body and wheels).
5. **Can the robot read the BMS directly?** That would give cell voltages, current and temperature rather than one voltage reading. The BMS was read with a phone app, so it likely has Bluetooth, and the ESP32-S3 has Bluetooth too. That route needs no wiring, if Bluetooth and WiFi can run together without hurting either. A wired link needs care: the BMS's UART port isn't isolated, and because this BMS switches the negative side, connecting its ground to the ESP32 could bypass its cut-off. Its isolated RS485 port is safer but needs a transceiver, which is a hardware change. *Out of version 1; RS485 is a candidate for version 2.*
6. **Resolved:** battery scale set to 6.08 from a meter reading of 15.86 V at J8 (BMS showed 15.90 V). The page reads 15.86 V, within 0.00 V of the meter. The original 6.0 read 0.20 V low. *Slice 3, 2026-11-05.*
7. **Resolved:** IMU mounting confirmed: forward lean reads positive, front skirt +12.7°, back skirt −9.9°. Remap `FusionRemapAlignmentPXPZNY` and `−euler.angle.roll` give the right sign. *Slice 3, 2026-11-05.*
8. **Old tuning values** (Kp 700–1000, Kd 2–10, max 3,500 microsteps/s, slew 60,000, 8 microsteps, 1200 mA) were tuned around the old controller. Don't reuse them without the design's reasoning. The gains are per microstep, so they change meaning with the microstep setting. The saved profile is in the legacy `firmware/logs/controller_index.json`.
9. **Resolved:** the motor current is set over UART. `I_scale_analog` reads back off, so the drivers ignore the trim pot (slice 0, 2026-11-03).
10. **Drawing the eye while balancing.** The old firmware paused the eye whenever the motors were on, so its SPI drawing couldn't delay the control loop. How long a frame takes was never measured; by calculation, a full 128×128 frame at 8 MHz is about 33 ms.
