# 02 · The design

The design says how the brief gets built: the modules, what each one owns and is built on, how data flows, the timing and the budgets. It's one page plus UML diagrams, in `docs/design.md`. The agent drafts it; the owner corrects it and approves it. From then on, code that needs a module, dependency or mode the design doesn't show is a design change.

## What goes in it

- **Approach.** A few lines on the shape of the solution and the big choices: language, framework, libraries, how the hardware is used.
- **Modules.** One line each: what it owns (data, hardware), what it does, what it's built on (rule 3), and roughly how many lines it should take. The class diagram shows the same modules with their public functions and dependencies, libraries included. Logic (math, state machines, parsing) sits apart from hardware and I/O, so it can be tested on the dev machine.
- **Modes,** if the system has any: the state diagram, with what triggers each change and what each mode allows.
- **Timing and data flow.** What runs where and how often, what must never wait for what, and how data crosses between tasks. A sequence diagram for each timing-critical path.
- **How the brief is met.** Each "done" item, the modules that deliver it, and the test that will show it. These seed the slice plan.
- **Risks.** How each risk in the brief was resolved, or what will resolve it, with the results so far.
- **Choices to make.** Libraries, carried-over code, parameters and anything else the brief and `docs/decisions.md` don't settle. Each gets a recommendation and the alternative, marked *Proposed* until the owner says yes or no.
- **Parameters.** Every tunable value, its starting value and where that value comes from.
- **Budgets.** This project's limits: lines per file and in total, tunable parameters per module, timing, memory.
- **Build and test.** The commands. They go into `AGENTS.md` once the design is approved.

## How to write it

- Resolve the brief's risks first. If a risk is about whether an approach can work at all, test it cheaply (a calculation, a simulation, a short spike on a branch) before the design depends on it. Keep whatever produced the result, so it can be rerun when the inputs change.
- Start every module from something proven (rule 3): a battle-tested library, preferably one that already worked on this system, or a published algorithm with a working reference implementation. Call an algorithm by its usual name, so the owner recognises it. Code written new needs a stated reason, such as nothing fitting, or a library bigger than the code it would replace.
- Use the fewest modules and modes that meet the brief. Each module needs a reason you can say in one sentence.
- Every number has a source: measured (`docs/facts.md`), calculated (say how), or a starting guess (labeled, with the test that will check it).
- Make every diagram readable (rule 16). Keep each small enough to read, and split one that isn't. Render each to an SVG in `docs/diagrams/` with mermaid-cli, and show it as an image linked to itself, so a click opens it full size. Keep its Mermaid source in a collapsed block beside it.
- Keep it to one page plus diagrams. Longer analysis goes in a separate file that the design links to.
- Once it's approved, a design change needs the owner's OK before the code that needs it. Update the diagrams and their images in the same commit as that code, and record the reason in `docs/decisions.md`.
