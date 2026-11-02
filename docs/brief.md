# Brief: simple-balance-bot, version 1

Status: draft for Chris to approve. Items marked *Proposed* are suggestions that need a yes or no.

## Goal

Rewrite the robot's firmware so it balances reliably and can be driven from a web page, in code small and clear enough that Chris can explain every part of it.

## Done means

1. **It balances.** Held upright on a hard floor and let go, it stands on its own for at least 60 seconds and recovers from a light push.
2. **It drives from a web page.** From a phone or laptop browser it goes forward and back, turns in place and stops, while it keeps balancing.
3. **Your devices keep their internet.** The phone or laptop stays on its usual WiFi while driving (`docs/decisions.md`, 2026-11-02).
4. **It fails safe.**
   - If drive commands stop arriving, it stops driving within about half a second and balances in place.
   - If it tips past the point of recovery, it cuts the motors.
   - It warns about a low battery, and stops before the battery is damaged.
5. **It shows its status.** The web page shows the tilt angle, the battery voltage and what the robot is doing (balancing, driving, stopped).
6. *Proposed:* **It updates over WiFi.** New firmware installs without a cable, as with the old firmware.
7. *Proposed:* **It stays small.** The firmware is under about 1,500 lines, not counting tests. Chris can explain every module, and the balance logic has tests that run on a laptop.

## Out of scope for version 1

- Voice (talking and listening). It needs new hardware.
- Any hardware change: motors, encoders, boards or wiring.
- *Proposed:* Standing itself up from resting on its skirt. Version 1 starts with the robot held upright.
- Eye animations. Whether the display shows simple status, such as the IP address, is up to the design.
- Driving on its own, such as following or avoiding obstacles.
- Porting the old controller UI and tuning tools.

## Constraints

- **Today's hardware** (details in `docs/facts.md`): Feather ESP32-S3 with 4 MB flash and 2 MB PSRAM; two NEMA 17 steppers on TMC2209 drivers, with no wheel encoders; LSM6DSOX IMU.
- **Software changes only.** If a hardware limit turns out to block a goal (for example, not enough motor torque), work stops and Chris decides, recorded in `docs/decisions.md`. No quiet workarounds.
- **WiFi:** the robot joins known networks and falls back to its own hotspot (decision of 2026-11-02).

## Risks

These come from the open questions in `docs/facts.md`. The design must resolve them, starting with the first.

1. Why the old firmware never balanced reliably: the controller's structure, IMU drift, motor torque margin, or the skirt.
2. Wheel diameter, robot mass and centre-of-mass height have never been measured, and the controller needs all three.
3. The battery chemistry is unknown, and the low-battery limits depend on it.
