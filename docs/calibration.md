# Tilt Calibration

How the per-run tilt calibration works, and how to re-derive its constants if the hardware changes.

## The three knobs

| Constant | Value | What it is |
|---|---|---|
| `kBalancePoint` | 0.0° | Mechanical CG offset: the true tilt angle where the robot balances, assuming zero IMU bias. Positive means the centre of mass is slightly forward of the axle. |
| `kFrontSkirtAngle` | 11.4° | Bias-corrected true angle when the robot rests on the front skirt. |
| `kBackSkirtAngle` | −11.4° | Bias-corrected true angle when the robot rests on the back skirt. |

The skirt angles are physical geometry — they don't change between sessions. The IMU's accelerometer bias does drift (typically 1–3°), which is why the firmware calibrates it every run.

## How per-run calibration works

At Stand Up, the robot is resting on one skirt at a known angle. The firmware (`ControlTask.cpp`, lines 113–118):

1. Reads the current IMU tilt (e.g. +13.6° on the front skirt).
2. Subtracts the expected skirt angle (+11.4°) to get the IMU bias for this session (2.2°).
3. Adds `kBalancePoint` (0.0°) to get `tilt_offset` (2.2°).

The balance controller adds `tilt_offset` to its target, so the robot leans 2.2° forward from what the IMU calls zero — compensating for the IMU bias.

## Re-deriving skirt angles

Do this if the skirts are modified, the IMU is remounted, or the readings don't match.

1. Power on, let the gyro calibrate, then put the robot on the **front skirt**. Note the tilt reading from the status page (e.g. +13.6°).
2. Put it on the **back skirt**. Note the reading (e.g. −9.2°).
3. Compute the true angle:

```
true_angle = (front_reading - back_reading) / 2
           = (13.6 - (-9.2)) / 2
           = 11.4°
```

4. Set `kFrontSkirtAngle = +true_angle` and `kBackSkirtAngle = -true_angle`.

The IMU bias cancels out because it shifts both readings by the same amount. You can repeat with a second session to average out noise; in practice the span is stable (22.6° across both sessions measured so far).

## Re-deriving kBalancePoint

With correct skirt angles in place:

1. Flash the firmware and let the robot balance.
2. If it **drifts forward**, increase `kBalancePoint`. If it **drifts backward**, decrease it.
3. Adjust in 0.1° steps. The value should be small — under 1° — since it's the physical offset of the centre of mass from the axle.

## Worked example

Two sessions measured the skirt angles with different IMU biases:

| Session | Front skirt | Back skirt | Span |
|---|---|---|---|
| 1 (2026-11-05) | +12.7° | −9.9° | 22.6° |
| 2 (2026-11-06) | +13.6° | −9.2° | 22.8° |

Average span: 22.7°, so true angle ≈ **11.4°** (rounded).

Session 2 calibration on the front skirt:
- IMU bias = 13.6 − 11.4 = **2.2°**
- `tilt_offset` = 2.2 + 0.0 = **2.2°**

The old hardcoded `kTiltOffset = 1.4` worked when the IMU bias happened to be about 0.8°, but drifted as the bias changed between sessions. The per-run calibration tracks it automatically.
