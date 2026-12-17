# Sprint 02 · Engine in neutral

- **Milestone** — v0.2 mechanical simulation
- **Status** — Completed at d6bdfe4. Follow-up 4067a97 adopts the [2019 US MT-07 reference](MT07_REFERENCE.md). See [measured results](DEVELOPMENT_LOG.md) and [launch instructions](../README.md#try-the-engine-in-neutral).
- **Reference** — [v0.1 audit](PROTOTYPE_AUDIT.md) at 0f31990. The playable bike stays available.

## Goal

Given a recorded throttle sequence, show how a running engine gains and loses RPM, responds to load, limits speed and returns to idle. Demonstrate it without moving the motorcycle. This isolates torque and timing errors before clutch, wheel or steering behavior can hide them.

## Work in order

1. **M01 · Repeatable test.** Define a fixed-step input script, model parameters, trace columns and comparison tolerances. Add a development-only runner in the existing module. Verify the comparison catches a changed input and reports the first differing step.
2. **M02 · Engine.** Implement a C++ state update driven by throttle and an external test load. Use the [physics proposal](PHYSICS_SPEC.md#proposed-v02-mechanics), bound inputs and reject invalid configuration. Run the constant-torque case before idle and limiter tests.
3. **Observe.** Provide RPM, torque terms and limiter state in a local trace. Expose a minimal development readout for the neutral test. Keep test output isolated from rider presets. No permanent cockpit redesign.
4. **Protect the ride.** Run the [M01/M02 checks](TEST_PLAN.md#mechanical-simulation), existing factory scripts at all three rates and rendered views and tuning checks. Investigate any change against the [audit measurements](DEVELOPMENT_LOG.md). Track startup hitches under KI-01.

## Exit checklist

- [x] M01 trace, intentional mismatch and frame grouping checks pass.
- [x] M02 analytical, idle, loaded, throttle sweep, limiter, recovery and reset cases pass with recorded tolerances.
- [x] M02 follow-up checks both crank peaks and measures response to a roll-on and W. Real neutral response remains open under KI-08.
- [x] Neutral test transmits zero wheel torque. Assisted controls, scoring, camera, presets and mph displays still pass their regression checks.
- [x] Development Editor build, runnable commands, results, limitations and local Git checkpoints are recorded. A reader can reproduce the test without editing code.

**Outside this sprint** — wheel coupling, live clutch and shift bindings, gear selection, new saved fields, tire forces, asset upgrades and audio. [M03 and M04](BACKLOG.md) must address loss of control input and preset compatibility before those changes reach the rider. Carry incomplete v0.1 checks in P01–P04. No hardware dependency for the engine test.
