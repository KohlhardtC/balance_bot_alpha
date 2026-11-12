# 07 · Retro and version sign-off

The retro closes a version: every brief item is re-verified, the code meets its budgets, lessons are captured, and the process is improved. The agent runs the checks; the owner reviews the findings and signs off. Nothing ships until the owner says it's done.

## End-of-slice review

Every slice ends with this checklist before the owner signs it off. It catches drift one slice at a time, so the version sign-off isn't the first time anyone looks.

1. **Automated checks pass.** Whatever the project runs before each commit (linters, design checks, knob checks) still passes.
2. **"Not built yet" list matches the slices still to come.** Nothing promised is missing, and nothing unplanned snuck in.
3. **Explain-back review.** A fresh agent, given only the code (not the design, the docs or the conversation), writes a short paragraph per module: what it does, what it depends on, and anything it found hard to follow. The owner compares that with the design doc. Each difference is drift to fix in the code, or a design change for the owner to approve.
4. **Budgets checked.** Line counts, file sizes, flash usage, parameter counts — whatever the design doc sets limits for. Going over is a signal to stop and ask whether the design is wrong, not a ban.
5. **Nothing unused left.** No dead code, no modules built for a future slice that hasn't arrived, no leftover experiments.
6. **Smoke test on hardware** (for hardware projects). Flash the final commit and verify the slice's acceptance-test items on the real system. Native tests catch logic bugs but not hardware integration issues.
7. **Owner signs off.**

## Version sign-off

At the end of the last slice, the version sign-off runs in addition to the slice review. It looks at the whole version, not just the last change.

### 1. Budget check

Run the project's line counts and size checks against the design's budgets:

- Total firmware lines (not counting tests, generated files or library copies)
- Largest file
- Page or UI lines, if budgeted separately
- Flash or binary size
- Parameter counts per subsystem

Report each number against its budget. Over-budget items aren't blockers if the owner has been tracking them at each slice review, but they need acknowledgement.

### 2. Remove anything unused

Dead code, unused modules, leftover debug tools, experiment branches. The codebase should contain only what the final version needs, plus its tests and build tooling.

### 3. Comprehensive explain-back review

A fresh agent at the top model tier, given only the code (not the design, the docs or the conversation), reviews every module. This is broader than the per-slice explain-back: it's directed to be thorough, and covers cross-module interactions, thread safety, edge cases and test gaps. Every finding goes to the owner for review before sign-off.

### 4. Re-verify all brief items

Every "done" item in the brief is checked again on the final build, in one session. The coverage table in the slice plan maps each item to the slice that first showed it; the sign-off re-runs them all. For hardware projects, this is a hands-on session with the owner at the system.

### 5. Owner can explain every module

The core rule: the owner must be able to explain every module — what it does, why it exists and how it was tested. If the explain-back review turned up modules the owner can't explain, they aren't done.

### 6. Lessons-learned review

A top-tier model reviews the full project history — commits, decisions, slice results, facts discovered along the way — and candidates lessons learned in five categories:

- **What went well:** process decisions, technical choices or patterns that paid off
- **What was harder than expected:** surprises, extra iterations, wrong assumptions
- **Process improvements:** what would make the next project smoother
- **Technical insights:** things learned about the platform, libraries or domain
- **Hardware observations** (if applicable): physical or electrical lessons for the next revision

The owner curates the candidates into `docs/lessons-learned.md`, keeping what's worth carrying forward and dropping what's obvious or already in the design. The lessons doc is for the next project, not a diary of this one.

### 7. Push and tag

- Push the repository to its remote (GitHub, etc.), including any hardware design files, schematics or CAD that belong with the project.
- Tag the final commit (e.g. `v1.0`) locally and push the tag.
- The tagged commit is the version. If a finding from the reviews needs fixing, fix it, re-tag, and note the change.

## Improving the kit

The retro is also where the kit itself gets better. If a rule helped, note why. If one got in the way, propose dropping or changing it. If a new check earned its keep (like the explain-back review or an automated design check), propose adding it to the kit.

- Changes come from retros on real projects, not from theory.
- Every change names the problem it solves or the success it preserves.
- The owner approves kit changes, same as any other.
- Update the kit's own repo, then re-copy into the project's `docs/kit/` and commit.
