# Lessons learned: simple-balance-bot, version 1

Status: draft for Chris to curate, from a review of the full project history (slice 8, item 5). Sources: `docs/brief.md`, `docs/design.md`, `docs/slices.md`, `docs/decisions.md`, `docs/facts.md`, `AGENTS.md`, the kit's `CHANGELOG.md`, the session memory notes, and the 132 commits from `d19605a` (2026-10-31) to `9edf9f1` (2026-11-09). Each item states the lesson, then the evidence. Items marked *guess* are the reviewer's reading, not something the record states.

**The project in numbers.** Ten calendar days from adopting the kit to slice 7.5 sign-off; 132 commits (peak 33 on 2026-11-05); 11 slices including the spike and two inserted mid-plan (2.5 and 7.5); 114 laptop tests in 2,342 lines; firmware about 2,200-2,900 lines depending on what's counted, against a 1,500 target; page 282 lines against 250; flash 96.8% of the update slot; 179 entries in `docs/knobs.md`.

---

## 1. What went well

### 1.1 The spike before the plan paid for itself on day one

**Lesson:** a throwaway build that proves the platform and every library together, before any kept code, removes the biggest unknown cheaply. Keep doing it.

**Evidence:** slice 0 (2026-11-03, tag `slice-0-spike`) built all twelve libraries on Arduino core 3.3.12, read the IMU, read both drivers and turned both wheels in about 100 lines. It also produced three facts the design had assumed wrong or didn't know: MSCNT counts with the driver disabled (which changed the self-test design the same day), FastAccelStepper's task runs at priority 24 unpinned, and the app was 597 KB without WiFi but 1,156 KB with it. None of the spike's code was kept; the branch was deleted and the tag keeps the commit.

### 1.2 Measured facts with sources, kept apart from beliefs

**Lesson:** `docs/facts.md`'s discipline -- every line says *how we know* and when, and "open questions" are kept separate -- turned debugging from argument into lookup. It is the single most reused doc in the project.

**Evidence:** the per-run tilt calibration (2026-11-06) was derived entirely from facts entries (two skirt-angle sessions, 2026-11-05 and 2026-11-06). The core audit (2026-11-04) is a facts entry that settled three design points. The warnings "two tasks reading GPIO 8 at once gave false low readings" and "loose power wiring has twice caused faults that looked like firmware bugs" are the kind of thing that was lost in the legacy project's 1,000-line diary. The `*Measured by Chris, 2026-11-02*` style citations mean a later reader can judge how much to trust each line.

### 1.3 Logic apart from hardware, with laptop tests, worked exactly as promised

**Lesson:** the `lib/logic/` (no Arduino headers) versus `src/` split let the state machine, controller, estimator, parser and eye animation be tested in seconds on the Mac. Test count grew 4 -> 28 -> 67 -> 68 -> 108 -> 114 across slices and caught real bugs before flashing.

**Evidence:** slice 4's 67 tests covered "every mode change and stop reason in the design." The explain-back fixes in slices 3-5 were mostly verified by native tests alone. `EyeAnimator` (pure, tested) versus `EyeDisplay` (SPI, draw task) in slice 7 followed the same pattern by choice (`decisions.md` 2026-11-07). The one place the pattern was strained is noted in 2.7 below.

### 1.4 Bench tests on the robot as Unity tests, not firmware modes

**Lesson:** putting motor checks in `test/test_bench_*` that run in the real control task via `controltask::start(onTick)` kept every scrap of test code out of the firmware, and the 2026-11-04 decision to install them over WiFi with results on port 8080 made them repeatable without a cable swap.

**Evidence:** slice plan preamble (approved 2026-11-03); `decisions.md` 2026-11-04 ("`controltask::start()` takes an optional per-tick callback"); six bench test directories exist. The 15-minute soak (59 motor sequences, 24,740 page requests) on 2026-11-05 was one such test. The "wait for a start command" change (2026-11-04) after the board reset about every 39 s and re-ran the wheels each time is a safety lesson learned the right way: the test now needs an explicit go.

### 1.5 The `/log` over WiFi (slice 2.5) changed how every later slice was run

**Lesson:** inserting an unplanned slice for a readable log and the reset reason, before the IMU work, was the right call. It made USB-free work the default and gave every later bug report a reset reason.

**Evidence:** slice 2.5 was added on 2026-11-04 and done 2026-11-05 in about 60 lines plus one page line. The board's resets (2026-11-04) were closed as unexplained *with* a plan: "slice 2.5's log gives the reset reason at every boot; start from `docs/facts.md`." The 2026-11-05 decision to drop serial output entirely ("one destination is simpler, and nothing in the log can wait on USB") also removed a blocking path from the firmware.

### 1.6 Approving design points *before* code, per slice

**Lesson:** the pattern "Slice N's design points, approved by Chris before any code" (slices 2 and 2.5) gave the agent a clear brief and gave Chris a one-paragraph decision to make instead of a diff to decode. It should be the default opening of every slice.

**Evidence:** `decisions.md` 2026-11-03 (slice 2, five points) and 2026-11-05 (slice 2.5, five points, including the `RobotLog` naming because `namespace log` clashes with `math.h`). Slices 4-7 did not record such an entry and had larger, more surprising mid-slice changes (see 2.2, 2.3).

### 1.7 The hypothesis-and-test rule found a real root cause

**Lesson:** rule 10 (one hypothesis, a test that would refute it, revert what didn't work) was followed on the hardest bug and it worked. The motor-stall diagnosis is the project's best example of disciplined debugging.

**Evidence:** `decisions.md` 2026-11-06: CoolStep, StallGuard and thermal faults were *ruled out* by DRV_STATUS polling (`aefebde`), per-motor recording was added (`b024d22`, `1354e3c`, `d7be214`), and replay analysis matched 11/11 plateaus to a tiny-speed command exactly 25 ms earlier. The fix (`0884dc9`) is nine lines. Note the memory file `project_tuning-state.md` records that "cs_actual drops from 20->10 were IHOLD standstill current, a symptom not a cause" -- a wrong hypothesis explicitly retired.

### 1.8 Small, why-first commit messages

**Lesson:** 132 commits whose subjects say *why* ("Move StepperTask to core 0, so core 1 only balances"; "Stop writing the log to serial, and close the reserve gap") make the history itself a usable document. This review was possible because of it.

**Evidence:** `git log --oneline`. Compare the legacy project's "months of changes never committed" (kit README).

### 1.9 Recording the unexplained as unexplained

**Lesson:** three anomalies (the wheels going free once, the board's resets, the left MSCNT changing across a restart) were closed by Chris as *unexplained, not fixed*, with what to measure if they return. That is the honest alternative to a speculative patch, and none has recurred.

**Evidence:** `decisions.md` 2026-11-04 and 2026-11-05; `facts.md` Motors and drivers section.

### 1.10 Stand up with the same controller, no launch/catch/settle modes

**Lesson:** Chris's 2026-11-02 call that one balance controller should also stand the robot up was right, and it saved what in the legacy firmware was a tangle of modes.

**Evidence:** brief constraint "One balance controller"; slice 5 passed stand-up from both skirts with no new modules ("Builds: ... No new modules"). The legacy facts record "launching from the skirt usually overshot through upright to the opposite skirt; no stable launch was achieved."

### 1.11 Kit changes made at the moment of need, with the reason recorded

**Lesson:** the kit grew from v0.3 to v0.9 during this project, each change triggered by a specific friction here and recorded in `CHANGELOG.md` with "Why: on the balance bot...". That is the retro loop working continuously rather than at the end.

**Evidence:** v0.7 added rule 3 (libraries first) and rule 16 (readable diagrams) because Chris couldn't read the design's diagrams and found the controller looked home-grown; v0.9 raised the change budget from 150 to 250 because slice 2's first change was 215 lines and "wasn't worth splitting."

---

## 2. What was harder than expected

### 2.1 The firmware line budget was missed by a wide margin, and the miss wasn't surfaced as a decision

**Lesson:** 1,500 lines was "a target, not a limit," but the project passed it in slice 4 (1,587) and ended slice 7.5 at 2,894 by the slice doc's count, with the page at 282 of 250 and flash at 96.8%. Each slice's review *reported* the number but no decision entry re-set the target or said why the overrun was acceptable. The design's module table still says "Total, estimated ~1,090."

**Evidence:** `slices.md` end-of-slice reviews for slices 3 (1,159), 4 (1,587), 7 (2,295), 7.5 (2,894); `design.md` Budgets table. The biggest growth was slice 7's eye (EyeDisplay.cpp 253 lines; the eye went through four rewrites, see 2.5) and slice 5's diagnostic Recorder. Slice 8's acceptance test item 2 still says "under 1,500 lines," which cannot pass as written. *Guess:* the sensible outcome is a decision that re-baselines the budget with the reasons (eye, recorder, calibration), not a cull.

### 2.2 Driving took three designs to get right

**Lesson:** "what the drive setpoint means" was a structural question the design didn't settle, and it cost two reversals. The design said driving "moves the target speed." Slice 6 replaced that with shifting the balance point because the speed approach "fought the balance corrections." Slice 7.5 reversed back to a speed setpoint, this time with body-speed feedback (`wheel_speed + CoM_height * tilt_rate`), because a fixed lean "couldn't move the robot on carpet and was too fast on hardwood."

**Evidence:** `decisions.md` 2026-11-06 ("Drive commands shift the balance point"), 2026-11-08 ("Speed-setpoint driving replaces balance-point shift... The problem was structural, not PID implementation"); commits `228dfc4`, `671563b`. The design's Controller section now matches the final form. The lesson for the kit: when the design names an algorithm from a reference (B-ROBOT EVO2), say which *parts* were taken, because B-ROBOT's speed-loop input and the body-speed term weren't in the first implementation.

### 2.3 Tilt calibration: the IMU bias was a moving target

**Lesson:** a 1-3 deg accelerometer bias that drifts between sessions is enough to make a balancing robot run away, and a fixed offset in `config.h` cannot track it. It took three steps to land on a per-run calibration from a known geometric reference (the skirt angle), and the first per-run attempt was wrong because it used *measured* skirt angles that already contained a session's bias.

**Evidence:** `f8cce40` (tiltOffset knob), `fd7bb6c` (set to 1.4 deg), `f115fe1` (per-run from raw skirt readings -- the robot ran backwards), `53bf270` (bias-corrected +/-11.4 deg from the span of two sessions). `docs/calibration.md` now documents the derivation. Chris's own measurement (robot spun 180 deg on its stand: 1.7 deg then 2.3 deg, same sign) is what separated bias from surface tilt -- the kind of physical check telemetry can't do (see 3.6).

### 2.4 Control-task timing on a shared chip was a slow grind

**Lesson:** getting the worst tick period under 5.5 ms took most of slice 2 and a run of one-change-one-measurement commits. The culprits were not where the design expected: FastAccelStepper's own task on core 1 (not WiFi), the USB tasks, the watchdog's check interval, and later PSRAM bus contention from the eye. Each was found by measurement, not reasoning.

**Evidence:** `facts.md` Motors section lists eight timing runs; `12b26f3` moved StepperTask to core 0 (5,551 -> 5,017 us); `5b1e3ff` made the watchdog look every 5 ms after a 60,014 us stop in the soak; `decisions.md` 2026-11-09 raised the limit to 6.5 ms for the eye's PSRAM reads. The design's original plan (StepperTask pinned to core 1 with the control task) was wrong and the decision text says why: "placement should follow what each task does, not the last microseconds."

### 2.5 The eye grew far beyond its brief

**Lesson:** slice 7's brief was "blinking, as the old firmware did, plus three icons" in about 150 lines. It became a four-rewrite feature: procedural sclera -> Uncanny Eyes compressed bitmaps decompressed to PSRAM (`c86263a`, 3,374 insertions), Cartesian iris -> polar texture (`a9dcb65`), gaze animations with smoothstep easing (`b9d1b1b`, `74f4b18`), then four more icon/eyelid polish commits in slice 7.5. It raised the tick budget, filled flash to 96.8% and added the 8 KB setup-stack problem (see 4.9).

**Evidence:** `slices.md` slice 7 "Also in this slice" paragraph; `decisions.md` 2026-11-07 and 2026-11-09. None of this was wrong per se -- Chris asked for each step -- but none had a slice-plan or decision entry *before* the code, unlike slices 2 and 2.5. *Guess:* this is where rule 7 (ask before adding) was applied loosely because the additions were visual, not knobs.

### 2.6 Hardware anomalies that may never be explained consumed a day

**Lesson:** the 2026-11-04 resets (power-on and brownout reasons, chatter heard only during resets, started about three hours after charging, stopped on their own) and the one free-wheel event took a bench day and seven facts entries, and were closed unexplained. That's a legitimate outcome, but it shows how much of a hardware project's time goes to events that can't be reproduced.

**Evidence:** commits `4a10e6f`, `0dd1d07`, `842bf12`, `c5f0ada`, `9a2b62f`; `decisions.md` 2026-11-05. The power-rail fact ("no bulk capacitor on that rail") was found during this and feeds section 5.

### 2.7 The Recorder, planned at 60 lines, became the main diagnostic instrument

**Lesson:** the design's "last 10 s as a CSV" trial recorder was too thin for real debugging. It was overhauled mid-slice-5 to PSRAM, 60 s, per-motor positions and speeds, step-generation diagnostics, DRV_STATUS fields, conditional recording and a chunked download that doesn't block the control task. The stall diagnosis depended on it.

**Evidence:** `1354e3c` commit body: "A left-motor stall during a balance test couldn't be diagnosed because the Recorder only stored tilt/accel/steer... the client disconnected and the data was lost." Also `d7be214`, `b024d22`. Lesson for the design step: a hardware control project's recorder is a first-class module, not a nicety; plan it with the per-actuator fields from the start.

### 2.8 Agent tooling friction with the local network

**Lesson:** a surprising amount of time went to the *agent's* environment, not the robot's: the Bash sandbox blocks LAN TCP (errno 65) even with sandboxing disabled; a cloud session's shell is a VM that ArduinoOTA can't call back to; the desktop app once lost the local network entirely; `curl balancebot.local` takes 5 s without `-4`. Each caused at least one false diagnosis of the robot.

**Evidence:** `facts.md` Network and tools section (five entries); `decisions.md` 2026-11-03 ("Hardware work runs in a local Claude Code session"); memory notes `feedback_ota-via-terminal.md` and `feedback_tuning-protocol.md`. See 3.5 for the process fix.

### 2.9 Self-test ambitions had to be cut twice

**Lesson:** the design wanted a startup self-test that proved the step signal reached each driver via MSCNT. Slice 0 showed MSCNT counts while disabled (so the test could run without twitching), then slice 2 showed MSCNT glides with interpolation, drifts across resets, and says nothing about the motor or its wiring. The test was cut to "both drivers answer and hold their settings" and the gap accepted.

**Evidence:** `decisions.md` 2026-11-03 and 2026-11-04; `facts.md` entries on MSCNT glide (80 ms to settle), the 1008 -> 993 change across a restart, and "Reading the counter reliably also took longer than the check was worth." A good example of rule 13 (push back and propose a compliant alternative) applied to the design's own ambition.

---

## 3. Process improvements

### 3.1 `check.py` earned its place; extend it to budgets

**Lesson:** the pre-commit check against the class diagrams and `docs/knobs.md` caught drift on its very first run (a second public function in `Units`) and forced design updates in the same commit throughout. It did not, however, check the line and flash budgets, which is where the project actually drifted (2.1). Add budget checks (firmware lines, page lines, file lines, flash percent from the last build) that *warn*, and a "not built yet" list that must match the slice plan.

**Evidence:** `decisions.md` 2026-11-03 ("`Units` makes only `toMicrosteps()` public"); `tools/check.py` is 207 lines; `1354e3c` fixed two parser gaps (preprocessor guards, `const Tick&` return types), so it needs maintaining but is cheap. Proposed for the kit at the retro per the 2026-11-03 decision; this is that proposal.

### 3.2 The explain-back review is the best idea in this project; make it a kit rule

**Lesson:** a fresh agent describing the code from the code alone, compared against the design by Chris, found 5 + 3 + 9 + 6 + 6 + 2 + 2 + 1 = 34 findings across seven slices, several of them real bugs (two watchdog races in `e00d805`, cross-task atomicity in `e2f6281`, the drive-interval leak in `2239371`, the stale page gains in `612d46d`). It also caught *design* drift the other way (`BalanceController` was own code, not QuickPID; `GainsBox` missing from the module table).

**Evidence:** every slice's "Explain-back review" paragraph in `slices.md`. Two refinements the record suggests: (a) the review generated seven commits in slice 3 without a flash, which led to the smoke-test rule (3.3); (b) by slice 7 the reviewer was re-reporting "10 pre-existing observations from earlier slices," so give it the previous review's accepted observations to suppress.

### 3.3 Smoke test on hardware after every review -- keep it

**Lesson:** the rule added 2026-11-05 ("Every slice ends with a smoke test on the robot before sign-off") exists because native tests can't catch integration bugs, and it was justified immediately: `9f93600` (self-test and motor enable in the same tick, tripping the watchdog) was a hardware-only bug introduced by review-driven refactoring.

**Evidence:** `decisions.md` 2026-11-05; `25c1327`; slices 5, 6, 7 and 7.5 each record a final smoke test.

### 3.4 Record per-slice design points *before* code, every slice

**Lesson:** slices 2 and 2.5 opened with an approved list of design points and ran smoothly; slices 5-7 did not, and that's where the drive-model reversals, the eye's growth and the budget overrun happened without a decision entry. Make "approved design points for this slice" a required first commit of each slice, even when the answer is "no changes."

**Evidence:** compare `decisions.md` 2026-11-03/-05 entries with the 2026-11-06 to -08 entries, which are mostly *after-the-fact* records ("replacing the 2026-11-06 entry"). Chris's own kit says the design is the map; the map should be updated before the trip.

### 3.5 Write the agent's environment constraints into AGENTS.md, not memory

**Lesson:** four things about *how the agent reaches the robot* were learned the hard way and stored in session memory, where context compaction lost them at least once: use the Terminal panel for anything that touches the LAN, never the Bash tool; never the browser pane; resolve the IP with `dns-sd -G v4` first; ask Chris what he saw before changing anything. These are project rules, so they belong in `AGENTS.md`'s "Never without the owner's OK" / "At the start of every session" blocks and in the kit's `AGENTS.template.md` as a "Reaching the hardware" section.

**Evidence:** memory notes in `~/.claude/projects/-Users-chrisk-code-simple-balance-bot/memory/`; `facts.md` Network and tools; `decisions.md` 2026-11-03.

### 3.6 "Ask what the owner saw" should be a debugging rule

**Lesson:** during slice 5 tuning, "multiple changes were made based on telemetry assumptions... when the real cause might have been visible to Chris." Telemetry at 1-10 Hz misses wheel slip, floor edges, cable drag and mechanical binding. Add to rule 10: after a failed hardware run, report what the data shows, then ask the owner what they observed, before stating the hypothesis.

**Evidence:** `feedback_ask-before-changing.md` (2026-11-06); the tilt-bias discovery (2.3) came from Chris spinning the robot on its stand, not from the recorder.

### 3.7 The doc set drifted in three small ways

**Lesson:** keep the "docs" list in `AGENTS.md` authoritative and prune at every slice end. Specifically: (a) `docs/controller.md` and `tools/balance_sim.py` describe an LQR gain set and a complementary filter that the approved design replaced with the B-ROBOT cascade and Fusion; nothing references them and the brief's risk 1 (which the simulation served) was removed on 2026-11-02; (b) `docs/calibration.md` wasn't in `AGENTS.md`'s docs list; (c) slice 6 had no "Results" block in `slices.md`.

**Evidence:** `grep` for `controller.md` and `balance_sim` finds no references outside the file itself; `AGENTS.md` Docs line; `slices.md` section 6 ends at "Size." *Guess:* `controller.md`'s physics argument ("why wheel acceleration, not speed") is worth keeping, but it should say the gains and filter are historical.

### 3.8 Knobs: the register is good, the count is not small

**Lesson:** `docs/knobs.md` has 179 entries. Many are pins, fixed facts and enum values rather than tunables, so the number overstates it, but the design budget of "~10 tunable parameters per subsystem" was never re-checked against it. Separate the register into *facts and pins*, *design parameters* and *tunables*, and have the end-of-slice review report the tunable count per subsystem.

**Evidence:** `docs/knobs.md` (185 lines, no section headings); `design.md` Budgets; the slice 5 "Also in this slice" paragraph alone added five knobs, and slice 7.5 replaced two drive knobs with three.

### 3.9 Slices sized by doubt, with room to insert

**Lesson:** the plan survived two inserted slices (2.5 and 7.5) and a scope expansion (icons into 7; review items into 8) because slices were numbered and each had its own acceptance test. The "0.0.N matches slice number" version scheme (2026-11-05) made it trivial to know what firmware was on the robot. Keep both.

**Evidence:** `slices.md` table; `decisions.md` 2026-11-04 (2.5), 2026-11-06 (7.5), 2026-11-07 (icons), 2026-11-09 (slice 8); `3744ea9`.

### 3.10 Model tiering was not applied as the kit prescribes

**Lesson:** every commit in the history is attributed to a top-tier model (61 Opus 4.6, 71 Opus 5.5); none to Sonnet or Haiku. Rule 17 says code and tests should go to the fast tier and chores to the small tier. Either the rule is wrong for a hardware project where every change needs judgement about timing and safety, or it wasn't tried. Decide which at the retro and change the kit text accordingly.

**Evidence:** `git log --format=%b | grep Co-Authored-By`; kit README "Choosing models and agents." *Guess:* the sessions ran as single top-tier sessions that did everything inline, and the subagent rule (18) was mostly used for reviews.

### 3.11 The kit's process docs 04-07 are still unwritten

**Lesson:** `docs/kit/process/` holds 00-03 (existing code, brief, design, slices). The build loop, debugging, review-and-prune and retro steps are described only in the README table and the AGENTS template. Slice 8 adds `07-retro.md`; the build-loop and debugging docs should capture what this project actually did (3.2-3.6) while it's fresh.

**Evidence:** `ls docs/kit/process`; kit README "Roadmap."

---

## 4. Technical insights

### 4.1 FastAccelStepper commits to a pause chain at tiny speeds

**Lesson:** passing a speed near zero (0.0005 m/s) makes the ramp generator compute a step period of millions of ticks and commit to a pause that ignores later speed and direction commands until it expires. For a balancing robot, which lives at zero speed, clamp the commanded speed to a minimum magnitude in the commanded direction (here 0.01 m/s, worst-case period ~20 ms). Do *not* use a dead band: the controller needs authority exactly at zero.

**Evidence:** `decisions.md` 2026-11-06; `0884dc9`. The earlier direction-reversal bench test couldn't reproduce it because reversing at 4 m/s^2 crosses zero too fast to trigger the chain.

### 4.2 Put FastAccelStepper's task on the *other* core from the control loop

**Lesson:** `StepperTask` runs at priority 24 (above anything you can create) and wakes every 4 ms. On the control task's core it was the one thing delaying ticks (5,551 -> 5,017 us when moved). The hardware (RMT) makes the pulses, so the task only refills queues and is fine on the WiFi core.

**Evidence:** `facts.md` Platform and Motors sections; `12b26f3`; `decisions.md` 2026-11-04.

### 4.3 ESP32-S3 PSRAM reads on one core stall flash reads on the other

**Lesson:** flash and PSRAM share the SPI bus. An 80 KB sclera texture read every frame from core 0 adds up to ~1 ms of jitter to a core-1 task executing from flash. Budget for it (5.5 -> 6.5 ms here) or keep hot control code in IRAM.

**Evidence:** `decisions.md` 2026-11-09; slice 7 result 3 (worst tick 6,175 us over 5 minutes, balance unaffected).

### 4.4 A watchdog's worst case is interval + check period; check often

**Lesson:** a 50 ms stall limit checked every 10 ms gives a 60 ms worst case, which the soak hit exactly (60,014 us). Checking every 5 ms brought it to 55 ms. Also: read the stall clock *after* the last-tick timestamp, or a tick landing between the two reads wraps the difference and stops the motors spuriously.

**Evidence:** `5b1e3ff`, `c5f0ada`, `e00d805`; `decisions.md` 2026-11-05.

### 4.5 TMC2209 over UART: 4 ms per register read, and "readback" is partly the library's copy

**Lesson:** each register read costs about 4 ms, so a self-test of a dozen reads is 48 ms -- a whole watchdog interval -- and must run with the motors off and the watchdog paused. IRUN lives in a write-only register, so TMCStepper's `rms_current()` readback is mostly its own cached value; only `vsense` comes from the chip. Don't build a self-test that trusts it.

**Evidence:** `facts.md` Motors section (2026-11-04 entries); `decisions.md` 2026-11-04.

### 4.6 MSCNT is the driver's microstep-table position, not the motor's

**Lesson:** it counts STEP pulses with the driver disabled, glides for ~80 ms after a step when interpolation is on, and can change across a reset with no steps sent. It proves the STEP wire reaches the driver and nothing else.

**Evidence:** `facts.md` slice 0 and slice 2 entries; `decisions.md` 2026-11-03/-04.

### 4.7 Energised stepper drivers raise the gyro noise floor

**Lesson:** the stillness threshold for gyro calibration had to go from 1.0 to 2.0 deg/s because the noise floor with drivers energised peaks around 1.3 deg/s. Calibrate with a threshold measured on the real robot, powered as it will run.

**Evidence:** `22cd715`; `slices.md` slice 3 "Also in this slice."

### 4.8 Accelerometer bias drifts 1-3 deg between sessions; calibrate against geometry

**Lesson:** with Fusion v1.3.3 the residual gyro drift was excellent (0.08 deg over 60 s) but the accelerometer's zero moved session to session. Resting on a skirt gives a repeatable physical angle; the true angle is half the front-minus-back span (bias cancels), and the per-session bias is `measured - true`. Derive the true angle from two sessions, not one.

**Evidence:** `docs/calibration.md`; `53bf270`; `facts.md` Behaviour section.

### 4.9 The Arduino setup task's stack is 8 KB; heap-allocate big decompressor state

**Lesson:** the ROM `tinfl_decompressor` struct is 11 KB and overflowed the setup stack. Allocate it on the heap (or PSRAM) and free it after inflating.

**Evidence:** `c86263a` commit body.

### 4.10 `namespace log` won't compile on the robot

**Lesson:** it clashes with `log()` from `math.h` on the ESP32 toolchain though Apple clang accepts it; and `Types.h` collides with framework headers. Prefix project-wide names (`RobotLog`, `RobotTypes`).

**Evidence:** `decisions.md` 2026-11-05 and 2026-11-06.

### 4.11 USB CDC writes can block for 250 ms; never print from the control task

**Lesson:** `USBCDC::write` takes a semaphore. The design's "it never prints" rule and the event-queue log (`robotlog::event()`) exist for this reason. The spinlock must guard only the buffer, with the serial write after release -- and then the project dropped serial entirely.

**Evidence:** `decisions.md` 2026-11-05 (two entries); `design.md` Timing.

### 4.12 Two tasks reading the same ADC pin give false lows

**Lesson:** concurrent `analogRead` on GPIO 8 returned exactly 3/4 or 2/4 of the true value. Keep each ADC channel to one reader.

**Evidence:** `facts.md` 2026-11-05 entry; `c5f0ada`.

### 4.13 Core 3's WiFi stack is half the app

**Lesson:** the spike without WiFi was 597 KB; slice 1 with WiFi was 1,156 KB. The 4 MB Feather's 1,408/1,442 KB OTA slot is tight from day one; the eye assets took it to 96.8%. A future build with more features needs either a bigger-flash board or a partition scheme change.

**Evidence:** `slices.md` slice 0 and slice 1 results, slice 7 review.

### 4.14 Speed-setpoint driving needs body speed, not wheel speed

**Lesson:** feeding the speed loop `wheel_speed` alone makes it fight the tilt corrections (the wheels move backwards to lean forwards). Using `body_speed = wheel_speed + CoM_height * tilt_rate` lets the PI integral find the lean angle for any surface. This is the single most important controller insight of the project.

**Evidence:** `decisions.md` 2026-11-08; `671563b`; `design.md` Controller.

### 4.15 Fixed gains were robust across surfaces once the structure was right

**Lesson:** the slice 7.5 question "QuickPID / adaptive gains / fixed gains" resolved to fixed gains (tilt Kp 1.0, Kd 0.1; speed Kp 4.0, Ki 0.8) after the setpoint fix. When a controller fails across conditions, suspect the structure before adding adaptivity.

**Evidence:** `slices.md` slice 7.5 results; `decisions.md` 2026-11-08 closing the QuickPID revisit.

### 4.16 Hand-rolled PID was the right call over QuickPID

**Lesson:** two PI/PD loops with derivative-on-measurement, anti-windup and output limits came to about 50 lines, were trivially testable, and never needed the library's features. The design was corrected to say so.

**Evidence:** `decisions.md` 2026-11-06 fix (5); `lib/logic/BalanceController.cpp`.

### 4.17 Drive abort on tilt-rate spike

**Lesson:** an 80 deg/s tilt-rate threshold while driving, zeroing the drive target and holding it for the command timeout, stops the robot pushing into an obstacle or pitching on a carpet lip. Cheap and reuses existing timers.

**Evidence:** `decisions.md` 2026-11-08.

### 4.18 Platform and tooling

- PlatformIO on pioarduino needs Python 3.10-3.14; macOS's 3.9 fails. `uv tool install --python 3.13 platformio` works (`design.md` Build and test).
- `curl -4` for `.local` names on macOS; without it the IPv6 lookup takes ~5 s and trips short timeouts (`facts.md`).
- `WiFiMulti` joins only during the first ~15 s scan and never retries after falling back to the hotspot; "no WiFi reconnect" was noted at slice 7.5 as a non-blocker (`facts.md`; `slices.md`).
- `uxTaskGetSystemState()` costs ~1 ms per call; never leave it in firmware or run it during a timing check (`facts.md`).
- An iPhone hotspot is only visible with the phone's WiFi on but unjoined, and "Maximize Compatibility" on (`facts.md`).

---

## 5. Hardware observations

The existing draft's six items (bumpers, blade fuse, wired BMS link, rail decoupling, use cases before form factor, higher-resolution display) all stand. The history adds evidence to some and adds new items.

### 5.1 Bulk capacitance on the pack rail (supports the existing "Power supply decoupling" item)

**Evidence:** the schematic read on 2026-11-04 shows both drivers' VM and the 5 V regulator sharing the XT60 rail with only C1 (0.1 uF, on the sense node); the driver modules' own capacitors are of unknown rating. The same day the board brownout-reset repeatedly on the robot's power path during motor ramps, with motor chatter heard only then. Unproven cause, but the only reset reasons read were power-on and brownout.

### 5.2 The board is powered through its USB port only

**Lesson:** the Feather gets power only via USB (from the laptop or the robot's 5 V path), so pulling a laptop cable mid-run kills the board even with the battery in, and a laptop-powered run doesn't test the real power path. Next revision: feed the Feather from the regulator directly (VBUS/BAT pin) so USB is data only.

**Evidence:** `facts.md` Power and wiring (2026-11-04); slice 2 runs had to be repeated "on the robot's own USB power path."

### 5.3 Bring the reset line out, and consider a driver power switch

**Lesson:** the Feather's reset goes to an unused expansion port, and a WiFi reboot doesn't power-cycle the drivers, so a driver fault (the right driver's open-load / ignore-STEP episode in the legacy logs) needs a full power cycle. A GPIO-controlled driver power switch, or at least a reachable reset, would make Fault recovery remote.

**Evidence:** `facts.md` Power and wiring (2026-11-05) and Motors section; `design.md` Modes ("A power cycle clears it, since a restart over WiFi doesn't reset the drivers").

### 5.4 Confirm the sense resistor and the actual motor current

**Lesson:** the driver current setting is only as real as the sense resistor value, which the config says is 0.11 ohm but was never confirmed on the fitted BTT TMC2209 modules. Measure it, or read it off the part, and record it.

**Evidence:** `facts.md` Motors section ("the fitted part isn't confirmed"); `design.md` Parameters.

### 5.5 No encoders means no ground truth for slip, missed steps or torque margin

**Lesson:** open question 3 is still open after v1: speed is estimated from steps sent. Driving across carpet lips showed the 100 mm wheels' mechanical limit, and the stall diagnosis would have been one hour instead of a day with wheel encoders. For v2, either encoders or at least a current-based stall detect wired to an interrupt.

**Evidence:** `facts.md` open question 3; `671563b` ("Thick carpet lips remain a mechanical limit of the 100 mm wheels"); slice 5's diagnostic commits.

### 5.6 IMU mounting: give it a reference surface, and keep it off the driver board

**Lesson:** the per-session bias problem (4.8) and the ~1.5 deg offset on the stand both point to an IMU that is hard to zero mechanically. Mount it with a machined or jigged reference to the axle line, and note that the gyro noise floor rises with the drivers energised (4.7) -- distance or shielding from the drivers may help.

**Evidence:** `facts.md` IMU section; `22cd715`; `docs/calibration.md`.

### 5.7 Battery sense: one divider, one reader, 6.08 scale

**Lesson:** the 100k/20k divider's nominal 6.0 read 0.20 V low; the measured scale is 6.08. The ADC gives false lows if two tasks read it. A future board could put the sense on a dedicated ADC with a buffer, or read the BMS directly (existing item).

**Evidence:** `facts.md` open question 6; `4596b9a`; the 2026-11-05 ADC entry.

### 5.8 The 4 MB flash / 2 MB PSRAM Feather is at its limit

**Lesson:** 96.8% flash with the eye assets, and PSRAM shared-bus jitter on the control loop (4.3). A next board with 8-16 MB flash (and ideally octal PSRAM) would remove both constraints and makes a higher-resolution display (existing item) feasible.

**Evidence:** slice 7 and 7.5 reviews; `decisions.md` 2026-11-09.

### 5.9 Wiring faults look like firmware bugs -- twice before and perhaps once during v1

**Lesson:** the legacy fact ("loose power wiring has twice caused faults that looked like firmware bugs") was reinforced: Chris believes the right driver's STEP-ignoring episode was motor wiring fixed when the wires were extended. Put connectors with positive latching on the motor and power runs, and make "check the wiring" the first line of the debugging rule for this hardware.

**Evidence:** `facts.md` Power and wiring; `decisions.md` 2026-11-04.

### 5.10 A stand that holds the robot at a known angle

**Lesson:** several measurements (gyro bias, accel bias, skirt angles) depended on resting the robot on a skirt or a stand "about 1.5 deg from vertical." A stand with a known, repeatable angle, or a levelling foot, would make the calibration derivation one session instead of two and give a true zero reference.

**Evidence:** `facts.md` IMU section; `docs/calibration.md`.

---

## Candidate kit changes, in one list

For `process/07-retro.md` and the next kit version, drawn from sections 3 and 2:

1. Rule: each slice opens with a committed, approved list of design points (or "none"). (3.4)
2. Rule: the explain-back review is part of the end-of-slice gate; give it the previous accepted observations; follow it with a hardware smoke test. (3.2, 3.3)
3. `check.py` (or a kit script) warns on line, file and flash budgets and lists "not built yet" against the slice plan. (3.1)
4. `AGENTS.template.md` gains a "Reaching the hardware" section for environment constraints (sandbox, terminal, browser, name resolution). (3.5)
5. Rule 10 gains: after a failed hardware run, ask the owner what they saw before the hypothesis. (3.6)
6. Knob register split into facts/pins, design parameters and tunables, with the tunable count per subsystem reported at slice end. (3.8)
7. Rule 17's model tiers: either apply them or state when a project is exempt. (3.10)
8. Design step: a recorder/telemetry module is first-class in any control project; plan per-actuator fields. (2.7)
9. Design step: when naming a reference algorithm, list which parts are taken and which inputs it needs (the body-speed term). (2.2, 4.14)
10. A budget overrun gets a decision entry re-baselining it with reasons, not just a number in the slice review. (2.1)
