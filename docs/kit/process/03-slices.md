# 03 · The slice plan

The slice plan cuts the approved design into thin, ordered slices. Each slice ends with something the owner can see working, and an acceptance test that proves it. The agent drafts the plan in `docs/slices.md`; the owner corrects it and approves it. Then the work goes one slice at a time (rule 2).

## What goes in it

- **The slices, in order.** For each one:
  - **Goal:** one sentence saying what the owner will be able to see or do when it's done.
  - **Builds:** the modules from the design it adds or extends, and any library it brings in.
  - **Acceptance test:** numbered checks, each saying what counts as a pass. Automated tests on the dev machine where possible (rule 9); where not, owner-run checks on the real system, with the exact steps.
  - **Needs from the owner:** hardware, measurements, or an OK for anything the project's `AGENTS.md` lists, such as flashing or running something that moves.
  - **Size:** estimated lines and number of changes (rule 4).
  - **Not in this slice:** the tempting things it leaves for later.
  - **Status:** next, current or done. Once done: the date, the commit and the test results.
- **Coverage:** a table giving, for each "done" item in the brief, the slice whose acceptance test shows it. Every item needs one.

## How to write it

- Make the first slice a walking skeleton: the thinnest path that builds, runs and deploys the real way, with the test setup in place and one visible result. Every later slice then uses the real pipeline.
- Slice by behaviour, not by layer. "The motors turn at a commanded speed" is a slice; "write all the drivers" isn't. Each slice leaves the system working.
- Order by dependency, then by doubt. Foundations other slices build on come first, and so does anything the design labels an assumption to check, so a wrong assumption surfaces before work rests on it. If one could change the plan itself, check it first with a short spike on a branch (rule 11).
- Keep each slice small enough for one fresh session (rule 15): about four reviewable changes at most. Split anything bigger. If the plan runs past about ten slices, the version is probably too big; move some of it to the next one.
- Bring in each library in the slice that first needs it, in its own change, with a check that it does what the design expects before anything builds on it (rule 3).
- Write acceptance tests the owner can run and judge. Draw them from the brief's "done" items and the design's checks, and give hardware checks numbers ("stands for 60 s"), not adjectives ("balances well"). A simulation or model can help while building, but it never counts as an acceptance test.
- Plan detail just in time. Every slice needs its goal and acceptance test now; how to build it is decided in the slice's own session. Slices further out can be sketched more roughly than the next one.
- Add nothing the design doesn't show. A slice that needs a new module, mode or dependency is a design change (`process/02-design.md`).

## Running the plan

- Keep the statuses current: mark a slice current when its session starts and done when the owner signs it off, so a fresh session can see where things stand.
- A slice is done only when its acceptance test passes, its end-of-slice review is done (step 6), the owner signs it off and it's committed. Then the next one starts.
- If a slice shows that the plan or the design is wrong, stop and say so. Re-slicing needs the owner's OK and a line in `docs/decisions.md`.
