# Brief: simple-balance-bot, version 1

Status: approved by Chris, 2026-11-02. Changes from here on come from Chris and get a line in `docs/decisions.md`.

## Goal

Rewrite the robot's firmware so it balances reliably and can be driven from a web page, in code small and clear enough that Chris can explain every part of it.

## Done means

1. **It balances.** Held upright on a hard or carpeted floor and let go, it stands on its own for at least 60 seconds and recovers from a light push.
2. **It stands itself up.** From resting on its skirt, it rises to upright and starts balancing.
3. **It drives from a web page.** From a phone or laptop browser it goes forward and back when the user commands, turns in place and stops, while it keeps balancing.
4. **Your devices keep their internet.** The phone or laptop stays on its usual WiFi while driving (`docs/decisions.md`, 2026-11-02).
5. **It fails safe.**
   - If drive commands stop arriving, it stops driving within about half a second and balances in place.
   - If it tips past the point of recovery, it cuts the motors.
   - It warns about a low battery, and stops before the battery is damaged.
6. **It shows its status.** The web page shows the tilt angle, the battery voltage and what the robot is doing (balancing, driving, stopped).
7. **Its eye is animated.** The eye display shows animations, at least the blinking the old firmware had, while the robot balances and drives, and drawing them never disturbs balancing.
8. **It updates over WiFi.** New firmware installs without a cable, as with the old firmware.
9. **It stays small.** The firmware should stay under about 1,500 lines, not counting tests. That's a target, not a hard limit, since we won't know until it's built. Chris can explain every module, and the balance logic has tests that run on a laptop.

## Out of scope for version 1

- Voice (talking and listening). It needs new hardware.
- Any hardware change: motors, encoders, boards or wiring.
- Reading data straight from the BMS. Version 1 measures battery voltage with the existing divider. Reading the BMS over RS485 is a candidate for version 2 (`docs/facts.md`, open question 5).
- Driving on its own, such as following or avoiding obstacles.
- Porting the old controller UI and tuning tools.

## Constraints

- **Today's hardware** (details in `docs/facts.md`): Feather ESP32-S3 with 4 MB flash and 2 MB PSRAM; two NEMA 17 steppers on TMC2209 drivers, with no wheel encoders; LSM6DSOX IMU.
- **Software changes only.** If a hardware limit turns out to block a goal (for example, not enough motor torque), work stops and Chris decides, recorded in `docs/decisions.md`. No quiet workarounds.
- **One balance controller.** The same controller stands the robot up from its skirt and keeps it balanced. Separate launch, catch or settle modes come in only if testing shows they're needed, and only with Chris's OK (`docs/decisions.md`, 2026-11-02).
- **WiFi:** the robot joins known networks and falls back to its own hotspot (decision of 2026-11-02).

## Risks

These come from the open questions in `docs/facts.md`. The design must resolve them, starting with the first.

1. Why the old firmware never balanced reliably, including launches from the skirt that overshot to the other side: the controller's structure, IMU drift, motor torque margin, or the skirt.
2. Wheel diameter, robot mass and centre-of-mass height have never been measured, and the controller needs all three.
