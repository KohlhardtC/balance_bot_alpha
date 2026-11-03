# Decisions

Each decision, why, and when. To change one, add a new entry that replaces it; don't edit the old one.

## 2026-10-30

- **Rewrite from scratch, in a new repo.** The old firmware is frozen at tag `legacy-v1` in `~/Documents/Claude/Projects/2 wheel robot project`. Why: its 5,000-line `main.cpp` couldn't be explained, and its ~40 tuning parameters were added as patches; refactoring in place would inherit that structure.
- **Version 1 balances, and drives from a web interface.** Why: the owner's goal for v1.
- **Keep the current hardware; change software only.** Why: the owner wants to improve the software before touching hardware.
- **Voice (talk and listen) is out of scope.** Why: it needs new hardware, so it isn't being considered now.
- **No old code carried over yet.** A candidate for the design to consider: the timer-driven step generator (`PulseStepper`), which is small, tested and doesn't depend on the old control approach.
- **New network credentials.** The old firmware's WiFi and update passwords stay in the legacy project; the design picks new ones.

## 2026-11-02

- **The robot joins your WiFi, with its own hotspot only as a fallback.** At startup it tries the networks it knows, such as home WiFi and a phone hotspot. If none is in range, it starts its own hotspot, as the old firmware did. Laptop and phone stay on their usual network with internet, and reach the robot by name (for example `balancebot.local`) or IP address. Why: joining the robot's hotspot cut the owner's devices off from the internet. The design must also handle:
  - WiFi passwords live in a secrets file that git ignores, never in the repo.
  - WiFi carries only drive commands; balancing never depends on the network. If commands stop arriving for about half a second, the robot stops driving and balances in place.
  - The ESP32-S3 is 2.4 GHz only, so home WiFi needs a 2.4 GHz band, and an iPhone hotspot needs "Maximize Compatibility" turned on.
  - Some Android phones can't resolve `.local` names, so there needs to be another way to find the robot, such as showing its IP address on the eye display at startup or a fixed address from the router.
- **Firmware updates over WiFi are in version 1.** Why: Chris relies on them.
- **About 1,500 lines is a target, not a limit.** The firmware should stay under it, not counting tests. Why: there's no way to know it's achievable until it's built.
- **Standing up from the skirt is in version 1, done by the same balance controller.** No separate launch, catch or settle modes unless testing shows they're needed, and then only with Chris's OK. Why: Chris's view is that those modes added complexity that wasn't needed and that the balance controller can likely handle standing up. One old trial (2026-09-22) started at about 11° and balanced with a single controller.
- **Reading the BMS is out of version 1; RS485 is a candidate for version 2.** Version 1 measures battery voltage with the existing divider. Why: RS485 needs a transceiver, which is a hardware change, and version 1 is software only.
- **The version 1 brief is approved.** From here on, only Chris changes it, and each change gets a line here.
- **Eye animations are in version 1** (a change to the approved brief, at Chris's request). They run while the robot balances and drives, and drawing them must never disturb balancing. Why: Chris wants them in version 1. The old firmware paused the eye whenever the motors were on, so the design has to remove that conflict.
- **Brief risk 2 removed.** Chris measured the wheel diameter, mass and centre-of-mass height, now in `docs/facts.md`, so they're no longer unknown.
- **Brief risk 1 removed, and facts open question 1 closed** (a change to the approved brief, at Chris's request). Why: Chris believes the old firmware failed mainly because its code grew too complex for him to help debug, and he's wary of relying on a simulation whose flaws would be hard to spot. The design rests on proven libraries and B-ROBOT EVO2's published controller structure instead, with the gains tuned on the bench.
- **The version 1 design is approved** (`docs/design.md`), with all nine of its choices: FastAccelStepper on Arduino core 3.1 or later through pioarduino, so `PulseStepper` isn't carried over and stays in `legacy-v1` as the fallback; QuickPID, x-io Fusion, Adafruit LSM6DS, TMCStepper, ArduinoJson, ESPAsyncWebServer with AsyncTCP, and Adafruit SSD1351 with GFX; own code only for the supervisor, the eye animation and the control watchdog; the legacy iris image reused; Stand up and Stop buttons on the page; live gains for bench tuning, never saved; a trial recorder; new credentials in a git-ignored `secrets.h`. Why: Chris approved the choices after reviewing the second draft.
- **Fresh-eyes review fixes,** added after Chris approved the choices: one-shot commands go through an event group so a drive command can't overwrite them; updates are answered only in Resting or Fault, with the motors off before any flash write; a Fault mode for an IMU or driver that doesn't answer; stops for 0.5 s at the speed cap and for IMU faults; core placement and the watchdog's limits stated; the target tilt limit cut from 8 to 5 degrees to stay inside the rear skirt. Why: an independent review found these gaps; none changes the approved choices.

## 2026-11-03

- **The version 1 slice plan is approved** (`docs/slices.md`): a spike on Arduino core 3 and the libraries first, then eight slices. It adds one thing to the design: bench checks that move the motors run as Unity tests on the robot (`pio test -e feather`), so no test code ends up in the firmware; slice 2 adds the command to `docs/design.md` and `AGENTS.md`. Why: Chris approved the plan without changes.
- **Slice 0 is done** (Chris signed off). Version 1 stays on Arduino core 3.3.12 (pioarduino 55.03.312-1), with the library versions listed in `docs/slices.md`. None of the spike's code is used: the branch `spike/platform` is deleted, and the tag `slice-0-spike` keeps its commit. Why: all five checks passed, and the spike was throwaway by plan.
- **The Stand up self-test runs with the motors disabled** (a design change, with Chris's OK). Each driver's step counter must still move when sent a few microsteps, but the wheels no longer twitch. Why: slice 0 showed the counter counts while a driver is disabled.
- **A `Units` module converts metres to microsteps** (a design change, with Chris's OK). It's a pure header in `lib/logic/` that only `Motors` uses, so the rule that only `Motors` deals in steps still holds, and slice 1's first laptop test has something to test. Why: no module in the design owned the conversion.
- **Two automated checks, and an explain-back review at the end of each slice** (process additions, at Chris's request). `tools/check.py` runs before every commit and fails when the code grows a module, public function or dependency the design's class diagrams don't show, or a knob (constant, enum value, `#if`, build flag) missing from the new `docs/knobs.md`. At each slice's end, a fresh agent describes the code from the code alone, and Chris compares that with the design. Why: the old firmware's problem was code that piled up while debugging, one reasonable-looking patch at a time, which reviewing each change alone doesn't catch. They're tried here first, and proposed for the kit at the retro if they earn it.
- **`Units` makes only `toMicrosteps()` public.** The first run of the check caught a second public function the design didn't show; it was only used inside `toMicrosteps()`, so it was folded in.
- **Slice 1 is done** (Chris signed off). All six checks passed on the robot; results in `docs/slices.md`. Why: the robot joins WiFi or starts its hotspot, serves the page and installs updates over WiFi, and the explain-back review matched the design.
