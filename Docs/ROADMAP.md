# Product roadmap

- **Sprint 23 · E06** · [After Dark](AFTER_DARK.md) previews time, lighting and wildlife in the existing county. The approved follow-up adds a 60-minute cycle, lit destinations and a graded atlas. E08 optical calibration and weather remain open.

- **Sprint 23** · [Crash weight and impact sound](CRASH_WEIGHT.md) extends the R03b body and audio work within v0.4. Evaluate the [recorded contact and tire audition](IMPACT_AUDITION.md) before choosing a default mix.

**Rider Experience 2.0** · [Review posture and wind together](RIDER_EXPERIENCE_2.md) before choosing any further v0.4 comfort tuning. Hardware and crash model work stay separate.

**Sprint 23** · The [R03b crash and shutdown pass](CRASH_R03B.md) is approved for publication. Keep v0.5 hardware commissioning separate. Defer physical damage effects until independent failure thresholds exist.

**Sprint 23 facility follow-up** · [Flint River Motor Works](MOTOR_WORKS.md) establishes repeatable routes for v0.5 control calibration. Keep these available in free ride when structured v0.6 exercises arrive.

**Sprint 23 player experience follow-up** · [Cockpit and menu review](PLAYER_POLISH.md) brings forward controller access to the existing engineering settings. Preserve riding behavior and physical controller commissioning as separate work. The free-ride atlas now shows current position without collecting road history.

**Sprint 23 sound follow-up** · [E12](FLINT_AUDIO.md) brings the County soundscape, atlas feedback and scene transitions into the v0.4 preview. The local mixer revision adds independent environmental levels and paused previews. The director approved the revised pavement sound. Physical pad checks remain open. No change to the handling model.

**Sprint 23 · Keep the ride alive.** The manual County ride now connects tire support, loose surfaces, flight, crash motion and deliberate recovery. This brings the physical part of R03 forward. Retain field calibration, rider feedback, impact audio and later debrief as separate milestones. No traffic, injury simulation or new roads.

The [personal Windows ride](WINDOWS_DEMO.md) brings E02 forward with an optional private Audio V2 bank. Public builds retain synthesized playback. Compare against synchronized RPM and load before drawing conclusions about accuracy. The [current sprint](PROJECT_STATUS.md) also keeps the left diagnostics behind F3 in Flint County. The v0.4 preview adds the [aerial map](COUNTY_ATLAS.md) and destination travel to the existing controller and motorcycle lighting work. It retains the mechanical baseline, [regression suite](REGRESSION.md) and [Windows demo](WINDOWS_DEMO.md). Evaluate the connected pad and complete H01 when the components arrive. Night lighting and the broader v0.4 acceptance tests remain open.

**Sprint 19 · [Gravity, pitch and traction](PHYSICS_SPEC.md#county-roads).** D05 and D06 bring signed hill movement, coupled pitch and heave, lift, touchdown and rider posture to the existing manual County ride. The dry traction follow-up distinguishes normal drive slip from wheelspin. The next hardware step is H01 input calibration. Compare measured lever traces against the keyboard runs and check steering direction, dead zones, latency, loss and rearm. Keep physical validation separate from controller integration.

**Sprint 18 · [Road dynamics](PHYSICS_SPEC.md#county-roads).** The v0.3 D03 and D04 software work now covers two sprung points, variable grip, lift and recontact, steering geometry, tire response and grade stops on Flint County. The earlier ride remains selectable. Next compare assisted and measured steering when H01 hardware arrives. Independent motorcycle measurements remain a separate dependency. E02 sound work can proceed while waiting for devices and recordings.

**Sprint 17 · [Flint County environment and graphics](COUNTY_ART.md).** E03 delivers a runtime lighting switch, field planting, revised forest silhouettes and scalable rendering on the shared map. Keep rider geometry out of the helmet. Next check transitions in motion, measure longer runs on the demo display, and trial additional tree assets only with confirmed distribution rights. H01 remains ready on hardware arrival.

**Sprint 12 · Flint County landscape.** E03 and R01 now share a continuous county heightfield, surveyed against the playable roads and lots. Preserve this surface and the repeatable viewpoint set for the next material, foliage, lighting and water passes. Require an in-motion ride and a performance comparison on the presentation machine before demo sign-off.

**Sprints 08–11 · [Flint County](FLINT_COUNTY.md).** R01 brings free exploration forward with 24 two-way roads, Copper Gap, Fire Tower Ridge, multiple river crossings, Milltown and Lookout Dam. Preserve Valley for a repeatable circuit. Prioritize a rider review of junction visibility, hill comfort, pacing and navigation before adding roads. H01 can resume on hardware arrival. E03 continues district polish and presentation testing. R02 and R03 still require traffic and event systems.

**Sprint 07 · v0.4 demo preview.** The [Flint River Valley](RIDE_GUIDE.md#flint-river-valley-demo) circuit brings the scenery and elevation portions of E03 and R01 forward for a group demonstration. Preserve the old test courses.

**v0.3 in progress.** [Sprint 06](CURRENT_SPRINT.md) adds D02 to the [manual MT-07](RIDE_GUIDE.md#try-countersteering). Simulated bar torque, tire slip angles, yaw and roll now interact with D01 wheel loads and braking. The virtual rider is adjustable. [Trail braking](RIDE_GUIDE.md#try-trail-braking-in-the-simulator) adds progressive controls, shared tire grip and a four-second pressure and lean display. Falls end the attempt. Preserve the Sprint 05 wheel and Sprint 04 ideal rolling comparisons. Next test H01 as hardware arrives. D03 and D04 cover measured tires, full contact and steering fidelity. See the [backlog](BACKLOG.md) and [known issues](KNOWN_ISSUES.md) for open evidence.

[Flint Bend](RIDE_GUIDE.md#flint-bend) brings an early part of R01 forward to support sustained speed, braking and steering comparisons in v0.2. Keep the parking lot for low-speed work. Traffic remains in v0.7.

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
