# 01 · The brief

The brief says what you're building and what "done" means, in one page, before any design. The agent drafts it; the owner corrects it and approves it. Everything after it (design, slices, tests) is checked against it.

## What goes in it

- **Goal.** One or two sentences: what it does, and why it's worth building.
- **Done means.** A short numbered list of what the owner will be able to see or do when this version is finished. Each item must be checkable: "stands on its own for 60 seconds", not "balances well". These become the acceptance tests in the slice plan.
- **Out of scope.** What this version deliberately won't do, especially the tempting things.
- **Constraints.** What can't change: hardware, tools, budget, deadlines, earlier decisions. For any constraint that might block the goal, say what happens if it does: work stops and the owner decides, recorded in `docs/decisions.md`. Never a quiet workaround.
- **Risks.** The few unknowns that could sink the goal, pointing to the open questions in `docs/facts.md`. The design has to resolve them.

## How to write it

- Say what it does, not how. Libraries, modules and protocols belong in the design.
- Use the owner's words where possible. Anything the agent suggests that the owner didn't ask for is marked *Proposed* until the owner says yes or no.
- Keep it to a page. If it won't fit, this version is too big; move items to a later one.
- Once it's approved, only the owner changes it, and each change gets a line in `docs/decisions.md`.
