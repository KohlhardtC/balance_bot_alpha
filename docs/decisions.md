# Decisions

Each decision, why, and when. To change one, add a new entry that replaces it; don't edit the old one.

## 2026-10-30

- **Rewrite from scratch, in a new repo.** The old firmware is frozen at tag `legacy-v1` in `~/Documents/Claude/Projects/2 wheel robot project`. Why: its 5,000-line `main.cpp` couldn't be explained, and its ~40 tuning parameters were added as patches; refactoring in place would inherit that structure.
- **Version 1 balances, and drives from a web interface.** Why: the owner's goal for v1.
- **Keep the current hardware; change software only.** Why: the owner wants to improve the software before touching hardware.
- **Voice (talk and listen) is out of scope.** Why: it needs new hardware, so it isn't being considered now.
- **No old code carried over yet.** A candidate for the design to consider: the timer-driven step generator (`PulseStepper`), which is small, tested and doesn't depend on the old control approach.
- **New network credentials.** The old firmware's WiFi and update passwords stay in the legacy project; the design picks new ones.
