# Changelog

Each version says what changed and why. Projects record the version they follow in their `AGENTS.md`.

## v0.9 (2026-11-03)

- Raised the per-change line budget (rule 4 and the example budgets) from about 150 lines to about 250, still not counting tests or generated files. Why: on the balance bot, the owner found 150 too low. The first change of its motor slice, one driver module with its self-test and the pure logic it uses, came to about 215 lines with comments, and splitting it further would have made pieces that can't be reviewed or tested on their own.

## v0.8 (2026-11-02)

- Added `process/03-slices.md`: cutting the approved design into thin, ordered slices, each with an acceptance test the owner can run and judge, a coverage table for the brief's "done" items, and statuses a fresh session can find. Why: the balance bot needs its slice plan next. Its old firmware grew without slice boundaries or acceptance tests, so "done" was never defined. Its design names assumptions to check first, which ordering by doubt puts up front. And its owner wants proof on the real robot rather than in a model, so a simulation never counts as an acceptance test.

## v0.7 (2026-11-02)

- Added rule 3: build on battle-tested libraries and published algorithms before writing new code, and name what each module is built on. Why: in the balance bot's design review, the owner found a controller and a tilt filter that looked home-grown. Both were standard (the cascaded PID used by stepper balancing robots, and a complementary filter), but the design didn't say so, and it planned new code where proven libraries exist.
- Added rule 16: every diagram must be readable, rendered to an image that opens full size when clicked, with its Mermaid source beside it. Why: the owner couldn't read the design's diagrams, and the design gate depends on reading them.
- `process/02-design.md` asks what each module is built on and how to make diagrams readable; the AGENTS.md template re-renders diagram images in the same commit as the diagrams. The rules after rule 2 are renumbered.

## v0.6 (2026-11-02)

- Added `process/02-design.md`: what the one-page design holds (approach, modules, modes, timing, how each "done" item will be shown, risks, choices to make, parameters, budgets, build and test) and how to write it. Why: the balance bot needs its design next. Two lessons from it shaped the file: resolve the brief's risks before the design depends on them, cheaply and in a way that can be rerun (for the robot, a simulation of the controller); and give every number a source, since the old firmware's tuned-around values had none.

## v0.5 (2026-11-02)

- Added `process/01-brief.md`: one page with the goal, a checkable list of what "done" means, what's out of scope, constraints and risks. Why: the balance bot needs its brief next. The rule that a blocking constraint is decided by the owner, never worked around quietly, comes from the Critic review on the `critic-fixes` branch.

## v0.4 (2026-11-02)

- The design now carries UML diagrams in Mermaid: a class diagram of the modules (always), a state diagram of the operating modes, and a sequence diagram for timing-critical paths. Code that needs something the diagrams don't show is a design change, and the AGENTS.md template has the diagrams updated in the same commit as any change to a module's public functions, dependencies or modes. Why: the owner wanted the design easier to grasp at a glance, and a map the agent can follow when writing code.
- Upgrading now rebuilds `AGENTS.md` from the new template, not just its Rules block. Why: template changes outside the Rules block were otherwise lost on upgrade.

## v0.3 (2026-10-30)

- Added `process/00-existing-code.md`: snapshot and freeze the old project, decide refactor or rewrite, and sort everything carried over into measured facts, decisions and open questions (`docs/facts.md`, `docs/decisions.md`). Why: the balance-bot rewrite starts from a legacy project, and carrying its tuned values over as facts would bring its problems along. The sorting idea comes from the Critic review kept on the `critic-fixes` branch.

## v0.2 (2026-10-30)

- Added `templates/AGENTS.template.md`, `templates/CLAUDE.template.md` and install steps in the README.
- Each project's `AGENTS.md` now carries a copy of the rules instead of a pointer to the kit. Why: a pointer only works if the agent can open the kit, and cloud sessions and other tools often can't see files outside the project.
- Templates are named `*.template.md` so tools don't load them as live instructions when working inside the kit.
- Added "Choosing models and agents" and rules 15 and 16: a top model tier for planning, diagnosis and review, a fast tier for writing and testing code, a small tier for routine chores like git, and when to spawn subagents. Why: running everything on the top model at max effort made routine work slow.
- Added this changelog.

## v0.1 (2026-10-30)

- First version: the README, with the core rule, roles, process, rules, budgets and roadmap. Why: the balancing-robot firmware showed what building with an AI agent and no process produces.
