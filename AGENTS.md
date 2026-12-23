# Working in MotorcycleSimulator

This is a personal UE 5.9 first-person motorcycle simulator. Never present it as a substitute for real-world motorcycle training.

## Default to local contributor work

Follow the [contribution guide](CONTRIBUTING.md). Work on one agreed brief in an isolated feature branch. Keep agent work local. A contributor may explicitly request a named branch push to their own fork or a draft PR. Neither action grants permission to merge, publish to Tyler's repository, tag, release or retry publication.

- Tyler leads the world, hardware, integration and releases. The contributor leads additional motorcycles and authoring tools. Agree before changing shared physics, pawn, controls, camera, audio, UI or save contracts.
- Name one human reviewer for every AI-produced diff. Assign independent agents separate files or worktrees. Reserve each Unreal binary asset for one editor at a time. Never stash, reset or clean someone else's changes.
- Contributors update affected feature docs and put evidence, limitations and proposed follow-ups in the PR or local handoff. Tyler coordinates shared project status, sprint pages and history, backlog, known issues, roadmap and development and release logs. Leave those files alone unless Tyler assigns that update.

## World design

Read [World direction](Docs/WORLD_DIRECTION.md) before choosing work. Consult the relevant Design philosophy and Flint County World Bible sections when available for changes to rider experience, world data, audio, controls, scenery, UI or navigation. Give agents the same context. Carry a constraint through verification and use the linked decision check at handoff. The active brief sets scope. Preserve existing IDs, flag conflicts and protect unreleased discoveries.

## Before editing

- Read the assignment, [current evidence](Docs/DEVELOPMENT_LOG.md), relevant specifications, existing code, target rules and affected configuration. Check Git status and preserve user edits and working behavior.
- Tyler is the director and sets intent and major creative direction. Own routine engineering decisions, testing, documentation and local Git checkpoints. Read the [roadmap](Docs/ROADMAP.md), [current sprint](Docs/CURRENT_SPRINT.md), [backlog](Docs/BACKLOG.md) and [known issues](Docs/KNOWN_ISSUES.md) before selecting work. Assignment 001 and Sprint 01 are historical.
- Classify requests as tuning, defects, features or changes to the underlying model or architecture. Explain conflicts and recommend a compatible approach. In the handoff, suggest a milestone, dependency and acceptance test for deferred work. Preserve the working ride unless intentionally replacing it.
- Use specialized agents for independent tasks when useful. Coordinate one Unreal build, test or ride at a time per PC, including across clones. Escalate blockers, authorization needs, major creative choices and necessary manual tests to the director.
- Ask before installing software, changing system-wide settings or taking external actions outside the explicitly approved scope. Never delete existing user files. Notify the user if the Editor must close for compilation and let them close it.
- Keep generated outputs, caches and backups out of Git. Review the actual diff and untracked files. Review local tokens and credentials before staging configuration. Do not commit machine-specific paths into build logic.

## GitHub milestones

**Owner release sessions only.** Apply the following process only when Tyler explicitly designates this session for an owner release and authorizes its scope. A branch name, remote URL, account access or passing test never grants that authority. Tyler alone decides what merges and ships.

The approved destination is the public [tyler-dot-clark/MotorcycleSimulator](https://github.com/tyler-dot-clark/MotorcycleSimulator) repository. Keep ordinary work in local checkpoints. Keep rider recordings, local profiles, discovery saves, screenshots and personal launchers out of all published history.

1. At a tested sprint deliverable, significant playable improvement or version milestone, record the build, checks and remaining gaps in the development log. Review all outgoing commits, including historical versions, for credentials, rider data, unapproved third-party content and generated output. Resolve findings before publication.
2. Mark the reviewed commit on main with a new annotated tag such as `v0.2-engine-bench`. Include the scope and evidence in its message. Use a plain version tag only when its acceptance criteria are met. Leave experiments and partial work untagged.
3. Push the reviewed commit to main and its exact tag at the milestone. Verify the public destination and fast-forward ancestry first. Confirm both remote commit IDs afterward. Only a periodic check explicitly designated by Tyler for owner releases may retry that approved milestone. Contributors never retry publication. Never force-push, overwrite tags, publish unrelated branches or include later unreviewed commits. Stop on a changed destination, divergent history or uncertain access.

## Engineering

- Start with [project status](Docs/PROJECT_STATUS.md). Its Current sprint field alone assigns the active number and milestone name. Never infer the next number from tags, branches, backlog entries or dates. Advance only when the director authorizes it.
- When Tyler assigns a status update, keep PROJECT_STATUS within a two-minute read. Include the last completion, current ride and launch, hardware, recent checks, major risks and immediate and long-term objectives. CURRENT_SPRINT holds only the active work and links back. Preserve the prior page in Docs/SPRINT_HISTORY.md on handoff. Keep dates and measured test details in the development log.
- Mark planned, implemented, compiled, runtime verified, regression verified and physically validated claims separately. A regression claim names the actual suite and passing revision. Retain evidence for failures and skipped tiers. See [the regression runner](Docs/REGRESSION.md) and [demo packaging](Docs/WINDOWS_DEMO.md).

- Follow Unreal C++ naming, reflection, ownership and module conventions. Keep the existing module until a concrete dependency or build need justifies splitting it. Prefer engine facilities and placeholder assets.
- Keep core simulation and state transitions in C++. Use Blueprints for presentation, asset assignment and exercise layout. Keep device bindings and calibration outside simulation. Use [the input contract](Docs/ARCHITECTURE.md).
- Give important tunables units, bounds and editable defaults. Keep conversion at the Unreal boundary. Record provisional assumptions in [the physics spec](Docs/PHYSICS_SPEC.md). Do not turn a design target into a claim about real motorcycles.
- Keep a single writer for each physical state. Specify step timing, reset behavior and what happens on lost input. Avoid per-frame allocations and unbounded catch-up work in the simulation loop.

## Verification and handoff

Define acceptance criteria before changing a subsystem. Record decisions and contract changes in the relevant feature docs. Flag shared planning updates for Tyler. Review the diff and make local Git checkpoints at meaningful milestones. Keep personal profiles and test captures local.

Build the affected target using [the README](README.md). Run relevant checks from [the test plan](Docs/TEST_PLAN.md). Record the command, configuration, observed actions, warnings, failures, unrun checks and limitations in the PR or local handoff. Tyler coordinates the development log entry.

Report evidence separately for each feature.

| Claim | Minimum evidence |
| --- | --- |
| Implemented | Behavior exists in source or assets. Identify where. |
| Compiled | Relevant build actions succeeded for the named target and configuration. Identify incremental checks that ran zero actions. |
| Runtime-tested | A stated scenario was actually run. Record the environment, expected and observed behavior, and result. |
| Physically validated | A documented independent reference, conditions, tolerances and measured comparison support the specific behavior. |

Use "not run" or "unknown" when evidence is missing. A successful build does not establish runtime behavior. A passing gameplay test does not establish physical accuracy.
