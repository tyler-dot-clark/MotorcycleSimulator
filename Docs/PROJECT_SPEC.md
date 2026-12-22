# Project specification

## Product goal

Build a personal, single-rider simulator for practicing control coordination, situational awareness and hazard recognition. Use the [stock full-power 2019 US Yamaha MT-07 manual](MT07_REFERENCE.md) as the performance reference and keep a first-person helmet view. Use the same model year as the visual reference for the provisional geometry. The simulator cannot replace real-world training. No claim of road readiness, training effectiveness or physical fidelity is supported by the baseline.

**Target machine** per project brief — Windows x64, Ryzen 7 5700G, RTX 3070 8 GB, 32 GB RAM, single monitor at 1920 x 1080 and 60 FPS. Develop with UE 5.9, Visual Studio Community 2026, VS Code and Codex.

## Product direction

The goal is a first-person simulation of control coordination, motorcycle dynamics and rider decisions. The [roadmap](ROADMAP.md) covers manual mechanics, traction and balance, a convincing visual and audio experience, physical controls, exercises and evaluation, and roads with traffic, hazards and crash consequences. The planned physical controller is a real motorcycle handlebar assembly with steering, twist throttle, clutch lever, front brake and switchgear, complemented by a separate rear brake pedal and foot shifter. Support simultaneous independent controls and calibrated analog travel. Keep the keyboard path usable throughout. Document which assists affect each result. Treat model behavior as provisional until independently measured under comparable conditions.

The director owns product intent and major creative choices. The lead developer owns design, implementation, testing, documentation and local checkpoints. Capture requests in the [backlog](BACKLOG.md), set a testable [sprint goal](CURRENT_SPRINT.md) and record [known issues](KNOWN_ISSUES.md) separately from planned features.

## v0.1 proof of concept

Start upright on a level, dry, closed parking lot. Check the controls at rest, set off with direct assisted drive and upright stabilization, steer through a marked route, brake into a box, review the result and reset. Use placeholder geometry, clear markings and a small diagnostic display. Provide keyboard and gamepad mappings through the same input contract. The assisted bike uses direct drive. A separate [neutral engine bench](RIDE_GUIDE.md#try-the-engine-in-neutral) runs without a clutch or wheel connection. Preserve this assisted setup as a regression reference as manual operation develops.

The [prototype audit](PROTOTYPE_AUDIT.md) records the evidence by requirement. PL-03 through PL-06 refer to the **legacy factory assisted bike**. The [MT-07 checks](TEST_PLAN.md#speed-sensitive-steering-checks) specify its separate steering targets. Custom presets and subsequent mechanical modes need their own recorded configuration and targets.

All numerical limits below are **proposed software acceptance thresholds**. They do not describe measured motorcycle behavior. The first playable demonstrator uses a direct speed model in place of a powertrain. See the [development log](DEVELOPMENT_LOG.md) for the keyboard replay and rendered checks. Every row must pass to label this milestone accepted. Record unavailable hardware as blocked.

| ID | Observable requirement |
| --- | --- |
| PL-01 | In three consecutive Standalone Game starts the lot loads, one bike is possessed and the helmet view shows the lane and a cockpit reference. No camera intersection at center or both look limits. |
| PL-02 | Each device independently controls throttle, steering, front brake, rear brake, look and reset. Each analog command reaches within 0.05 of both specified endpoints. Releasing a control returns its command to within 0.05 of neutral in 0.5 s. |
| PL-03 | After settling, hands-off displacement stays below 0.25 m over 30 s, speed below 0.2 m/s and absolute chassis roll below 3 degrees. No fall or numerical fault. |
| PL-04 | Reach 15 km/h from rest within 1.35 s inside the 4 m wide lane. With sustained drive reach a peak of 49 to 50.5 km/h before the far wall. |
| PL-05 | From 15 +/- 1 km/h, stop within 2.2 m on the front brake, 3.5 m on the rear or 1.4 m with both. The inactive channel remains zero. From 49 km/h stop within 14 m with both. No reversal or fall. |
| PL-06 | Complete both marked turns through the gates at 5 to 15 km/h without crossing the boundary, hitting a cone or falling. Full steering at 12 km/h should yield a 6 m radius within 0.05 m. Peak turn rate while accelerating through 40 km/h should be 48°/s within 0.1°/s. |
| PL-07 | Show speed, assistance state and both brake requests. Report box hit or miss within 1 s of a confirmed stop. Score a deliberate miss correctly. Reset from motion or rest within 2 s, ten times without stale inputs or duplicate actors. |
| PL-08 | With each device separately, complete two consecutive launch, turn, box stop and reset runs without intervention. No crash, hang or unhandled error in a 10-minute mixed session. |
| PL-09 | On the target machine, each of three warmed 120 s Standalone Game samples at 1080p averages at least 60 FPS with p95 frame time at most 20 ms. Record settings and frame data. |

Use the [test plan](TEST_PLAN.md) for measurement definitions and evidence. A working demonstrator can be reported with open criteria explicitly listed.

## Subsequent milestones

Use the [backlog acceptance criteria](BACKLOG.md) and [mechanical test plan](TEST_PLAN.md#mechanical-simulation) for future work. No device purchase, external service or real-world training claim is assumed.
