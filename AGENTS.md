# Working in MotorcycleSimulator

This is a personal UE 5.9 first-person motorcycle simulator. Never present it as a substitute for real-world motorcycle training.

## Before editing

- Read the assignment, [current evidence](Docs/DEVELOPMENT_LOG.md), relevant specifications, existing code, target rules and affected configuration. Check Git status and preserve user edits and working behavior.
- The director sets intent and major creative direction. Own routine engineering decisions, testing, documentation and local Git checkpoints. Read the [roadmap](Docs/ROADMAP.md), [current sprint](Docs/CURRENT_SPRINT.md), [backlog](Docs/BACKLOG.md) and [known issues](Docs/KNOWN_ISSUES.md) before selecting work. Assignment 001 and Sprint 01 are historical.
- Classify requests as tuning, defects, features or changes to the underlying model or architecture. Explain conflicts and recommend a compatible approach. Record deferred work with a milestone, dependency and acceptance test. Preserve the working ride unless intentionally replacing it.
- Use specialized agents for independent tasks when useful. Assign nonoverlapping files or use isolated worktrees. Coordinate one Unreal build or game test at a time. Escalate blockers, authorization needs, major creative choices and necessary manual tests to the director.
- Ask before installing software, changing system-wide settings or pushing to a remote. Never delete existing user files. Notify the user if the Editor must close for compilation and let them close it.
- Keep generated outputs, caches and backups out of Git. Review the actual diff and untracked files. Review local tokens and credentials before staging configuration. Do not commit machine-specific paths into build logic.

## Engineering

- Follow Unreal C++ naming, reflection, ownership and module conventions. Keep the existing module until a concrete dependency or build need justifies splitting it. Prefer engine facilities and placeholder assets.
- Keep core simulation and state transitions in C++. Use Blueprints for presentation, asset assignment and exercise layout. Keep device bindings and calibration outside simulation. Use [the input contract](Docs/ARCHITECTURE.md).
- Give important tunables units, bounds and editable defaults. Keep conversion at the Unreal boundary. Record provisional assumptions in [the physics spec](Docs/PHYSICS_SPEC.md). Do not turn a design target into a claim about real motorcycles.
- Keep a single writer for each physical state. Specify step timing, reset behavior and what happens on lost input. Avoid per-frame allocations and unbounded catch-up work in the simulation loop.

## Verification and handoff

Define acceptance criteria before changing a subsystem. Update sprint, backlog, known issues and roadmap as work moves. Record implementation limits and decisions in the relevant specs. Review the diff and make local Git checkpoints at meaningful milestones. Keep personal profiles and test captures local.

Build the affected target using [the README](README.md). Run relevant checks from [the test plan](Docs/TEST_PLAN.md). Record the command, configuration, observed actions, warnings, failures, unrun checks and limitations in the development log. Update affected specs when contracts or targets change.

Report evidence separately for each feature.

| Claim | Minimum evidence |
| --- | --- |
| Implemented | Behavior exists in source or assets. Identify where. |
| Compiled | Relevant build actions succeeded for the named target and configuration. Identify incremental checks that ran zero actions. |
| Runtime-tested | A stated scenario was actually run. Record the environment, expected and observed behavior, and result. |
| Physically validated | A documented independent reference, conditions, tolerances and measured comparison support the specific behavior. |

Use "not run" or "unknown" when evidence is missing. A successful build does not establish runtime behavior. A passing gameplay test does not establish physical accuracy.
