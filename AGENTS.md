# Working in MotorcycleSimulator

This is a personal UE 5.9 first-person motorcycle simulator. Never present it as a substitute for real-world motorcycle training.

## Development modes

Use **Interactive** unless the current assignment explicitly selects a different mode. Follow its specific requirements. Do not carry test matrices forward from completed assignments. These time targets guide planning. Always preserve required correctness, vehicle dynamics, collision, contact, controller and release checks.

- **Interactive** aims for useful feedback in 10–15 minutes where practical and 2–5 minutes of focused testing for ordinary changes. Share useful intermediate results immediately. Keep reports short. Explain any substantial expected overrun before starting discretionary expensive work. Skip comprehensive benchmarks during creative iteration. Continue authorized independent work without waiting for routine decisions.
- **Integration** aims for 5–15 minutes of focused verification where practical. Check combined systems, dependencies, affected routes and neighboring functionality. Run relevant functional and regression checks and targeted performance comparisons when justified.
- **Overnight** covers comprehensive regression, repeated warmed benchmarks, broad visual surveys, asset audits, optimization and detailed engineering documentation. Package only with explicit authorization. Mode selection never grants permission to purchase, push, merge, publish or release.

### MCP first for editor work

Start visual and asset work with the [live editor check](Docs/DEVELOPMENT_WORKFLOW.md#live-editor-first) when it can answer the question. Prefer the registered Unreal MCP connection. Confirm the project, level and editor context, then inspect the relevant selection, mesh, materials or settings. Reuse the open editor and camera for small authorized iterations. Leave approval prompts enabled. Never bypass a denial, save unrelated edits, run concurrent games or interrupt a personal ride. Report what the tool actually returned. Server startup alone proves no inspection.

For authorized live inspections, automatically run [OpenInspectionEditor.ps1](Tools/OpenInspectionEditor.ps1) with the expected level from the ride (Flint County uses `-ExpectedLevel /Game/Maps/FlintBend`). One owner reuses a matching editor or opens one on an idle PC. Skip startup for offline-only tasks or when launches are prohibited. A listener alone is insufficient. Verify the same PID, project, level and idle play state through registered MCP or, only when those tools are absent, [EditorContext.ps1](Tools/EditorContext.ps1). Read the actual objects and keep private evidence.

Stop on denial, a busy PC, a mismatch or uncertainty. Never change another session's map, start a second editor or force-close one. Leave user editors open. If a build needs one closed, notify Tyler. Retry blocked reads at the next safe opportunity, respecting denials. Until then keep them open in the handoff and use matching saved evidence or the smallest supported preview for independent work. Check runtime-generated scenery from the rider view and keep the appropriate standalone, performance, physics and input gates. Follow the same workflow in delegated tasks. Declare required live object paths and offline milestones before gathering receipts. Never substitute offline evidence for a required live read.

In every mode, including delegated work, make a relevant live object read before editor-visible decisions when available. Recheck changed inputs and validate the [handoff evidence](Docs/DEVELOPMENT_WORKFLOW.md#editor-evidence-at-handoff) or report the specific gap. Keep offline work independent of Unreal.

### Test storage

Historical references alone never justify permanent storage. Tyler's standing approval covers verified obsolete MotoSim test recordings. When a study closes, preserve conclusions, measurements, settings, code and reproduction steps. Migrate or explicitly retire obsolete playback dependencies, verify surviving links and measure recovery. Prefer fresh diagnostics if a defect returns. Retiring evidence does not mean the defect is fixed.

Require `Closed=True` at handoff. If `End` reports `PendingReview`, inspect its notes and private pending report. Classify every capture with the assignment, originating test, purpose, reason and release condition. Repair missing links and incomplete accounting. Repeat End under the same ID. Never declare a pending assignment complete or remove uncertain media to clear it.

At the start of every assignment run [DevelopmentStorage.ps1](Tools/DevelopmentStorage.ps1) Status and then Begin with a unique assignment ID and the agreed mode. Resume the same ID across sessions and A/B runs. Reconcile interrupted work before ending a previous assignment. Review free space, holds and abandoned captures. At handoff run End and report generated, recovered and retained bytes, remaining free space, unresolved outputs and viewer failures. Use the [operator guide](Docs/DEVELOPMENT_WORKFLOW.md#test-storage). Never reset a budget to continue a task.

Use the managed runners or guarded Run adapter for private test launchers and custom producers. Allow 5 GiB cumulative output per assignment, 15 GiB Overnight. Keep 30 GiB free, warn at 512 MiB and record a justification from 1 GiB. Only Tyler can authorize an increase. Near the reserve, stop large operations, run verified housekeeping, recheck, report and continue low-storage work. Never sacrifice protected evidence to meet a limit.

Treat test footage as temporary. Prefer reusing verified evidence, metrics or a still. Record the question and minimum duration, resolution, rate, lossless need and size before capture. Keep benchmarks capture-free unless needed. Give every substantial retained recording an assignment, purpose, hold reason and release condition.

Tyler authorizes permanent removal of verified obsolete MotoSim test recordings, past and future, including disposable frames and redundant encodes. Follow the [recording review](Docs/RECORDING_LIFECYCLE.md) without asking again for qualifying files. Verify provenance, closure, preserved findings, dependencies and continued validation first. Keep failed or interrupted evidence until resolved. Protect original media, audio, licensed assets, sources, personal sessions, settings, launcher targets, active investigations, unresolved defects, worktrees, baselines, pins and required comparisons. Use `-KeepArtifacts` or `.keep`. Retain uncertainty. Never sweep by age, size or ignore status, break a viewer or replay an audit. This authority does not extend to unrelated files.

### Visual work and Ready to Ride

State the intended result, actual source assets, proposed substitutes and technical limits early. Use requested assets where available. When direction is uncertain, prove a representative area first. Compare matched rider-height views, check actual runtime mesh and material bindings where applicable and inspect the images yourself at native resolution. Include a location away from the showcase for county-wide work. Investigate negligible or worse results before claiming improvement. Share useful preliminary evidence immediately, ahead of complete surveys, benchmarks or formal reports. Give Tyler an opportunity to redirect major subjective choices before costly expansion. Continue routine decisions independently.

**Ready to Ride** is an intermediate milestone. Once playable and appropriate basic integrity checks pass, immediately share the applicable shortcut, label the development build preliminary and identify outstanding verification. Leave the simulator available to Tyler. Avoid long discretionary queues in Interactive mode. Continue independent work without interfering with personal sessions. Never terminate Tyler's simulator or discard personal changes.

### Choosing evidence

Use the [risk and preview guide](Docs/DEVELOPMENT_WORKFLOW.md) to choose focused checks by changed behavior and dependencies. Reuse evidence only when the relevant inputs match, including visual packages, materials, world data, settings and test configuration. A matching commit or DLL alone cannot establish visual equivalence.

Before an expensive benchmark, record the question, candidate identity, whether it is settled, estimated duration and decision the result informs. Reconsider queued work if the candidate or instructions change. Retain earlier evidence under its original revision. Track first useful preview, Ready to Ride, testing time and total elapsed time separately when relevant.

## Default to local contributor work

Follow the [contribution guide](CONTRIBUTING.md). Work on one agreed brief in an isolated feature branch. Keep agent work local. A contributor may explicitly request a named branch push to their own fork or a draft PR. Neither action grants permission to merge, publish to Tyler's repository, tag, release or retry publication.

- Tyler leads the world, hardware, integration and releases. The contributor leads additional motorcycles and authoring tools. Agree before changing shared physics, pawn, controls, camera, audio, UI or save contracts.
- Name one human reviewer for every AI-produced diff. Assign independent agents separate files or worktrees. Reserve each Unreal binary asset for one editor at a time. Never stash, reset or clean someone else's changes.
- Contributors update affected feature docs and put evidence, limitations and proposed follow-ups in the PR or local handoff. Tyler coordinates shared project status, sprint pages and history, backlog, known issues, roadmap and development and release logs. Leave those files alone unless Tyler assigns that update.

## World design

Read [World direction](Docs/WORLD_DIRECTION.md) before choosing work. Apply its rider and place guidance to changes in rider experience, audio, controls, UI or navigation.

**Before planning or implementing any world assignment**, consult all three references below. This includes GIS and world authoring, roads and intersections, terrain and elevation, land use and properties, vegetation and environmental rendering, buildings, settlements and infrastructure, streaming and generation tools, environmental audio and lighting, world gameplay and navigation, and engineering that materially affects any of them.

1. Design philosophy (`DESIGN_PHILOSOPHY.md`) guides the rider experience.
2. Flint County World Bible (`Docs/Flint-County-World-Bible.md`) governs place and continuity.
3. The shared [Flint County roadmap](Docs/FLINT_COUNTY_ROADMAP.md) governs world sequence and priorities. Check **Where we are** and the relevant phase each time. The active brief limits scope.

The first two are private owner drafts. Never stage or share them. For each unavailable draft, name it and its [shared substitute](Docs/WORLD_DIRECTION.md#three-references) and continue compatible work. Record the [design decision check](Docs/WORLD_DIRECTION.md#design-decision-check) in the brief before planning. Give each delegated agent the same brief, references, fallback decisions and tests. Require one concrete decision per reference and verify those decisions at handoff, even for a short fix.

Tyler controls major creative direction, phase advancement and roadmap changes. Keep recommendations as proposals. On conflict preserve accepted work and IDs, identify the exact decision for Tyler and continue independent work. Protect unreleased discoveries.

## Before editing

- **[Prior work and reuse](Docs/ARCHITECTURE.md#prior-work-and-reuse)** applies to every system before design or implementation. Find the closest implementation and test. Verify what the target ride runs. Cite both sources, state what to reuse, what remains unproven and why any replacement is needed. If nothing matches, name the search scope. Pass findings to delegates. Keep routine fixes brief and update only changed entries at handoff.
- Read the assignment, [current evidence](Docs/DEVELOPMENT_LOG.md), relevant specifications, existing code, target rules and affected configuration. Check Git status and preserve user edits and working behavior.
- Tyler is the director and sets intent and major creative direction. Own routine engineering decisions, testing, documentation and local Git checkpoints. Read the [product roadmap](Docs/ROADMAP.md), [current sprint](Docs/CURRENT_SPRINT.md), [backlog](Docs/BACKLOG.md) and [known issues](Docs/KNOWN_ISSUES.md) before selecting work. Assignment 001 and Sprint 01 are historical.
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
