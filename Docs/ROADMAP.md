# Product roadmap

**v0.2 software checkpoint.** [Sprint 04](CURRENT_SPRINT.md) adds the [manual MT-07](../README.md#manual-mt-07), adjustable clutch, selectable neutral and six gears, independent brake demands and early E02 engine synthesis. Rider feedback brought forward the rider's blue-violet instruments from E01 and private engine recording playback from E02, plus revised idle, limiter and clutch pull timing. Keep the neutral bench, assisted MT-07 and legacy ride for comparison. The next proposed model is v0.3 D01 wheel forces and load transfer. Continue H01 when the hardware arrives. The [backlog](BACKLOG.md) and [known issues](KNOWN_ISSUES.md) separate software evidence from interactive and real-bike validation.

[Flint Bend](../README.md#flint-bend) brings an early part of R01 forward to support sustained speed, braking and steering comparisons in v0.2. Keep the parking lot for low-speed work. Free-roam networks and traffic remain in v0.7.

## Seven development milestones and the v1.0 release

Version labels describe scope. The v0.1 assisted ride and v0.2 neutral bench have runtime evidence. Full acceptance remains open. Later rows describe proposed exit tests. Work may overlap when the inputs to a test are stable. Record changes to order or design with the evidence that motivated them.

| Version | Objective | Evidence required to close |
| --- | --- | --- |
| v0.1 · Proof of concept | Ride, turn, stop, reset and tune one assisted motorcycle | Close [PL-01 through PL-09](PROJECT_SPEC.md) on the factory setup, plus preset, resume and unit checks. Carry open checks alongside v0.2 work. |
| v0.2 · Mechanical simulation | Engine, clutch, neutral, six gears, independent brakes and manual operation | Pass [mechanics tests](TEST_PLAN.md#mechanical-simulation) for idle, load, launch, slip, shift, stall, restart, braking and input loss. Repeat the manual loop in game. Preserve assisted controls and v1 presets. |
| v0.3 · Motorcycle dynamics | Wheel contact, suspension, traction, steering torque, roll, balance and falls | Replay left/right steering pulses, low-speed recovery, braking on two grip settings and support loss. Trace steering, roll, contact loads, slip, yaw, assist contribution, fall and reset. Compare to declared maneuver targets. |
| v0.4 · Riding experience | Rider visibility, graphics, sound and instruments | Inspect sightlines at combined head and lean limits, reconcile instruments and engine sound with recorded state, and repeat PL-09 with representative assets. |
| v0.5 · Physical controller | Custom [real handlebar assembly](ARCHITECTURE.md#physical-controller) with steering, twist throttle, both levers, switches and foot controls | Record calibrated travel, simultaneous inputs, latency, disconnect and safe rearm on the actual controller. Replay equivalent commands through software adapters. |
| v0.6 · Rider training | Structured exercises, feedback and performance evaluation | Reproduce pass, miss, boundary and assisted outcomes on launch, stop, slalom and avoidance exercises. Each score links to timed observations and a debrief. |
| v0.7 · Road experience | Free roam, traffic, road hazards and crash consequences | Repeat seeded intersection, occlusion and cut-in scenarios. Verify clearance, reaction, impact, loss of control and recovery records against replay. Complete a free ride without scripted intervention. |
| v1.0 · Complete personal simulator | Integrate, refine, test and package the supported experience | Pass the supported device and mode matrix from a clean packaged start, upgrade existing profiles, complete endurance and frame-time runs, resolve release blockers and publish validation limits. |

## Priorities and overlap

- **Critical now** — physics, engine and drivetrain, input architecture. Test command timing and lost input before transmitting torque. Keep load, steering and grip assumptions explicit.
- **High now** — helmet camera and visibility. Fix obstructed views as they arise. Revisit head motion once chassis roll exists.
- **Medium** — motorcycle appearance and sound. Preserve a legible cockpit. Review the early engine sound against the rider's feedback. Refine it as references and wheel events become available.
- **Later** — physical hardware, traffic AI, large environments, graphic crash presentation and interface polish. Keep collision events measurable early. Defer expensive content until movement, repeatable scenarios and performance budgets support it.

## Review cycle

Use one measurable outcome per sprint. The original [50-hour plan](SPRINT_01.md) and subsequent 5–10 hours per week are planning estimates. Review effort against actual work. Reproduce the issue, classify it, define tests, implement a small change, run the relevant checks, record results and make a local checkpoint. Carry incomplete criteria by ID. Reconsider the model or architecture when a test exposes a missing physical state. Keep [physical validation](PHYSICS_SPEC.md) separate from software acceptance.
