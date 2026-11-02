# Controller

Why the controller in `docs/design.md` works, and what the simulation in `tools/balance_sim.py` shows. The simulation uses the measured wheel size, mass and centre-of-mass height (`docs/facts.md`). Everything else is a guess, marked in the script and varied below: how the body's mass is spread, wheel inertia, IMU height, motor torque and sensor noise.

## Why wheel acceleration, not speed

Holding a steady lean takes a steady wheel acceleration, 0.14 m/s² per degree for this robot, so acceleration is what pushes it back upright. The old firmware tied lean to wheel speed. A steady lean then gives a steady speed, which pushes nothing back. Its equation always has a growing solution, whatever the gains; higher gains only make it grow more slowly. In the simulation, 9 of 77 gain pairs stayed up for 10 s, all with Kp at least twice the old value, and every one then drifted into the speed cap and fell within 30 s, 13–15 m later. The old baseline (Kp 1000, Kd 10 at 8 microsteps) drove 4.9 m and fell.

The new controller adds four terms: tilt, tilt rate, position error and speed error. The position and speed terms look backwards, and aren't. To roll back toward its target, the robot first rolls a little further forward so that it leans back. Every balancing robot does this; flipping those signs makes it run away.

## Tilt estimate

A complementary filter with a 1 s time constant: the gyro for fast changes, the accelerometer for the long term. An accelerometer can't tell tilt from the robot's own acceleration, so the filter first subtracts the acceleration the wheels were just commanded to make. In the simulation, that cuts the tilt error while driving from 1.9° to 0.3°. The old filter ignored the accelerometer only when its reading was more than 8% off 1 g, which takes about 4 m/s² of acceleration, so a launch's acceleration read as tilt. That likely added to the old overshoots.

The gyro is calibrated at every start, once the robot has been still for a second; the old calibration never checked. A bias of 0.1 °/s left after calibration shifts the estimate by about 0.1°.

An error in the IMU's mounting angle makes the robot settle about 18 cm from its target per degree, rather than drift. While it balances in place, its average tilt reading equals that error, so one bench run measures the offset for `config.h`.

## Gains

LQR, a standard method for this kind of controller, computes the four gains from the measured robot for a 200 Hz loop: 1.36 m/s² per degree of tilt, 0.20 per °/s of tilt rate, 7.5 per metre of position error and 12.8 per m/s of speed error. Rerun the script if the robot's measurements change, and record any change made at the bench, with its reason, in `docs/decisions.md`.

## What the simulation shows

| Scenario | Result |
|---|---|
| Stand up from the rear skirt (−7°) | Upright in 0.5 s, within 1 cm of where it started |
| Stand up from ±10° | Upright in about 1 s, using at most 0.12 N·m per motor |
| Push of 40 or 60 °/s | Recovers, leaning at most 3.5° or 5.5° |
| Drive at 0.3 m/s for 2 s, then the commands stop | Leans at most 2.8°, and stops where the commands end |
| All 324 combinations of the guesses: centre of mass 15–25 cm, body mass spread, wheel inertia, IMU height, each with no delay or 10 ms of extra delay and a gyro bias | Every stand-up worked, using at most 0.16 N·m per motor at up to 1.8 wheel turns a second |
| Extra delay in the loop | Stable up to 40 ms |
| Each gain set anywhere from half to double | 545 of 625 combinations stable |
| Acceleration limit 2 or 6 m/s² instead of 4 | Stands up either way, using 0.09 or 0.145 N·m per motor |
| A 10 ms loop, or a filter time constant of 0.3 or 3 s | Stands up |

Not modelled: missed steps (the torque check stands in for them), wheel slip, floor bumps, and the skirt's springiness (it's treated as a hard stop). Whether the motors really have the torque is the open part; `docs/design.md` has the bench check.
