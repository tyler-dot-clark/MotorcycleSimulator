# Product backlog

Ordered within each version. **Selected** is scoped in the [current sprint](CURRENT_SPRINT.md). **Queued** awaits its dependency. **Open** carries evidence or risk forward. Later versions are planned and can move as evidence develops. Keep stable IDs when moving work. Close with a revision and a link to the [development log](DEVELOPMENT_LOG.md). Link defects to [known issues](KNOWN_ISSUES.md).

## v0.2 · Mechanical simulation

| ID / status | Work and dependency | Acceptance |
| --- | --- | --- |
| M01 · [Done d6bdfe4](DEVELOPMENT_LOG.md) | Add a repeatable command and state trace for an isolated C++ model. | Same step-indexed input produces matching traces across frame groupings. Report a deliberately altered step. |
| M02 · [Done d6bdfe4, revised 4067a97](DEVELOPMENT_LOG.md) | Simulate engine speed under torque, drag, inertia, idle control and limiter. Use M01 and the [2019 US MT-07 reference](MT07_REFERENCE.md). | Pass neutral sweep, load, crank peak and response tests. Read RPM from completed engine state. No change to assisted motion. |
| M03 · [Software passed 5874504](DEVELOPMENT_LOG.md) | Normalized clutch, kill, starter, ordered shifts and explicit rearm. Keep hardware checks under H01 and manual coupling under M05. | Inject stale, held, simultaneous and lost controls, zero and many steps, pause, reset and simulated disconnect. Verify inhibited drive until rearmed. |
| M04 · [Done 4ab5c9e](DEVELOPMENT_LOG.md) | Protect v1 and MT-07 sessions. Read authored defaults on repossession. | Verify named and rolling fixtures, units, limits, notes, invalid input protection and factory values after taking control again. |
| M05 · [Software passed 54da64f](DEVELOPMENT_LOG.md) | Couple the clutch and rear drive to a provisional straight-line load. Include friction zone, stall, engine braking and restart. | Demonstrate disengagement, partial slip, locked drive, controlled launch, forced stall and restart. No speed jump on engagement. |
| M06 · [Software passed 54da64f](DEVELOPMENT_LOG.md) | Stock primary, six forward and final reductions with manual shift transitions and selectable neutral. | Exercise every ratio in both shift directions. Enforce range and shift policy, verify speed relationships and interrupt torque as specified. |
| M07 · [Software passed 54da64f](DEVELOPMENT_LOG.md) | Apply independent front and rear brake torques. Replace brake priority in manual mode. | Test each channel, both together, coast and brake against throttle. Check torque signs, energy and zero-speed behavior. |
| M08 · [Software passed 54da64f](DEVELOPMENT_LOG.md) | Integrate an opt-in manual ride with RPM, gear, clutch and stall feedback. | Start from rest in neutral with the engine off, then complete two launch, shift, stop, restart and reset cycles. Preserve the assisted ride, F2/F3 and US units. |

The [test plan](TEST_PLAN.md#mechanical-simulation) defines M01–M08 checks. Mechanical parameters are provisional. Use the [MT-07 mass, stock ratios and comparison plan](MT07_REFERENCE.md) in M05–M08. Track neutral response evidence separately under KI-08. A working manual loop is the milestone outcome.

## Work carried from v0.1

| ID / status | Priority and scope | Acceptance |
| --- | --- | --- |
| P01 · Open | Critical timing and input loss, KI-01/02 | Quantify startup and in-ride time loss. Prove no repeated command, stale throttle or motion from an invalid sample. |
| P02 · Open | High visibility and device checks, KI-05 | Finish PL-01/02 and interactive tuning checks. Record actual hardware, extrema, release and recovery. |
| P03 · Open | Regression and performance, KI-06 | Complete missing PL-03/04/06/07 repetitions and measurements, PL-08 endurance and PL-09 timing. Preserve PL-05 as a regression. |
| P04 · Open | Scoring integrity, KI-04 | Separate layout and timed scoring before adding more courses. Cover edge crossings, contacts, resets and hitches. |
| P05 · [D02 comparison 9746154](DEVELOPMENT_LOG.md) | Sprint 06 separates keyboard turn-in rate from sustained intent. Keep the old fade and presets in comparison modes. Rider review pending. | Compare 100 ms and 3 s at 5, 30 and 60 mph. Check reversal and release, then compare the helmet view and measured bars under H01. |

## Later work

| ID / version | Why this follows | Observable outcome |
| --- | --- | --- |
| D01 · v0.3 [software 33df8ae](DEVELOPMENT_LOG.md) | Separate front and rear inertia, contact, slip and suspension loads. Compare against Sprint 04. Keep calibration open under KI-11. | [Wheel checks](TEST_PLAN.md#wheel-dynamics) require passive braking, no force without support, load transfer, slide recovery, less turning grip while braking and longer low-grip stops. |
| D02 · v0.3 [software 9746154, braking d39b92d](DEVELOPMENT_LOG.md) | Integrate bar torque, slip angles, yaw inertia, countersteering, roll dynamics, adjustable balance and fall recovery on D01. Include progressive brake entry, release and F3 review. | [Replay steering pulses](TEST_PLAN.md#countersteering-and-balance), release, reversals, two grips, support loss, assisted and unassisted cases, a fall and reset. Body contact moves to D04. |
| D03 · v0.3 open | Measure tire and suspension inputs before replacing the flat support model. Requires D01 traces and independent reference data. | Compare wheel speeds, axle load and travel within declared tolerances on held-out runs. Check lift, recontact, grade changes and assists independently. |
| D04 · v0.3 open | Address [KI-12](KNOWN_ISSUES.md) after D02. Refine tire relaxation, trail, steering inertia and rider motion. Use H01 for angle and latency checks and D03 for contact loads. | Compare measured entry and release traces on held-out runs, log intervention torques and declare tolerances first. Check sustained braking and release against logged bar torque and lean under KI-13. Verify first body contact against known geometry, loss of grip and recontact independently of the current stop thresholds. |
| E01 · v0.4, blue-violet cluster preview | Check dash visibility, local clock and session mileage over a longer ride. Refine the procedural 2019 MT-07, mirrors, materials and camera once chassis pose stabilizes. | Helmet, controls and instruments remain readable through head travel and bank. Replace placeholder bike and surroundings within PL-09 budget. |
| E02 · v0.4, revised engine preview | [Twin audio](DEVELOPMENT_LOG.md) blends a private recording with synthesis. Check starter and idle balance, the transition to throttle and the audible dips between limiter hits. Compare throttle roll-off, engine braking and clutch pull with rider-perspective recordings at known RPM and gear. Reserve additional clips for independent listening checks. Shift, tire and environment layers need their own events. | Check gain, pitch, load response, stall and restart against captured controls. Compare to reference recordings and verify later event layers fire once. |
| E03 · v0.4, Sprint 07 preview | [Valley](../README.md#flint-river-valley-demo) opens a graded route with distinctive farm, crossing and ridge views. Follow up with material and foliage refinement, water and mirror treatment and the actual demo display. Depends on the E01 cockpit and the rendered baseline. | Pass the [Valley checks](TEST_PLAN.md#flint-river-valley), inspect the same viewpoints in motion and profile PL-09 with the final display. |
| E04 · v0.4, queued | Review any third-party art asset for source, license and repository redistribution rights before import. Use the E03 reference views to compare. | Retain provenance with each accepted asset and repeat views, frame pacing and startup checks. |
| H01 · v0.5, bench in progress | First order placed. [F4 controller bench](../README.md#controller-bench) and DirectInput adapter at 5874504. Test the knob and two switches before adding bars, twist grip, levers, switches and pedals. | Measure actual IDs, travel, latency and simultaneous controls. Prove safe disconnect and rearm. Compare replay with keyboard assistance varied. Keep keyboard operation available. |
| T01 · v0.6 | Structured start, braking, slalom and avoidance drills need P04 and stable handling. | Replay identical inputs to reproduce outcome, timing and errors. Use the D02 pressure and lean history to evaluate the timing of a simulated brake release during turn-in. Report assists, contacts, head checks and actionable rider feedback. |
| R01 · v0.7, playable preview | [Flint County](FLINT_COUNTY.md) connects 31.11 miles through 14 junctions. The graph remains connected when any one link is removed in testing. Preserve legacy rides. | [Test each movement and direction](TEST_PLAN.md#flint-county). Finish human navigation, lot maneuvering, hill starts and presentation checks before adding mileage. |
| R04 · v0.7, queued | After R01 rider feedback, refine the valley sightlines, mill race, river ambience, short turn lanes and private approach boundaries under E03. | Follow signs from all six lots without HUD, confirm terrain and shoulder clearance in both directions, check landmarks at speed and rerun PL-09. |
| R02 · v0.7 | Traffic and hazards require R01 and T01 event capture. | Seeded intersections, occlusions and cut-ins yield comparable response times, clearances and outcomes across retries. |
| R03 · v0.7 | Crash consequences and later visual effects depend on trustworthy contact and fall events. | Reproduce impact, loss of control, recovery and debrief. Distinguish modeled consequences from any unvalidated severity estimate. |
| F01 · v1.0 | Interface polish, integration and release testing follow the feature set. | Complete the [release checks](ROADMAP.md) including packaged launch, device matrix, settings upgrade, performance and endurance. |

For each physical claim, plan independent reference runs and tolerances alongside the affected model. If references are missing, publish the gap and label the behavior provisional.
