# ck-vibe-code-kit

A reusable process for building software with AI coding agents, so the result stays small, understood and maintainable.

"Vibe coding" here means building software mostly by directing an AI agent in plain language. The kit doesn't try to slow that down. It adds the few checkpoints that keep a project from turning into code nobody understands.

**Status:** v0.9. This README holds the overview and the rules, and `templates/` holds the files a project starts with. The rest of the process gets written one file at a time (see [Roadmap](#roadmap)).

## Why this exists

The kit grew out of a balancing-robot firmware project built with an AI agent and no process. Over a few months it accumulated:

- one 5,000-line `main.cpp` with ~170 global variables and ~140 command names
- ~40 balance-tuning parameters, most added as patches while debugging
- months of changes never committed, so no history and no way back
- a 1,000-line debugging diary, and no one-page design to check changes against
- patches piled on top of a basic control-design question that got patched around instead of answered

Most of that traces back to process, not to the AI's ability to write code: changes accepted without review, bugs "fixed" by adding settings, and no design to measure changes against.

## The core rule

**Delegate the typing, not the understanding.**

The owner must be able to explain every module: what it does, why it exists and how it was tested. Code the owner can't explain isn't done, however well it seems to work.

## Roles

- **Owner (human):** decides what to build, approves the design and plan, reviews every change, makes the trade-off calls.
- **Agent (AI):** proposes, implements in small steps, explains its work, writes tests, and pushes back when a request conflicts with this process.

## The process

| Step | Output | Gate |
|---|---|---|
| 1. Brief | One page: what we're building, what "done" means, constraints, non-goals | Owner approves |
| 2. Design | One page plus UML diagrams: modules, what each owns and is built on, data flow, timing, budgets | Owner approves |
| 3. Slice plan | Thin, ordered slices, each with an acceptance test | Owner approves |
| 4. Build loop | Per slice: fresh session, tests, small changes, explain, review, commit | Owner reviews each change |
| 5. Debugging | A hypothesis and a test before any fix | Owner approves any new setting or mode |
| 6. Review and prune | End of slice: check against the design, delete what isn't needed, check budgets | Owner signs off the slice |
| 7. Retro | What went wrong in the *process*, and a fix to the kit | Owner approves kit changes |

**Design diagrams.** `docs/design.md` carries UML diagrams written in Mermaid, which the agent reads as plain text. A diagram drawn to fit the page is often too small to read, so each one is also rendered to an SVG in `docs/diagrams/` and shown as a picture that opens full size when clicked, with its Mermaid source in a collapsed block beside it. Keep each one small enough to read; split one that isn't:

- a **class diagram** of the modules: each one's public functions, the data it owns, and what it depends on (always);
- a **state diagram** of the operating modes, if the system has modes;
- a **sequence diagram** of any timing-critical path, such as one tick of a control loop.

The diagrams are the agent's map when writing code. Code that needs a module, dependency or mode the diagrams don't show is a design change: update the diagram and get it approved first.

Scale the paperwork to the job. For a small tool, the brief and design can be a paragraph each; the gates still apply.

## Choosing models and agents

Planning needs the deepest reasoning, coding needs speed, and chores need neither. Each kind of work gets a tier:

| Tier | Use it for | In Claude Code today |
|---|---|---|
| **Top** | Brief, design, slice plan, diagnosing bugs, reviews, retros | Model `best` (Fable 5.1 where available, otherwise Opus 5.5), effort `high` |
| **Fast** | Writing code, writing and running tests | Model `sonnet` (Sonnet 5.5), effort `medium` |
| **Small** | Routine git, renames, formatting, scanning logs | Model `haiku` (Haiku 5.5), effort `low` |

- **Effort:** raise it for a problem that stays stuck, not by default. Max effort is slow, and Claude Code's docs warn it can overthink.
- **Sessions:** with a fresh session per slice, pick the tier when you start one (`/model`, `/effort`). A session that plans and then builds can use `opusplan`, which runs Opus in plan mode and Sonnet once it starts executing.
- **Subagents:** prefer spawning subagents over doing the work inline whenever the task is independent enough. They run in parallel (faster wall-clock time) and keep their tool output out of the main session's context (fewer compactions, longer useful sessions). Good candidates: any code change with a clear brief, analysis or diagnosis, reviews, surveys of many files, test runs, and batches of chores for the small tier. Give each a full brief, set its tier (`model` and `effort` in its definition), and check what it returns before acting on it. The main session's job is to plan, brief, check results, and talk to the owner — not to hold every line of tool output.
- **Small tier:** give it a batch of chores with exact steps, never anything destructive (force-push, `reset --hard`, deleting branches). The session that made a change still writes its commit message, since only it knows why. One command isn't worth a helper, and a git sequence you repeat belongs in a script.

The aliases follow new model releases, so the table rarely needs updating. When it does, note it in `CHANGELOG.md`.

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

## Budgets

Cruft shows up in the numbers before it shows up as bugs. Each project sets its own limits in its design doc and checks them at every slice review. For example:

| Signal | Example limit |
|---|---|
| Lines per file | ~400 |
| Lines per change | ~250 |
| Tunable parameters per subsystem | ~10 |
| Work since last commit | One working step |

Going over a budget isn't forbidden. It's a signal to stop and ask whether the design is wrong.

## How it's enforced

- **Rules inside every project.** Each project's `AGENTS.md` contains the rules themselves, copied from this README, so every agent session starts with them in any tool or environment. A pointer to the kit isn't enough: cloud sessions and other tools often can't open files outside the project. A one-line `CLAUDE.md` containing `@AGENTS.md` covers Claude Code sessions that don't read `AGENTS.md` directly.
- **Owner gates.** The approvals in [The process](#the-process). No gate, no next step.
- **Automated checks (later).** Instruction files guide the agent but can't stop it. Scripts and hooks can: check budgets, run tests before each commit, block risky commands outright.

A project can tighten budgets or adjust SHOULD rules in its own docs. MUST rules change only by changing the kit, or with the owner's explicit OK for one specific case, recorded in the project's `docs/decisions.md`.

## Using the kit on a project

1. Put the project in git, and commit, before the agent writes anything.
2. Copy this kit (everything except `.git`) into the project's `docs/kit/`. It's a pinned copy, so the rules don't shift mid-project; never edit it there.
3. Create `AGENTS.md` from `templates/AGENTS.template.md`: paste the [Rules](#rules) section into the marked block, fill in every `{{…}}`, and keep the file under 200 lines.
4. Copy `templates/CLAUDE.template.md` to `CLAUDE.md`, next to `AGENTS.md`.
5. Commit, with a message like "Adopt ck-vibe-code-kit v0.2".
6. Work through [The process](#the-process), starting with the brief. The project's docs live in `docs/`: `brief.md`, `design.md`, `slices.md`, `decisions.md`.

**Upgrading:** re-copy `docs/kit/`, rebuild `AGENTS.md` from the new template (keep the project's filled-in details and paste in the new Rules section), and commit with what changed.

Templates for the brief, design, slices and decisions docs are on the roadmap.

## Roadmap

Each file gets written when a real project needs it, then refined from how it went.

| File | Covers | Status |
|---|---|---|
| `README.md` | Overview, models, rules, budgets, installing the kit | v0.9 |
| `process/00-existing-code.md` | Starting from a messy codebase: snapshot it; sort what carries over into measured facts, decisions and open questions | v0.3 |
| `process/01-brief.md` | Writing the brief: goal, what "done" means, out of scope, constraints, risks | v0.5 |
| `process/02-design.md` | The one-page design and its UML diagrams: modules and what they're built on, modes, timing, how the brief is met, choices, budgets | v0.7 |
| `process/03-slices.md` | Cutting the design into thin, ordered slices, each with an acceptance test the owner can run; coverage of the brief | v0.8 |
| `process/04-build-loop.md` | Starting a session, change size, review, commit | Planned |
| `process/05-debugging.md` | Hypothesis-driven debugging | Planned |
| `process/06-review-prune.md` | Slice review, budgets, deletion | Planned |
| `process/07-retro.md` | Improving the kit | Planned |
| `templates/AGENTS.template.md` | Each project's agent instructions: session start, rules, project details | v0.7 |
| `templates/CLAUDE.template.md` | One line so Claude Code loads `AGENTS.md` | v0.2 |
| `templates/` (more) | Brief, design, slices, decisions | Planned |
| `CHANGELOG.md` | Kit versions and why each one changed | v0.9 |

## Improving the kit

The kit follows its own rules:

- Every rule names the failure it prevents. A rule that can't, goes.
- Changes come from retros on real projects, not from theory.
- Every version is committed, with the reason in `CHANGELOG.md`.
- Short beats complete. When a file gets long, prune it.

First project: the balancing-robot firmware rewrite (October 2026).
