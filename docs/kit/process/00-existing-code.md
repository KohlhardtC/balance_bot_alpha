# 00 · Starting from existing code

Use this when a project already has code, especially code nobody fully understands. The aim is a clean start that keeps what was learned without inheriting the mess.

## 1. Snapshot the old project

- Commit everything exactly as it is, including work that was never committed, and tag it (for example `legacy-v1`). Nothing is lost, and the rewrite can always look back.
- Mark it frozen: a short notice at the top of its `AGENTS.md` (or README) saying it's a read-only reference, and where new work happens.
- Don't change the frozen project afterwards. If it ever needs a fix, record that as a decision in the new project first.

## 2. Decide: refactor or rewrite

Refactor in place when the owner can explain the old code and it has tests. Otherwise, rewrite in a new repo. Record the call, and why, in the new project's `docs/decisions.md`.

## 3. Set up the new project

Follow "Using the kit on a project" in the README. In a brand-new folder, the first commit is the kit itself.

## 4. Sort what carries over

Read the old project as a reference. Nothing carries over until it's sorted into one of three places:

| What it is | Where it goes | How to tell |
|---|---|---|
| **Measured fact** | `docs/facts.md`, under Measured | It was measured on the real system, or comes from a datasheet, schematic or config. Write down how you know, and the source. |
| **Decision** | `docs/decisions.md` | Someone chose it for a reason that still holds. Write the reason. |
| **Open question** | `docs/facts.md`, under Open questions | Anything the old project believed but never established. The design or a spike resolves it. |

- Tuning values found while debugging are open questions, never facts: they were tuned around whatever the old code got wrong.
- If the old project failed for a reason nobody pinned down, write that down as the first open question, by name.
- Old code doesn't carry over by default. A module can come across only if it's small, tested and the owner can explain it; record each one in `docs/decisions.md`.
- Credentials stay where they are. Note where they live, never their values.

## 5. Commit, then start at the brief

Commit the sorted docs (for example "Carry over facts and decisions from legacy-v1"), then start the process with the brief.
