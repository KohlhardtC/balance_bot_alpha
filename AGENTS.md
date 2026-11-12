# AGENTS.md

<!-- Instructions for AI coding agents, loaded at the start of every session. Made from ck-vibe-code-kit's templates/AGENTS.template.md. Keep this file under 200 lines; project detail belongs in docs/. -->

This project follows **ck-vibe-code-kit v0.9** (commit `7d4308d`). A pinned copy of the kit is in `docs/kit/`, and `docs/kit/README.md` explains the full process. Never edit `docs/kit/` here: change the kit itself, then re-copy.

## Project

- **What it is:** Firmware for a two-wheeled self-balancing robot that balances and drives from a web page. Hardware: Adafruit Feather ESP32-S3, two NEMA 17 steppers on TMC2209 drivers, LSM6DSOX IMU (details in `docs/facts.md`).
- **Owner:** Chris, who approves the design, the slice plan and every change.
- **Docs:** `docs/brief.md`, `docs/design.md`, `docs/slices.md`, `docs/decisions.md`, `docs/facts.md`, `docs/calibration.md`
- **Legacy reference:** `~/Documents/Claude/Projects/2 wheel robot project`, frozen at tag `legacy-v1`. Read it to look things up; never copy its code without a decision in `docs/decisions.md`.
- **Build:** `pio run -e feather`, set up in the first slice
- **Test:** `pio test -e native`, set up in the first slice
- **Bench tests on the robot:** `pio test -e feather_ota -f <test> --without-testing`, then `curl balancebot.local:8080` for the result. They install over WiFi and turn the motors by themselves, so they need the owner's OK, with him there. USB (`pio test -e feather`) is the fallback.

## Never without the owner's explicit OK

- Deleting files, branches or data.
- Pushing, deploying or publishing anything.
- Flashing firmware over USB, enabling the motors, or running anything that can make the robot move. Installing firmware over WiFi is fine without asking (`docs/decisions.md`, 2026-11-03), as long as it can't turn the motors.
- Changing anything in the frozen legacy project.

## At the start of every session

1. Run `git status`. If there's uncommitted work, raise it before anything else.
2. Read the docs listed above. If any is missing, the next step is writing the first missing one (brief, then design, then slices), not code.
3. Find the current slice in `docs/slices.md`, and its acceptance test.
4. Say in two or three lines what you plan to do next, then wait for the owner's OK.

## After every change

1. When the step works and its tests pass, commit it with a message that says why. The pre-commit hook runs `python3 tools/check.py`: the code must match the design's class diagrams, and every knob must be in `docs/knobs.md`. Don't bypass it; fix the code, or ask Chris to approve the design change or the knob. If it changed a module's public functions, dependencies or modes, update the diagrams in `docs/design.md` and re-render their images in the same commit.
2. Report what changed, why, how it was tested, and what the owner should look at closely.
3. Wait for the owner's review before starting the next step.

## At the end of every slice

1. `python3 tools/check.py` passes, and its "not built yet" list matches the slices still to come.
2. **Explain-back review:** a fresh agent, given only the code (not the design, the other docs or this conversation), writes a short paragraph per module: what it does, what it depends on, and anything it found hard to follow. Chris compares that with `docs/design.md`. Each difference is drift to fix in the code, or a design change for Chris to approve.
3. The kit's end-of-slice review: budgets, nothing unused left, and Chris can explain each module.
4. **Final smoke test on the robot.** Flash the last commit and verify the slice's acceptance-test items on hardware. If the explain-back review changed code, this catches anything the native tests can't (`docs/decisions.md`, 2026-11-05).

## Waivers

The owner can waive a MUST rule for one specific case by saying so explicitly. Record each waiver, and why, in `docs/decisions.md`.

<!-- kit:rules:begin. Paste the "Rules" section of docs/kit/README.md here, unchanged. -->
## Rules

**MUST** is a hard rule: the agent stops and asks before breaking it. **SHOULD** is the default: deviate only with a stated reason. Each rule names the failure it prevents.

### Before writing code

1. **MUST NOT** write code for any scope without an approved design. *Prevents: code that grows by accretion, with nothing to measure it against.*
2. **MUST** work one slice at a time. The next slice starts only after the current one passes its acceptance test and is committed. *Prevents: half-finished features stacking up.*
3. **MUST** build on existing, battle-tested libraries and published algorithms before writing new code. The design names, for each module, the library or the published algorithm (with a working reference) it's built on. New code is for what nothing existing does well, with the reason stated; each library still needs the owner's OK (rule 7). *Prevents: home-grown versions of solved problems, which bring their own bugs, and designs that look invented even when they aren't.*

### Every change

4. **MUST** keep each change small enough to review: about 250 lines, not counting tests or generated files. Split anything bigger, or get approval first. *Prevents: changes nobody actually reads.*
5. **MUST** end each change with what changed, why, how it was tested, and what the owner should look at closely. *Prevents: rubber-stamp reviews.*
6. **MUST** commit after every working step, with a message that says why. *Prevents: months of work with no history and no way back.*
7. **MUST** ask before adding a mode, flag, tunable parameter or dependency, with a one-line justification. *Prevents: 40 tuning knobs.*
8. **SHOULD** delete the old approach in the same change that replaces it. *Prevents: dead code and duplicate paths.*
9. **SHOULD** keep logic (math, state machines, parsing) separate from hardware and I/O, with tests that run on the dev machine. *Prevents: logic that can only be tested by flashing hardware.*

### Debugging

10. **MUST** state a hypothesis, and the test that would confirm or refute it, before changing code to fix a bug. One hypothesis at a time; revert what didn't work. *Prevents: stacked patches that bury the real cause.*
11. **SHOULD** keep experiments on a branch, then delete or promote them deliberately. *Prevents: debug code becoming permanent.*

### Honesty

12. **MUST** label guesses as guesses, and flag assumptions about hardware, physics and APIs. *Prevents: confident advice that doesn't fit the actual system.*
13. **MUST** push back when a request conflicts with these rules or the design, and propose a way that complies. *Prevents: the process quietly eroding.*

### Docs and sessions

14. **SHOULD** keep project docs short and current: brief, design, slice plan, decisions, hardware facts. A running diary is not a doc. *Prevents: knowledge buried where nobody can act on it.*
15. **SHOULD** start a fresh agent session for each slice. The docs are the memory, not the chat. *Prevents: stale assumptions carried through long sessions.*
16. **MUST** make every diagram readable for the owner: small enough to read (split one that isn't), rendered to an image that opens full size when clicked, with its Mermaid source kept beside it. *Prevents: designs approved without their diagrams being read.*

### Models and agents

17. **SHOULD** match the model to the work, for the session and for every subagent: the top tier for planning, diagnosis and review, the fast tier for writing and testing code, the small tier for routine chores like git (see "Choosing models and agents" in the kit README). If the session's model doesn't fit the work, say so. *Prevents: slow, costly sessions for routine work, and shallow plans from a model picked for speed.*
18. **SHOULD** prefer subagents over inline work whenever the task is independent enough to brief. They run in parallel and keep tool output out of the main session's context, reducing compactions and extending useful session length. Brief each one fully and check its results before acting on them. *Prevents: long sessions that compact away important context, and slow serial execution of parallelisable work.*
<!-- kit:rules:end -->
