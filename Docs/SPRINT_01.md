# Sprint 01 — assisted parking lot

**Archived plan.** The playable build is the v0.1 reference. See the [audit](PROTOTYPE_AUDIT.md) for remaining acceptance checks and [current sprint](CURRENT_SPRINT.md) for the next work. The original plan below includes a dynamic body and automatic drive. The local prototype uses a swept upright box and no clutch.

**Status at handoff** — The director expanded the stationary assignment into a rideable demonstrator. The course, keyboard and gamepad mappings, assisted ride, brake channels, speed displays, scoring and reset are implemented. The [evidence log](DEVELOPMENT_LOG.md) identifies verified scenarios and remaining device, endurance and performance checks. The schedule below remains the original estimate.

**Budget** — 50 development hours following Assignment 001. This plan does not count project inspection as gameplay work. The objective is a complete, repeatable launch, turn, stop and reset loop on a placeholder course. [Acceptance criteria](PROJECT_SPEC.md) and [test procedures](TEST_PLAN.md) define completion.

| Order | Hours | Cumulative | Deliverable and checkpoint |
| --- | ---: | ---: | --- |
| 1 | 5 | 5 | Build the level, spawn marker, stationary placeholder pawn and helmet camera. Verify possession and view in three starts (PL-01). |
| 2 | 5 | 10 | Define the command snapshot and Enhanced Input mappings. Display both devices' ranges, release and focus loss (PL-02). |
| 3 | 7 | 17 | Add a supported Chaos body, upright assist, fixed-step instrumentation and safe reset. Check rest stability and reset (PL-03, PL-07). |
| 4 | 6 | 23 | Add provisional automatic drive, throttle ramp, coast and speed display. Measure straight runs (PL-04). |
| 5 | 5 | 28 | Add independent brake requests and stopping traces. Verify each channel and combination (PL-05). |
| 6 | 7 | 35 | Tune assisted turns, stability and camera comfort. Traverse left and right gates (PL-06). |
| 7 | 5 | 40 | Finish route markings, stop-box evaluation, feedback and reset states. Record a hit and a miss (PL-07). |
| 8 | 6 | 46 | Run the device matrix, mixed session, frame-rate comparison and performance captures. Investigate regressions (PL-01 to PL-09). |
| 9 | 4 | 50 | Reserve for fixes, targeted reruns, build verification, evidence log and handoff. |

## Assignment 002 — first five hours

1. Block out a flat 120 m by 80 m lot with a marked spawn, straight lane, two turn gates and a stop box using engine primitives. Keep level-specific changes local until the map loads reliably.
2. Add a minimal stationary C++ pawn with a configurable helmet camera and a cockpit reference. Use a level-specific game mode and one possession path. Provide a way to inspect center and both look limits before full input mapping.
3. Build the Editor target and run PL-01 in Standalone Game. Record the map path, possession count, camera settings, three outcomes and any clipping. Keep drive, balance and drivetrain work for later tasks.

## Scope decisions

At hour 17, resolve unstable support before adding propulsion. At hour 35, prioritize a controllable left and right route over cosmetic lean. Protect the final ten hours for integration and evidence. If time runs short, defer decorative assets, richer UI and additional exercises. Report any failed, blocked or unrun requirement explicitly and carry it into the first weekly session. Manual shifting, detailed tire models, traffic and physical controls belong to later milestones.
