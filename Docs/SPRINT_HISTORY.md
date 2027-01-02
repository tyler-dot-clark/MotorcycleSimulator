# Sprint 22.1 · Overnight reliability and atlas quality

[Project status](PROJECT_STATUS.md) assigns this pass. [Sprint 22](SPRINT_HISTORY.md) remains the geographic and riding baseline. Recovery branch `codex/pre-sprint22-1` holds 755a526. The director subsequently authorized the public GitHub milestone `v0.4-atlas-reliability`. Personal recordings, profiles, captures and packages remain local.

## Acceptance

1. Reproduce or clear each review finding. Require the [24-view sweep](COUNTY_ATLAS.md) at 900p and 1080p to reach full available imagery with zero stationary requests, uploads and evictions, within the existing memory budget.
2. Exercise held controls through direct and paused map entry, focus flush, reconnect, remapping, confirmation and arrival. Obstruct a confirmed trip, check state and navigation, then complete a retry. Verify temporary discovery write failure and subsequent recovery.
3. Compare rendered views of six destinations, four crossings, overview, slopes, fields, confirmations, minimap and arrival. Preserve the survey, motorcycle model, bindings, lighting, audio and graphics settings.
4. Measure at least 30 real minutes of mixed navigation and riding at 1080p High with at least 100 arrivals and recoveries. Compare the 60 FPS riding objective with the profile baseline.
5. Run Full on final source, package and repeat Atlas and Travel at both resolutions. Check player controls, lights, local audio, shortcuts and title entry. Leave the game closed with local evidence and [remaining checks](KNOWN_ISSUES.md).

# Sprint 22 · Flint County from Above

Recovery branch `codex/pre-sprint22` points at 632e131, including the local lamp refinements.

## Acceptance

1. Render a north-up, full-screen aerial view of the actual county. Inspect the forest, bridge, apron, ridge shadows, water and fields. Keep crisp roads, legible scale, heading and a simplified riding minimap. Verify registration with overlays off and on.
2. Support Xbox, keyboard and mouse pan, zoom, focus, postcard, deliberate confirmation and cancellation. Freeze motion and progress, preserve emergency stop and require neutral inputs on return. Remove store routing everywhere. Keep manual Home and recovery.
3. Validate all six bays and ride out of each. Reject unsupported and obstructed requests. Preserve engine safety and the 25 m discovery rule across travel, recovery and restart.
4. Exercise the [atlas tests](COUNTY_ATLAS.md) and Full regression. Review 900p and 1080p captures, pan timing, first open, memory, the 60 FPS ride target, offline pak inventory, private startup audio and native launch.

See [measured results and remaining rider checks](DEVELOPMENT_LOG.md). No changes to motorcycle dynamics, traffic, geography or lighting are in scope.

# Sprint 21 · The riding experience

[Project status](PROJECT_STATUS.md) owns the sprint number. [Earlier plans](SPRINT_HISTORY.md) remain available. Recovery branch `codex/pre-sprint21` protects the local audio and launcher changes at 9cc83cc. The director’s headlight addendum replaces the horn.

## Acceptance

1. Start the manual County ride from one native shortcut. Render an indeterminate loading scene and a moving golden-hour title. Reject held inputs, stick clicks, drift and triggers. Consume an intentional press. Enter stationary in neutral, engine off and low beam lit. Restore selected ride lighting.
2. Complete a ride using the [Xbox layout](RIDE_GUIDE.md#xbox-free-ride). Preserve keyboard, USB priority, mechanical interlocks, comparison launchers and fixed-step actuators. Verify Back chords, analog levels, view return, rider shift, independent signals and lamp state.
3. Exercise all ten pause actions and keyboard, mouse and pad navigation. No accumulated time, pending shifts or movement while paused. Require safe reacquisition, retain stop priority and show disconnect recovery. Confirm destructive navigation. Persist control swaps and mix changes independently of engineering profiles.
4. Check both projected beams, cluster and rear lights with actual rendered captures, pose probes and repeated timing windows. Compare lighting under reduced ambient light. No time-of-day cycle, new roads, traffic, hardware changes or drivetrain tuning.
5. Exercise the [regression suite](REGRESSION.md) and inspect the Win64 Development build separately. Verify private sound locally, keep distributable output clean and relaunch. Record measurements and limitations in the [log](DEVELOPMENT_LOG.md). The [personal playtest](WINDOWS_DEMO.md#controller-playtest) and physical validation are independent gates.

## Headlight refinement

Use one fork frame for dipped and main optics. At fixed exposure within each triplet, compare off, low and high on sunlit asphalt, in tree shade, at Golden Hour and with reduced fill. Require restrained daylight response, a broad dipped pattern, a distinct increase at distance, and visible movement to both steering stops. Verify the live display under power, lean, pitch and braking. Keep the daylight lens lit, existing presets and private launch flow. Check the [image tolerances and F5 controls](TEST_PLAN.md#headlight-projection).

Stay on this milestone for feedback. No subsequent sprint has been selected.

# Sprint 20 · Engineering consolidation and reliability

The [project status](PROJECT_STATUS.md) owns the current sprint number and delivery state. The [sprint archive](SPRINT_HISTORY.md) preserves the previous plans. See the [engineering review](ENGINEERING_REVIEW.md) for the hypotheses and frozen acceptance criteria.

## Delivery gates

1. Preserve the last playable revision, active model, comparison modes and profile compatibility. Record baseline and follow-up measurements in the [development log](DEVELOPMENT_LOG.md).
2. Unify the 120 Hz clock, account for lost steps and compare full trace samples with the same timestamped commands across five constant rates and variable delivery.
3. Keep kill dominant across invalid samples and pauses, recover safely, preserve fresh brakes and test simulated controls. Evaluate existing gates and stops only on completed steps.
4. Build and run the regression tiers and inspect an independent Win64 Development package. Keep binary artifacts and local reports out of Git.
5. Document hardware commissioning and unverified claims. No new gameplay, environment, hardware purchases or automatic transition to the next sprint.

## Evidence

Software delivery complete at 0f29a0a. All 22 Full entries passed, including the repaired side-view sequence. Both Development targets compiled and the standalone replay passed. See the [regression instructions](REGRESSION.md), [Windows demo](WINDOWS_DEMO.md) and [commissioning checklist](HARDWARE_COMMISSIONING.md). Cold launch, manual keyboard and audio checks on the presentation PC and H01 remain open. Keep this milestone here until the director selects new work.

# Sprint 19 · Gravity, pitch and traction

**Rider follow-up.** Preserve the signed hill response. Require a centered second-gear 8,000 rpm release at 30 mph to lift more than the original 36 mm and produce less than 62% peak slip. A first-gear 25 mph roll-on should accelerate without a spin alert when the tire is within its working range. Keep a clear spin warning under sustained excess slip. Check lower grip, turning, braking, landings, ordinary launches and the live keyboard replay.

**Follow-up results.** Dry roll-on peak slip fell to 6.40% with no spin alert. The centered 8,000 rpm release reached 72.6 mm of lift with 48.54% peak slip. Reduced grip retained spin without lift. Controller checks passed at 30, 60 and 120 Hz. See the [comparison and limits](DEVELOPMENT_LOG.md).

**Goal.** Deliver D05 and D06 on the existing manual County ride. Keep previous handling selectable and protect controller and preset compatibility.

**Acceptance.** After parking release, coast in the correct direction on both headings of an 8% grade in neutral or with the clutch open. Hold, release and stop with either brake. Test clutch engagement through zero, spawn, recovery and loss of control. Check chassis force response, transient tire grip, airborne force limits, powered lift, rear lift under braking, landing and rider position. Replay the 30 mph second-gear case across release rates and grip levels. Verify normal and rapid keyboard releases, trail braking, junctions, directed routes and a rendered ride. Record provisional assumptions and unresolved validation needs.

**Delivery.** [CountyRide.cmd](../CountyRide.cmd) selects the new manual ride. [CountyRoad18.cmd](../Tools/Presets/CountyRoad18.cmd) retains the previous hill hold and handling. Win64 Development Editor built. Slope, pitch, grip and steering checks passed along with scripted controller replays, 120 junction turns, the 48-leg tour and a rendered lift and landing. See the [development log](DEVELOPMENT_LOG.md) for test conditions. H01 hardware and independent physical checks remain open.

## Sprint 18 · Road contact and motorcycle response

**Goal.** Let the two contact patches respond to the existing County roads, changing grip, suspension motion and steering forces. Preserve a selectable Sprint 17 ride, input semantics, saves, existing boundaries and stationary assistance.

**Acceptance.** Test front and rear independently on rough and smooth profiles, grades, a crest and a depression. Require finite bounded travel, zero unsupported tire force, lift at high transfer, unloaded spin and stable recontact. Compare stop distances, cornering force limits, response and release under braking. Check reset, stall, rest and launch on hills. Build Win64 Development Editor, run actual pawn checks through all 24 roads and a rendered climb, inspect telemetry and retain the prior handling checks. Report artificial limits and reference gaps separately.

**Delivery.** [CountyRide.cmd](../CountyRide.cmd) is ready for rider review. The Win64 Development Editor build, 48 directed legs, 120 junction turns, road sweep, steering and brake checks, preset tests and rendered climb passed. See the [development log](DEVELOPMENT_LOG.md) for measurements. Compare with [CountyClassicDynamics.cmd](../Tools/Presets/CountyClassicDynamics.cmd) using the same settings. Rider feedback, physical controls and reference validation remain open.

**Rider review.** The first ride felt similar to Sprint 17. Open follow-ups [D05 and D06](BACKLOG.md) cover free rolling on grades and the balance between wheelspin and front lift. Both have software tests we can design before hardware integration.

## Sprint 17 · Living landscapes and graphics controls

**Goal.** Improve open ground and mountain forest on the same Flint County ride. Keep the road graph, handling, discovery, saves and rider-free helmet unchanged.

**Acceptance.** A. Offer F5 controls, persistent local settings, adapter detection and benchmark suggestions. B. Switch both skies without map or pawn replacement. C. Compare pasture and verge growth in daylight and low sun. D. Inspect forest silhouettes and shading at the ridge. E. Evaluate supported render paths and fallback, repeat the 1080p climb targeting 60 FPS, check the 24 roads and verify manual riding. Keep formal PL-09 and subjective rider review separate.

**Delivery.** [Built and tested](DEVELOPMENT_LOG.md) on the existing map. Use [CountyRide.cmd](../CountyRide.cmd) and F5. The 1080p Golden Hour climb averaged 70.70 FPS on native Ultra and 68.71 with TSR at 85%. The settings and fallback checks passed. Verified 19 views per lighting or rendering comparison, all 24 roads and 120 scripted turns. Rider review, a second physical GPU and formal PL-09 remain open.

## Sprint 16 · Flint County sight distance

**Goal.** Keep the same map, road network, bike, controls and saves. Improve road sign legibility, tree draw distance and ridge detail. Hold back the golden glare and fog.

**Acceptance.** Capture matching 1080p views of the Fire Tower approach from 90 m and closer, Skyline Drive, Spillway Drive, open country and the bridge. Inspect for striping, coverage, exposure and legible route names. Build Development Editor and repeat the terrain survey, 60 Hz ride checks and 1080p climb diagnostic. Aim for 60 FPS and p95 below 20 ms. Keep in-motion rider review separate.

**Delivery.** The [build, images and ride checks](DEVELOPMENT_LOG.md) passed. Inspected the Fire Tower sign at 128, 98 and 73 m before the junction. Skyline Drive shows wooded ridges and clearer evening light. Golden Hour averaged 86.52 FPS with 16.711 ms p95 in the short climb at 1080p. Review transitions and sign readability in motion on the demo display before closing E03.

## Sprint 15 · Flint County from the saddle

**Goal.** Keep hands, gloves and rider geometry out of the helmet view. Improve close foliage, buildings, road edges and river light, and offer a late sun ride alongside summer daylight. Keep the same roads, inputs, saves and bike dynamics.

**Acceptance.** Compile Development Editor. Check unobstructed cockpit and stable exposure through shade. Inspect both daylight and low sun at matching helmet stations, check live mirrors, verify 24 roads and run 60 Hz junction and parking regressions. Compare 1080p Showcase motion to the Sprint 14 one-minute sample, targeting 60 FPS and p95 under 20 ms. Keep rider comfort and visual sign-off separate.

**Delivery.** [Golden Hour](../Tools/Presets/CountyGoldenHour.cmd) and [Daylight Showcase](../Tools/Presets/CountyShowcase.cmd) at cfc9a5f passed the matched image checks. Golden Hour passed the 120-image terrain sweep. One-minute 1080p climb averages were 104.36 FPS and 109.04 FPS respectively. See [results and remaining gaps](DEVELOPMENT_LOG.md). Next compare the bridge and shaded climbs on the rider’s display, paying particular attention to distant haze, foliage transitions and mirror brightness.

## Sprint 14 · Flint County visual realism

**Goal.** Improve the helmet view in motion across the existing 24 roads. Replace visibly synthetic vegetation, repeated rock stacks and exposed field edges, refine the cockpit, pavement, light and atmospheric depth. Preserve the Performance fallback and simulation.

**Acceptance.** Inspect source rights and reproducibility. Compare helmet captures against Sprint 13 in forest, farmland, mountain, river and village settings. Check that the road, instruments, shadows and mirrors stay legible. Run the Win64 Development Editor build, terrain sweep, 60 Hz County gameplay checks, Showcase images and the warmed 1080p High profile. Aim for at least 60 FPS and p95 under 20 ms in each timed climb. Treat photographic fidelity and rider comfort as open visual judgements.

**Delivery.** [Ridable preview](COUNTY_ART.md) at faad284. High averaged 119.62–119.91 FPS over three climbs at 176ff2d. With final art, Showcase passed the 120-view sweep, mirror, junction and parking checks and measured 113.89 FPS over a single minute. See [evidence](DEVELOPMENT_LOG.md). Evaluate Rattlesnake Cut, Skyline Drive, South Mountain and the town approaches on the intended display. E01 and E03 remain open for mirror fidelity, more convincing towns, foliage transitions and water.

## Sprint 13 · Flint County graphics

**Intent.** Preserve the playable road graph and manual bike. Bring summer afternoon light, scanned surfaces, varied woodland, river motion, rural landmarks and cockpit finishes to the full County. Keep Performance as the existing fallback. Make High the normal ride and test Showcase separately with rear visibility.

**Acceptance.** Check asset provenance and licensing, compile Win64 Development Editor, inspect the same helmet stations across all 24 roads, run the geometry and riding checks, verify Performance and Showcase startup and test High on the three warmed 1080p Copper Gap climbs. Require 60 FPS and p95 at or below 20 ms in each. Target 75–90 FPS or better. Recheck the original courses. Leave human comfort and presentation display approval open.

**Delivery.** Sprint 13 is ready for a director ride. a6b1bda supplies the scans and material graphs, 91bfbba implements the [three profiles](COUNTY_ART.md) and bbd5ddf corrects gravel and rock texture precision. High measured 85.08–85.92 FPS on the three climbs before that last UV change. The corrected build passed the 120-view sweep and 60 Hz riding checks. See the [development log](DEVELOPMENT_LOG.md) for test boundaries. Review mirror motion, foliage transitions and sign readability on the demo display, then continue H01 when the hardware is available.

## Sprint 12 · Flint County terrain

**Goal.** Rebuild the entire county landscape for future art passes. Preserve the road graph, road contact, navigation, discovery, bike setup and existing rides.

**Acceptance.** Share one height surface from riverbed to skyline. Require continuous tile boundaries, finite slopes, clearance under all roads, junctions and lots, open bridge channels, consistent vegetation placement and no exposed skirts. Inspect full rotations at a station on every road. Check the possessed ride, older routes and the three warmed PL-09 runs separately. Reserve human comfort and in-motion art review for the director.

**Delivery.** 8b8bd20 replaced the terrain generator. 0125680 refined limestone and texture projection. The build passed the surface survey, 120 helmet views across 24 roads, the 48-direction accelerated tour and junction and parking checks at 30, 60 and 120 Hz. See [measured results](DEVELOPMENT_LOG.md) for the timing configuration and scope. [Ride the new terrain](FLINT_COUNTY.md) and review KI-16 before the next graphics pass.

## Sprints 08–11 · Flint County

**R01 playable preview.** [County.cmd](../Tools/Presets/County.cmd) selects the 31.11-mile network. The director requested Copper Gap, Fire Tower Ridge, the river roads and Milltown, then Lookout Dam in one delivery. The initial integrated checkpoint is 59bfcc1. See [ride suggestions](FLINT_COUNTY.md#four-rides-through-the-same-county), [test plan](TEST_PLAN.md#flint-county) and [measured results](DEVELOPMENT_LOG.md).

**Acceptance.** Require meaningful connected choices at all 14 junctions, every movement rideable both ways, supported grades, six accessible lots, direction-aware recovery, no discovery by jumping, local persistence and clean original-course regressions. Check PL-09 and rider comfort separately. Keep signs-only route finding, visibility from the saddle, live rehearsal and real-world validation open until reviewed. H01 remains ready for hardware.

**Engineering results.** 4947016 passed all 120 movements and six parking turns at 30, 60 and 120 Hz. After a timing harness correction, all three 1080p offscreen Copper Gap runs met the PL-09 thresholds. Rehearse on the presentation display. The [development log](DEVELOPMENT_LOG.md) distinguishes the earlier accelerated tour from the final hill checks.

## Sprint 07 · Flint River Valley

**Demo acceptance.** Preserve Flint Bend and Practice Lot. Give the manual rider a continuous fictional North Alabama loop through open farmland, a river crossing and a wooded grade. Check it from the helmet with the dash and map visible. Exercise ordered station jumps and recovery on a grade. Require one possessed lap without contact, falls, lost support, dropped fixed steps or more than 1.75 m of lane error. Check gravity in both directions against the same level coast. Inspect the rendered ride separately from simulation timing. Keep the larger network and live audience review open.

**Playable checkpoint 27b83a4.** [Valley.cmd](../Tools/Presets/Valley.cmd) starts the manual MT-07 at the trading post. Use [the short demo route](RIDE_GUIDE.md#flint-river-valley-demo). See [verification](TEST_PLAN.md#flint-river-valley) and [measured results](DEVELOPMENT_LOG.md). Remaining review covers human ride feel, visual comfort in motion and sustained performance on the presentation display. Rehearse before the meeting. Keep H01 ready when the controller arrives.

**Director ride.** The director completed the full loop and preferred the hill climb and mountain roads. This informed the [County expansion](FLINT_COUNTY.md).

## Sprint 06 · Countersteering, lean and balance

**[Trail braking](RIDE_GUIDE.md#try-trail-braking-in-the-simulator) checkpoint d39b92d.** At 30 mph in second gear compare coasting and 25%, 50% and full front and rear pressure in mirrored turns. Preserve steering intent, prevent abrupt target loss and keep a controlled turn on moderate pressure. Verify progressive keyboard application, light hold and release, direct analog input, combined grip limits, lock and loss of control at excessive demand. Replay a decreasing-pressure corner entry and check the possessed bike at 30/60/120 Hz. Preserve profiles and comparison rides.

**D02 software checkpoint 9746154.** [Manual.cmd](RIDE_GUIDE.md#try-countersteering) uses the dynamic bike by default. See [the model](PHYSICS_SPEC.md#countersteering-and-balance), [tests](TEST_PLAN.md#countersteering-and-balance) and [measurements](DEVELOPMENT_LOG.md). The [previous wheel model](RIDE_GUIDE.md#try-wheel-dynamics) remains selectable.

**D02 software gate.** Preserve Sprint 05 with `Manual.cmd wheels`. Require a measured opposite bar and steering torque before the intended lean and turn at 30 and 60 mph, direct steering at 5 mph, mirrored left and right responses, stable assisted release and a comparison with assistance at zero. A short high-speed tap should demand less lean than a hold. Test discrete input loss, measured bar bypass, combined braking on two surfaces, unsupported wheels, a latched fall and recovery with R. Record actual tire, motion and assistance traces. Check the possessed Flint Bend ride at 30/60/120 Hz, rendered cockpit, mixer, tuning and comparison modes before handoff. Rider review, hardware and real-bike validation remain open.

**Next.** Compare quick inputs, sustained turns and the return to upright from the helmet. Save a v5 preset with notes. Prioritize [H01](CONTROLLER_BUILD.md#first-power-up) when the first order arrives. D03 requires independent measurements. Until then use D04 for further tire and steering work. Keep KI-12 open for contact and validation.

## Sprint 05 · Wheel dynamics, traction and weight transfer

**D01 software checkpoint 33df8ae.** [Manual.cmd](RIDE_GUIDE.md#try-wheel-dynamics) selects the new wheel model on Flint Bend. The previous manual model remains available with `Manual.cmd classic`. Test the same controls in both. See the [simulation assumptions](PHYSICS_SPEC.md#wheel-dynamics), [acceptance checks](TEST_PLAN.md#wheel-dynamics) and [results](DEVELOPMENT_LOG.md).

- Close the longitudinal software gate with independent wheel inertia, clutch coupling, brake hold, load transfer, slip, friction limits and zero tire forces without support.
- Run matched 60 mph simulated stops and open-throttle launches, a steering and braking check on low grip, release and recovery, parameter extremes and two complete ride cycles at three rates. Exercise the 39-field tuning panel and classic preset import.
- Keep rider checks open for launch feel, front dive, grip changes, skid cues, helmet motion and frame pacing. Record settings and notes with F2. The model uses estimated loads and a uniform road. No real-bike validation or physical controller is required to repeat the software tests.

**Next.** D02 should replace assisted yaw with a lateral, yaw and roll model behind a comparison mode. Start with a repeatable steering pulse at two speeds, verify symmetry, phase and recovery, then evaluate balance and falls. Keep H01 device bring-up independent. See KI-11 for missing physical evidence.

## Sprint 04 · Manual MT-07 and engine audio

**Software checkpoint 54da64f.** [Manual MT-07](RIDE_GUIDE.md#manual-mt-07) delivers M05–M08 and the engine portion of E02. See the [test plan](TEST_PLAN.md#manual-ride-and-audio) and [results](DEVELOPMENT_LOG.md). Scope includes isolated clutch and braking checks, all six ratios, two manual cycles through the possessed controller, F2 v3 presets, synthesized sound and a live mixer check. Balance and steering remain assisted.

**Ride feedback.** F1 restores normal lighting. The keyboard clutch gauge shows when X pauses release. [Recovery and hold checks](DEVELOPMENT_LOG.md) passed. The subsequent engine and instrument update adds idle variation, stronger cut feedback, a 75 ms digital pull and a blue-violet instrument panel based on the rider's bike. The [audio checks](TEST_PLAN.md#manual-ride-and-audio) now include third-gear engine braking and a local starter, catch, idle and shutdown mix. The manual bike now waits for one tap of I in neutral. The starter and idle are louder, and the limiter retains a quieter pumping note through each cut. Check these levels with the rider. Keep matched sound calibration in v0.4 E02.

**Sprint 04 handoff.** Keep H01 bench bring-up independent. When the first order arrives, test the knob and two switches with F4 before using the manual ride. Keep lever feel, reference-bike measurements, listening judgments and foreground frame pacing open. Start D01 with straight-line wheel inertia, tire forces and load transfer before revisiting lean or balance. Preserve the manual and assisted modes for comparison.

## Sprint 03 · Rider inputs and controller bench

**Software gates passed.** M03 and the [controller bench](RIDE_GUIDE.md#controller-bench) at 5874504, M04 at 4ab5c9e. The director placed the first order. See [measurements](DEVELOPMENT_LOG.md). Next up is an isolated M05 clutch and longitudinal load experiment. Run [H01 bring-up](CONTROLLER_BUILD.md#first-power-up) in parallel once the hardware arrives. A shift event records a request. Manual coupling and gear changes follow in M05 and M06.

- Pass the [mechanical input and preset gates](TEST_PLAN.md#mechanical-simulation). Check 30, 60 and 120 Hz, ordered taps between steps, conflicts, stale or lost input, reset, held controls and deliberate rearm.
- Deliver an isolated bench with five independent simulated axes and four buttons, calibrated readback, live diagnostics, per-device profiles and an opt-in Windows joystick adapter. Verify no motion while editing and no demo drive when leaving.
- Keep physical axis ranges, wiring, latency, hot plug, simultaneous motion, feel and controller-specific integration open until measured. Check the first order with one knob and two switches before buying mechanical parts.

### Follow-up · Flint Bend

[Flint Bend](RIDE_GUIDE.md#flint-bend) at 7f988b8 adds a repeatable road environment alongside the small lot. Gate the loop on [automated laps, station jumps, braking, collision, recovery and rendered checks](TEST_PLAN.md#flint-bend). Manual steering feel, foreground performance and physical validation remain open. Keep M05 next.

## Sprint 02 · Engine in neutral

### Follow-up · Steering feel

**Implemented and tested at 9f53814.** [Measured results](DEVELOPMENT_LOG.md) cover the MT-07 and legacy ride. The rider liked the return to center. Increasing fade range to 35 mph helped, but held turns still felt restricted. [P05](BACKLOG.md#work-carried-from-v01) tracks slower turn-in with full steering input available on hold. M03 still comes next.

Original acceptance criteria. Use the saved 5.0/s as the MT-07 factory response. Keep the old session readable. At full input target a 4.8 m radius at parking speed, progressively smaller bar travel and slower turn-in at 30 and 60 mph, and a smooth release to within 5% of center in 0.25–0.27 s with no overshoot. Check both directions, short taps, reset and loss of input. Require the marked course at 30/60/120 Hz, both tuning formats, and unchanged legacy handling. The physical bar adapter remains future work.

### Follow-up · MT-07 assisted ride

**Implemented and tested at 7db732a.** See the [run log](DEVELOPMENT_LOG.md) and [ride guide](RIDE_GUIDE.md#ride). Next address M03 input validity and edge delivery, followed by remaining M04 compatibility work.

The requested default ride uses the reference torque curve and stock gearing with explicit launch and shift assistance. Pass criteria include all six ratios within 1% when locked, a repeatable standalone acceleration and coast test, a stationary idle with zero creep, independent stops, steering, reset, collision and the marked course at 30, 60 and 120 Hz. Verify a legacy ride, both tuning formats and neutral separately. Inspect helmet and exterior captures for the 2019 silhouette, controls, mph, gear and RPM. Keep device calibration outside the model for the planned full handlebar rig. Manual coupling and validation remain open.

### Original sprint

- **Milestone** — v0.2 mechanical simulation
- **Status** — Completed at d6bdfe4. Follow-up 4067a97 adopts the [2019 US MT-07 reference](MT07_REFERENCE.md). See [measured results](DEVELOPMENT_LOG.md) and [launch instructions](RIDE_GUIDE.md#try-the-engine-in-neutral).
- **Reference** — [v0.1 audit](PROTOTYPE_AUDIT.md) at 0f31990. The playable bike stays available.

### Goal

Given a recorded throttle sequence, show how a running engine gains and loses RPM, responds to load, limits speed and returns to idle. Demonstrate it without moving the motorcycle. This isolates torque and timing errors before clutch, wheel or steering behavior can hide them.

### Work in order

1. **M01 · Repeatable test.** Define a fixed-step input script, model parameters, trace columns and comparison tolerances. Add a development-only runner in the existing module. Verify the comparison catches a changed input and reports the first differing step.
2. **M02 · Engine.** Implement a C++ state update driven by throttle and an external test load. Use the [physics proposal](PHYSICS_SPEC.md#further-v02-validation), bound inputs and reject invalid configuration. Run the constant-torque case before idle and limiter tests.
3. **Observe.** Provide RPM, torque terms and limiter state in a local trace. Expose a minimal development readout for the neutral test. Keep test output isolated from rider presets. No permanent cockpit redesign.
4. **Protect the ride.** Run the [M01/M02 checks](TEST_PLAN.md#mechanical-simulation), existing factory scripts at all three rates and rendered views and tuning checks. Investigate any change against the [audit measurements](DEVELOPMENT_LOG.md). Track startup hitches under KI-01.

### Exit checklist

- [x] M01 trace, intentional mismatch and frame grouping checks pass.
- [x] M02 analytical, idle, loaded, throttle sweep, limiter, recovery and reset cases pass with recorded tolerances.
- [x] M02 follow-up checks both crank peaks and measures response to a roll-on and W. Real neutral response remains open under KI-08.
- [x] Neutral test transmits zero wheel torque. Assisted controls, scoring, camera, presets and mph displays still pass their regression checks.
- [x] Development Editor build, runnable commands, results, limitations and local Git checkpoints are recorded. A reader can reproduce the test without editing code.

**Outside Sprint 02** — wheel coupling, live clutch and shift bindings, gear selection, new saved fields, tire forces, asset upgrades and audio. [M03 and M04](BACKLOG.md) must address loss of control input and preset compatibility before those changes reach the rider. Carry incomplete v0.1 checks in P01–P04. No hardware dependency for the engine test.
