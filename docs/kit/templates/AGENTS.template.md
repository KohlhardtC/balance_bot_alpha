# AGENTS.md

<!-- Instructions for AI coding agents, loaded at the start of every session. Made from ck-vibe-code-kit's templates/AGENTS.template.md. Keep this file under 200 lines; project detail belongs in docs/. -->

This project follows **ck-vibe-code-kit {{KIT_VERSION}}** (commit `{{KIT_COMMIT}}`). A pinned copy of the kit is in `docs/kit/`, and `docs/kit/README.md` explains the full process. Never edit `docs/kit/` here: change the kit itself, then re-copy.

## Project

- **What it is:** {{ONE_LINE_DESCRIPTION}}
- **Owner:** {{OWNER_NAME}}, who approves the design, the slice plan and every change.
- **Docs:** `docs/brief.md`, `docs/design.md`, `docs/slices.md`, `docs/decisions.md`
- **Build:** `{{BUILD_COMMAND}}`
- **Test:** `{{TEST_COMMAND}}`

## Never without the owner's explicit OK

- Deleting files, branches or data.
- Pushing, deploying or publishing anything.
- {{PROJECT_SPECIFIC_ACTIONS, e.g. flashing firmware, running motors, spending money}}

## At the start of every session

1. Run `git status`. If there's uncommitted work, raise it before anything else.
2. Read the docs listed above. If any is missing, the next step is writing the first missing one (brief, then design, then slices), not code.
3. Find the current slice in `docs/slices.md`, and its acceptance test.
4. Say in two or three lines what you plan to do next, then wait for the owner's OK.

## After every change

1. When the step works and its tests pass, commit it with a message that says why. If it changed a module's public functions, dependencies or modes, update the diagrams in `docs/design.md` and re-render their images in the same commit.
2. Report what changed, why, how it was tested, and what the owner should look at closely.
3. Wait for the owner's review before starting the next step.

## Waivers

The owner can waive a MUST rule for one specific case by saying so explicitly. Record each waiver, and why, in `docs/decisions.md`.

<!-- kit:rules:begin. Paste the "Rules" section of docs/kit/README.md here, unchanged. -->
<!-- kit:rules:end -->
