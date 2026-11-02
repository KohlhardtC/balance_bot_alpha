#!/usr/bin/env python3
"""Design check for the simple-balance-bot balance controller (docs/design.md).

Answers brief risk 1 on paper, before anything is built:
  1. Compares the old structure (tilt sets wheel *speed*) with the proposed
     one (tilt, tilt rate, wheel position and wheel speed set wheel
     *acceleration*).
  2. Computes the proposed controller's four gains from the measured robot.
  3. Checks standing up from the skirt, a push, driving and stopping, the
     torque each needs, and robustness to the values we only guessed.

Physics in one line: a stepper fixes the wheel's rotation relative to the
body, so the controller's output is wheel acceleration, and the body's lean
responds to it (equations in Robot below).

Measured (docs/facts.md): wheel diameter, total mass, centre-of-mass height.
Guessed, marked G and varied in the robustness check: wheel and rotor
inertia, how the body's mass is spread, IMU height, motor torque, sensor
noise.  Not modelled: missed steps (flagged instead, from the torque check),
wheel slip, floor bumps, the skirt's springiness.

Usage:  python3 tools/balance_sim.py        (needs numpy)
"""
import itertools
import math

import numpy as np

DEG = math.pi / 180
G = 9.81


# ---------------------------------------------------------------- the robot
class Robot:
    """Body on two wheels driven by steppers (linearised and full models)."""

    def __init__(self, **changes):
        self.r = 0.050            # wheel radius, m (measured: 100 mm wheels)
        self.m_total = 2.212      # kg (measured)
        self.h_com = 0.200        # centre of mass above the axle, m (measured)
        self.m_wheels = 0.16      # G: both wheels, kg
        self.I_wheels = 2.5e-4    # G: both wheels plus rotors, kg m^2
        self.k_body = 0.12        # G: body's radius of gyration about its CoM, m
        self.h_imu = 0.15         # G: IMU height above the axle, m
        self.tau0 = 0.25          # G: torque per motor at low speed, N m
        self.tau_at_5rps = 0.12   # G: torque per motor at 5 rev/s, N m
        self.skirt = 10.5 * DEG   # skirt touches the floor at about +/-10 deg
        self.__dict__.update(changes)
        r = self.r
        self.m_b = self.m_total - self.m_wheels              # body mass
        self.l = self.h_com * self.m_total / self.m_b        # body CoM above axle
        self.J_b = self.m_b * (self.k_body ** 2 + self.l ** 2)  # body about axle
        self.M = self.m_b + self.m_wheels + self.I_wheels / r ** 2
        # Linearised: theta'' = a*theta - b*u, where u = r * (wheel angular
        # acceleration relative to the body), i.e. what the steps command.
        self.J = self.J_b + self.M * r ** 2 + 2 * self.m_b * self.l * r
        self.a = self.m_b * G * self.l / self.J
        self.b = (self.M * r + self.m_b * self.l) / self.J

    def theta_acc(self, th, om, u):
        """Full (non-linear) tilt acceleration for a commanded wheel accel u."""
        r, l, mb = self.r, self.l, self.m_b
        num = mb * G * l * math.sin(th) + mb * l * r * math.sin(th) * om ** 2 \
            - u * (self.M * r + mb * l * math.cos(th))
        return num / (self.J_b + self.M * r ** 2 + 2 * mb * l * r * math.cos(th))

    def torque_total(self, th, om, th_acc, x_acc):
        """Torque both motors must supply together, N m."""
        return self.r * (self.M * x_acc
                         + self.m_b * self.l * (math.cos(th) * th_acc
                                                - math.sin(th) * om ** 2))

    def torque_available(self, wheel_rate):
        """G: torque per motor, falling linearly with speed (rad/s)."""
        frac = min(1.0, abs(wheel_rate) / (2 * math.pi * 5))
        return self.tau0 + (self.tau_at_5rps - self.tau0) * frac

    def linear_model(self):
        """State [tilt, tilt rate, floor position, floor speed], input u."""
        a, b, r = self.a, self.b, self.r
        A = np.array([[0, 1, 0, 0], [a, 0, 0, 0], [0, 0, 0, 1], [r * a, 0, 0, 0]],
                     dtype=float)
        B = np.array([[0], [-b], [0], [1 - r * b]], dtype=float)
        return A, B


# ------------------------------------------------------- controller design
def expm(M):
    """Matrix exponential (scaling and squaring), to avoid needing scipy."""
    s = max(0, int(math.ceil(math.log2(max(np.abs(M).sum(axis=1).max(), 1e-9)))) + 1)
    X = M / 2 ** s
    E, term = np.eye(len(M)), np.eye(len(M))
    for k in range(1, 20):
        term = term @ X / k
        E = E + term
    for _ in range(s):
        E = E @ E
    return E


def discretise(A, B, T):
    n, m = A.shape[0], B.shape[1]
    big = np.zeros((n + m, n + m))
    big[:n, :n], big[:n, n:] = A, B
    E = expm(big * T)
    return E[:n, :n], E[:n, n:]


def lqr(Ad, Bd, Q, R):
    """Discrete LQR by Riccati iteration; returns K for u = -K x."""
    P = Q.copy()
    for _ in range(20000):
        K = np.linalg.solve(R + Bd.T @ P @ Bd, Bd.T @ P @ Ad)
        P_next = Q + Ad.T @ P @ (Ad - Bd @ K)
        if np.abs(P_next - P).max() < 1e-10 * max(1.0, np.abs(P).max()):
            P = P_next
            break
        P = P_next
    return np.linalg.solve(R + Bd.T @ P @ Bd, Bd.T @ P @ Ad)


# How far each quantity may stray before it matters (Bryson's rule).
WEIGHTS = dict(tilt=2.0 * DEG, rate=25 * DEG, pos=0.25, speed=0.35, accel=2.0)


def design_gains(robot, T, w=WEIGHTS):
    A, B = robot.linear_model()
    Ad, Bd = discretise(A, B, T)
    Q = np.diag([1 / w['tilt'] ** 2, 1 / w['rate'] ** 2,
                 1 / w['pos'] ** 2, 1 / w['speed'] ** 2])
    R = np.array([[1 / w['accel'] ** 2]])
    return lqr(Ad, Bd, Q, R).ravel()


def spectral_radius(robot, K, T, delay_ticks=0):
    """Largest closed-loop pole magnitude with a pure delay (<1 is stable)."""
    A, B = robot.linear_model()
    Ad, Bd = discretise(A, B, T)
    n, d = 4, delay_ticks
    if d == 0:
        return max(abs(np.linalg.eigvals(Ad - Bd @ K.reshape(1, 4))))
    # z = [x_k, u_{k-1}, ..., u_{k-d}]; u_k = -K x_k is applied d ticks late.
    Z = np.zeros((n + d, n + d))
    Z[:n, :n] = Ad
    Z[:n, n + d - 1] = Bd.ravel()
    Z[n, :n] = -K
    for i in range(1, d):
        Z[n + i, n + i - 1] = 1
    return max(abs(np.linalg.eigvals(Z)))


# ------------------------------------------------------------- simulation
class Trial:
    """One run of the full model with sensors, estimator, controller, limits."""

    def __init__(self, robot, K=None, T=0.005, structure='accel', a_max=4.0,
                 v_max=0.6, filter_tau=1.0, compensate=True, gyro_bias=0.1 * DEG,
                 gyro_noise=0.1 * DEG, accel_noise=0.3, delay_ticks=0, seed=1,
                 old_gains=(0, 0), old_slew=11.8):
        self.p, self.K, self.T = robot, K, T
        self.structure, self.a_max, self.v_max = structure, a_max, v_max
        self.filter_tau, self.compensate = filter_tau, compensate
        self.gyro_bias, self.gyro_noise, self.accel_noise = gyro_bias, gyro_noise, accel_noise
        self.delay_ticks, self.old_gains, self.old_slew = delay_ticks, old_gains, old_slew
        self.rng = np.random.default_rng(seed)

    def run(self, theta0=0.0, omega0=0.0, seconds=6.0, drive=None, dt=0.00025):
        """drive(t) -> speed reference in m/s, or None to balance in place."""
        p, T = self.p, self.T
        th, om = theta0, omega0          # true tilt and rate
        wheel_pos, v_cmd = 0.0, 0.0      # r*phi from steps, r*phi' commanded
        u = 0.0                          # commanded wheel acceleration (m/s^2)
        queue = [0.0] * self.delay_ticks
        x_acc = th_acc = u_eff = 0.0
        # Calibration averages ~1 s of samples while the robot sits still.
        th_hat = th + self.rng.normal(0, self.accel_noise / G / math.sqrt(200))
        v_ref = x_ref = 0.0
        t, next_tick = 0.0, 0.0
        out = dict(peak_tilt=abs(th), peak_speed=0.0, peak_accel=0.0,
                   peak_torque=0.0, min_margin=1e9, opposite_skirt=False,
                   fell=False, travel=0.0, settle_time=None, est_err=0.0)
        upright_since = None
        on_skirt_side = math.copysign(1, theta0) if abs(theta0) > 5 * DEG else 0
        while t < seconds:
            if t >= next_tick - 1e-12:
                # --- sensors (sampled at the tick) ---------------------------
                hx = x_acc + p.h_imu * (math.cos(th) * th_acc - math.sin(th) * om ** 2)
                hy = G - p.h_imu * (math.sin(th) * th_acc + math.cos(th) * om ** 2)
                f_fwd = hx * math.cos(th) - hy * math.sin(th) + self.rng.normal(0, self.accel_noise)
                f_up = hx * math.sin(th) + hy * math.cos(th) + self.rng.normal(0, self.accel_noise)
                gyro = om + self.gyro_bias + self.rng.normal(0, self.gyro_noise)
                # --- tilt estimator: complementary filter --------------------
                # Remove the wheel acceleration we commanded (after limits).
                comp = u_eff if self.compensate else 0.0
                f_fwd_c = f_fwd - comp * math.cos(th_hat)
                f_up_c = f_up - comp * math.sin(th_hat)
                th_accel = math.atan2(-f_fwd_c, f_up_c)
                th_hat += gyro * T
                th_hat += (th_accel - th_hat) * T / self.filter_tau
                out['est_err'] = max(out['est_err'], abs(th_hat - th))
                # --- references -------------------------------------------------
                if drive is not None:
                    v_ref = drive(t)
                    x_ref += v_ref * T
                # --- controller -------------------------------------------------
                x_hat = wheel_pos + p.r * th_hat
                xdot_hat = v_cmd + p.r * gyro
                if self.structure == 'accel':
                    s = np.array([th_hat, gyro, x_hat - x_ref, xdot_hat - v_ref])
                    new_u = float(-self.K @ s)
                    new_u = max(-self.a_max, min(self.a_max, new_u))
                    queue.append(new_u)
                    u = queue.pop(0)
                else:   # old: tilt sets wheel speed, slew-limited
                    kp, kd = self.old_gains
                    target = max(-self.v_max, min(self.v_max, kp * th_hat + kd * gyro))
                    queue.append(target)
                    target = queue.pop(0)
                    u = max(-self.old_slew, min(self.old_slew, (target - v_cmd) / T))
                next_tick += T
            # --- physics ----------------------------------------------------------
            if (v_cmd >= self.v_max and u > 0) or (v_cmd <= -self.v_max and u < 0):
                u_eff = 0.0
            else:
                u_eff = u
            th_acc = p.theta_acc(th, om, u_eff)
            # Skirt: the floor stops the body leaning further than the skirt.
            if abs(th) >= p.skirt and th * th_acc > 0 and th * om >= 0:
                th_acc, om = 0.0, 0.0
                th = math.copysign(p.skirt, th)
            x_acc = u_eff + p.r * th_acc
            tau = p.torque_total(th, om, th_acc, x_acc) / 2
            margin = p.torque_available(v_cmd / p.r) - abs(tau)
            v_cmd += u_eff * dt
            v_cmd = max(-self.v_max, min(self.v_max, v_cmd))
            wheel_pos += v_cmd * dt
            om += th_acc * dt
            th += om * dt
            t += dt
            # --- bookkeeping ------------------------------------------------------
            out['peak_tilt'] = max(out['peak_tilt'], abs(th))
            out['peak_speed'] = max(out['peak_speed'], abs(v_cmd + p.r * om))
            out['peak_accel'] = max(out['peak_accel'], abs(u_eff))
            out['peak_torque'] = max(out['peak_torque'], abs(tau))
            out['min_margin'] = min(out['min_margin'], margin)
            if on_skirt_side and th * on_skirt_side < -(p.skirt - 0.5 * DEG):
                out['opposite_skirt'] = True
            if not on_skirt_side and abs(th) > p.skirt - 0.5 * DEG:
                out['fell'] = True
            if abs(th) < 1.0 * DEG and abs(om) < 10 * DEG:
                upright_since = t if upright_since is None else upright_since
            else:
                upright_since = None
        x_floor = wheel_pos + p.r * th
        out['travel'] = x_floor
        out['final_tilt'] = th
        out['settle_time'] = upright_since
        out['balanced'] = (upright_since is not None and not out['fell']
                           and not out['opposite_skirt'] and abs(th) < 2 * DEG)
        return out


def ramp_drive(speed=0.3, accel=0.5, start=1.0, hold=2.0):
    """Drive command: ramp up to speed, hold, then the command stops."""
    def f(t):
        if t < start:
            return 0.0
        up = speed / accel
        if t < start + up:
            return accel * (t - start)
        if t < start + up + hold:
            return speed
        return max(0.0, speed - accel * (t - start - up - hold))
    return f


# ------------------------------------------------------------------ report
def row(name, r):
    return (f"   {name:30s} {'yes' if r['balanced'] else 'NO ':3s} "
            f"{(r['settle_time'] or float('nan')):6.1f}s {r['peak_tilt'] / DEG:6.1f} "
            f"{r['est_err'] / DEG:6.2f} {r['peak_accel']:6.1f} {r['peak_speed']:6.2f} "
            f"{r['peak_torque']:7.3f} {r['min_margin']:+7.3f} {r['travel']:+6.2f}")


def main():
    T = 0.005
    robot = Robot()
    print("Robot: wheel 100 mm, 2.212 kg, centre of mass 20 cm above the axle (measured)")
    print(f"  An uncorrected lean grows x{math.exp(math.sqrt(robot.a) * 0.1):.2f} every 0.1 s.")
    hold = robot.a / robot.b
    print(f"  Holding a steady lean takes {hold * DEG:.2f} m/s^2 of wheel acceleration per degree.")

    # 1. Old structure ------------------------------------------------------------
    print("\n1. OLD: tilt sets wheel speed (speed = Kp*tilt + Kd*rate; slew 11.8 m/s^2, cap 0.69 m/s)")
    print("   Ideal model: (1 + b*Kd) s^2 + b*Kp s - a = 0 always has one positive root,")
    print("   so the robot leans and speeds up for any gains; high Kp only makes it slower.")
    kps = [0.5, 1, 2, 4, 8, 11, 16, 24, 32, 48, 64]        # (m/s)/rad; old Kp 1000 = 11
    kds = [0, 0.02, 0.05, 0.1, 0.2, 0.4, 0.8]              # (m/s)/(rad/s); old Kd 10 = 0.11
    results = {}
    for kp, kd in itertools.product(kps, kds):
        results[kp, kd] = Trial(robot, structure='old', old_gains=(kp, kd), v_max=0.69,
                                compensate=False).run(theta0=3 * DEG, seconds=10)
    ok_old = [g for g, r in results.items() if r['balanced']]
    print(f"   Balanced 10 s from a 3 deg lean: {len(ok_old)} of {len(results)} gain pairs"
          f" (Kp {min(g[0] for g in ok_old) if ok_old else '-'} and up).")
    long = [Trial(robot, structure='old', old_gains=g, v_max=0.69, compensate=False)
            .run(theta0=3 * DEG, seconds=30) for g in ok_old]
    if long:
        print(f"   Over 30 s, {sum(not r['balanced'] for r in long)} of those drifted into the "
              f"speed cap and fell, after {min(abs(r['travel']) for r in long):.0f}-"
              f"{max(abs(r['travel']) for r in long):.0f} m.")
    r = results[11, 0.1]
    print(f"   Old baseline (Kp 1000, Kd 10 at 8 microsteps): drove {abs(r['travel']):.1f} m, "
          f"reached {r['peak_speed']:.2f} m/s, ended on the skirt.")

    # 2. Proposed structure -------------------------------------------------------
    K = design_gains(robot, T)
    print("\n2. NEW: tilt, tilt rate, position and speed set wheel acceleration")
    print(f"   Gains at {1 / T:.0f} Hz: tilt {-K[0] * DEG:.3f} m/s^2 per deg, rate {-K[1] * DEG:.4f}"
          f" per deg/s, position {-K[2]:.2f} per m, speed {-K[3]:.2f} per m/s")
    print(f"   (SI for code: k = [{', '.join(f'{-k:.3f}' for k in K)}]; accel = k . state)")
    A, B = robot.linear_model()
    Ad, Bd = discretise(A, B, T)
    poles = np.log(np.linalg.eigvals(Ad - Bd @ K.reshape(1, 4))) / T
    print("   Closed-loop poles (1/s): " + ", ".join(f"{z.real:.1f}{z.imag:+.1f}j" for z in poles))
    margin = next(d for d in range(0, 100) if spectral_radius(robot, K, T, d) >= 1)
    print(f"   Stays stable with up to {(margin - 1) * T * 1000:.0f} ms of extra delay.")
    scales = [0.5, 0.7, 1.0, 1.4, 2.0]
    combos = list(itertools.product(scales, repeat=4))
    stable = sum(spectral_radius(robot, K * np.array(c), T, 1) < 1 for c in combos)
    print(f"   Each gain scaled 0.5x to 2x on its own: {stable} of {len(combos)} combinations stable.")

    print("\n3. NEW, full model: IMU noise, gyro bias 0.1 deg/s, filter 1 s, limits 4 m/s^2 and 0.6 m/s")
    print(f"   {'scenario':30s} {'ok':3s} {'upright':>7s} {'tilt':>6s} {'est.err':>6s} "
          f"{'accel':>6s} {'speed':>6s} {'torque':>7s} {'margin':>7s} {'travel':>6s}")
    print(f"   {'':30s} {'':3s} {'by':>7s} {'deg':>6s} {'deg':>6s} {'m/s^2':>6s} "
          f"{'m/s':>6s} {'Nm/mot':>7s} {'Nm':>7s} {'m':>6s}")
    scen = [("held at 3 deg, let go", dict(theta0=3 * DEG)),
            ("push: 40 deg/s", dict(omega0=40 * DEG)),
            ("push: 60 deg/s", dict(omega0=60 * DEG)),
            ("stand up from -7 deg skirt", dict(theta0=-7 * DEG)),
            ("stand up from +10 deg", dict(theta0=10 * DEG)),
            ("stand up from -10 deg", dict(theta0=-10 * DEG)),
            ("drive 0.3 m/s 2 s, stop", dict(drive=ramp_drive(), seconds=8))]
    for name, kw in scen:
        print(row(name, Trial(robot, K=K).run(**kw)))
    r = Trial(robot, K=K).run(omega0=80 * DEG)
    print(f"   A push of 80 deg/s reaches the skirt ({r['peak_tilt'] / DEG:.0f} deg); "
          f"the speed limit is the reason (peak {r['peak_speed']:.2f} m/s).")
    print("   Without removing the robot's own acceleration from the accelerometer:")
    for name, kw in [scen[4], scen[6]]:
        a = Trial(robot, K=K).run(**kw)
        b = Trial(robot, K=K, compensate=False).run(**kw)
        print(f"   {name:30s} tilt estimate off by {b['est_err'] / DEG:.2f} deg "
              f"instead of {a['est_err'] / DEG:.2f}")
    for amax in (2, 6):
        r = Trial(robot, K=K, a_max=amax).run(theta0=10 * DEG)
        print(f"   Acceleration limit {amax} m/s^2: stand-up from +10 deg "
              f"{'works' if r['balanced'] else 'FAILS'}, {r['peak_torque']:.3f} N m per motor, "
              f"{r['peak_speed']:.2f} m/s")

    # 4. Robustness to guesses ----------------------------------------------------
    print("\n4. Robustness: stand up from -7 and +10 deg across the guessed values")
    grid = dict(h_com=[0.15, 0.20, 0.25], k_body=[0.06, 0.12, 0.18],
                I_wheels=[1.2e-4, 2.5e-4, 5e-4], h_imu=[0.05, 0.15, 0.35])
    print("   CoM height 15/20/25 cm x body spread 6/12/18 cm x wheel inertia 0.5x/1x/2x"
          " x IMU height 5/15/35 cm")
    print("   x (no extra delay, bias +0.1 deg/s) or (10 ms extra delay, bias -0.3 deg/s)")
    others = [dict(delay_ticks=0, gyro_bias=0.1 * DEG), dict(delay_ticks=2, gyro_bias=-0.3 * DEG)]
    total = passed = 0
    fails = set()
    worst_torque = 0.0
    for vals in itertools.product(*grid.values()):
        guess = dict(zip(grid.keys(), vals))
        rb = Robot(**guess)
        for extra in others:
            for th0 in (-7 * DEG, 10 * DEG):
                total += 1
                r = Trial(rb, K=K, **extra).run(theta0=th0, seconds=6)
                passed += r['balanced']
                worst_torque = max(worst_torque, r['peak_torque'])
                if not r['balanced']:
                    fails.add(tuple(sorted(guess.items())) + (('start', round(th0 / DEG)),))
    print(f"   {passed} of {total} runs stood up and balanced. Highest torque needed: "
          f"{worst_torque:.3f} N m per motor.")
    for f in sorted(fails):
        print("   failed:", ", ".join(f"{k}={v}" for k, v in f))
    K10 = design_gains(robot, 0.010)
    r = Trial(robot, K=K10, T=0.010).run(theta0=-7 * DEG)
    print(f"   10 ms loop instead of 5 ms (gains recomputed): stand-up {'works' if r['balanced'] else 'FAILS'}")
    for tau in (0.3, 3.0):
        r = Trial(robot, K=K, filter_tau=tau).run(theta0=-7 * DEG)
        print(f"   Filter time constant {tau} s instead of 1 s: stand-up "
              f"{'works' if r['balanced'] else 'FAILS'}")


if __name__ == "__main__":
    main()
