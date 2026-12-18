# Architecture

## Flint County

### Presentation contract

[County profiles](COUNTY_ART.md) are chosen once at startup. County::Enhanced and County::Showcase affect presentation only. FFlintScene carries an explicit surface layer through generation. Its mesh builder batches tiles by XY, finish and shadow flag and instances by finish, tint, shape and collision flag. Negative tile Z is reserved for the shared indexed ground. Disabled finishes fold back into the existing material batches. Road supports, block responses, dynamics and save data have no dependency on scan availability.

[Surface graphs](../Tools/CreateCountyArt.py) use linear vertex tints recovered from the encoded procedural color buffer. Ground UV1 supplies forest and exposed rock weights. The subdivided water mesh uses UV1 for local depth and pier turbulence. Plant UV0 supplies bark or leaf coordinates, UV1 marks triangle edges, and UV2 stores local height in metres and a class for bark, ground cover, sprays or dense crowns. Disable wind displacement beyond 42 m. Generate roadside props once during world setup and reserve their footprints before distributing vegetation. Gravel and rock use a common origin per face, offset by whole repeats from world coordinates to preserve fractional precision in half-float UVs. Their periods of 3.4 m and 4.2 m must match CreateCountyArt.py.

[BikeVisuals](../Source/MotorcycleSimulator/BikeVisuals.cpp) owns the optional rear capture through the pawn. Schedule at most one deferred capture per update with a 50 ms interval or a large change in station. Two tinted panes sample reversed regions of a shared HDR image. Never feed the image or capture time back to the solver.

### Landscape contract

[CountyTerrain.cpp](../Source/MotorcycleSimulator/CountyTerrain.cpp) builds one immutable field from the complete road graph on first use. The road generator must finish before any scenery query. The solver starts with warped ridges, hollows and a low western floodplain. It fixes road elevations below the pavement, gives junctions and lots level support, and excavates a continuous river and reservoir. Opposing minimum and maximum sweeps propagate cut and fill constraints beyond the nearest road. Ten smoothing passes leave every fixed sample in place. The outer watershed uses the same field as the road region.

The grid uses metres in plan. Rows and columns cross tile boundaries without changing vertex order. Samples are 5 m apart near the climbs, 10 m across the western flats in X and up to 80 m at the outer margin. Render sections group up to 48 × 48 cells, use indexed triangles, share the NW–SE diagonal with terrain queries and use global neighbours for smooth normals. UV0 holds world XY in metres. UV1 holds forest cover and rock exposure in the 0–1 range for the ground material. Vertex color supplies current surface tint. The masks are art controls, independent of tire grip.

Use FCounty::Ground for the triangle height under a point and County::Slope for rise per unit run. Pass the sampled height to County::ForestCover. The graph, thresholds and field are deterministic and resident. Ground queries clamp outside the field. CountyRock fits layers against the high side of a cut and reserves footprints before County vegetation placement. Ground, rocks, water and growth are visual only. Keep collision, grade, navigation and tire support on the separate road contract below.

### Roads and navigation

[County.cmd](../County.cmd) uses the Flint Bend level, `-County -ManualRide -WheelRide -BalanceRide` and a process-local render profile. The older routes have independent launchers. FCounty is an immutable graph built once from named junctions and two-way roads in plan metres. Width is shared. Quadratic bends, eased vertical profiles, trimmed mouths and flat polygonal junctions feed all consumers. CountyRoads draws the pavement, boards, stops and crossings. FlintScene builds the corresponding query-only surface for Chaos and separate blocking structures. CountyTerrain, CountyPlaces and ValleyGroves use the same alignments and clearance. All support is resident. No streaming or external map service is required.

UAssistedRide owns CountyPose. Its 120 Hz step queries a 48 m grid around the proposed position with a vertical tolerance, keeps the incoming identity inside the junction and commits a connected exit on a successful sweep. Heading determines direction. AMotorcyclePawn retains a lane recovery pose only outside conflict areas and lots. No lap state is advanced. See [physics](PHYSICS_SPEC.md#county-roads).

FCounty relaxes two-way distances from Valley Store once. The signs and FCountyMap share that table. The atlas projects sampled polylines and records stable road IDs after 25 m of net travel without a reset, discontinuity, junction or lot. Only IDs go to `Saved/County/Visited-v1.txt`. Unattended checks use a per-process automation directory. M parks the simulation and voice at a stop. The controller inhibits rider events while the map is open and requires neutral input on resume. Navigation has no access to steering commands. Automated path following is confined to development verification.

## Flint River Valley

[Valley.cmd](../Valley.cmd) selects the Flint Bend level container with -Valley, -ManualRide, -WheelRide and -BalanceRide. The launch profile requests temporal AA for this process. The named level, practice lot and non-Valley launchers keep their existing settings. FFlintRoute selects one immutable route per process and samples cubic spans in plan view. Interpolated horizontal normals invert the lane offset for station selection, reset, grade following and ordered lap scoring. Distance uses plan metres. The river axis for this route is X = 0. Map projection uses the same bounds and stops.

FlintScene builds a hidden query-only Chaos triangle ribbon across the two lanes and shoulders. Swept barriers remain separate. Valley.cpp supplies the terrain bands, river and ridge backdrop. ValleyRoad supplies the continuous paved ribbon and two bridges. ValleyFarms and FlintHomes place country buildings and reserve their footprints. ValleyGroves populates the remaining verge. FFlintScene::Plant builds one transient static mesh per variant and shares it across instances. Color and two UV channels drive the masked foliage. The permanent project asset M_ValleyLeaves is generated by [CreateValley.py](../Tools/CreateValley.py) using the editor's built-in Python support. It is already tracked. No external packs or map imagery are required.

H changes visibility in the rider controller. F2 and F3, fall, blocked and off-route displays take precedence. The dashboard remains in the cockpit. Bench and tuning inputs keep their own ownership.

## Flint Bend

[FlintBend.cmd](../FlintBend.cmd) selects /Game/Maps/FlintBend using the existing ride launcher, mode, rider, pawn and tuning store. The map contains a PlayerStart and a tagged APracticeLot. The tag selects CreateFlintScene at play time. Keep the map name suffix FlintBend for the pawn's route mode. [CreateFlint.py](../Tools/CreateFlint.py) creates missing assets in a development checkout. The level and M_Flint are tracked, so normal startup needs no Python.

FFlintRoute owns the closed centerline in metres. Sampled Hermite spans, cumulative distances and interpolated normals drive pavement, sectors, respawns and the cached HUD map. FFlintScene builds seeded landscape tiles, instanced structures and a separate collision layer. It converts metres to Unreal centimetres. Avoid adding collision to visual road strips.

The pawn projects its actual pose after assisted movement each frame. R resets at the current route distance. N and Home are local course commands handled outside the simulation. An explicit jump clears completed laps. A nonzero jump requires a fresh start crossing before lap credit. Use the existing neutral input gate after any reset. The development-only lap driver supplies continuous intent after the controller sample. It never moves the bike during the timed lap.

## v0.1 implementation

The game and Editor targets use build settings V8 and Unreal5_9 include order. One runtime module registers FDefaultGameModuleImpl and depends on Core, CoreUObject, Engine, InputCore, EnhancedInput and privately ApplicationCore for device notifications, Slate and SlateCore for runtime UI, Json for presets and the engine's bundled ProceduralMeshComponent for custom bike geometry.

| Owner | Live behavior |
| --- | --- |
| PracticeLot.umap | Default map with one PlayerStart at (-5000, -1200, 96) cm facing +X, one APracticeLot and a level override for APracticeGameMode. The mode selects the controller, HUD and default pawn. Engine restart and possession spawn the single bike. |
| APracticeLot | Builds the pavement, barriers, cones, paint and surroundings from instanced engine meshes during game initialization. Sun and sky are components on the actor. The editor viewport alone does not show the complete course. |
| ARiderController | Installs a local Enhanced Input context. Converts [bindings](../README.md) into FRiderCommands on the game thread. Ramps throttle at 9 units/s. Only the legacy ride ramps steering in the controller at 10 units/s. Brakes respond immediately. Analog mappings use dead zones of 0.05 for triggers and 0.20 for sticks. |
| AMotorcyclePawn | Samples once per frame, handles reset and sends the snapshot to UAssistedRide. Tests ordered forward gate crossings and the stop box with ground-projected pawn center. Updates the camera and UBikeVisuals after motion. |
| UAssistedRide | Sole writer of speed and motion. Integrates bounded fixed steps synchronously. Uses Chaos scene queries for support, sweeps and blocking overlaps. The box is kinematic. See [current assumptions](PHYSICS_SPEC.md). |
| UBikeVisuals and APracticeHUD | Nonblocking, banked standard bike with articulated steering, wheel spin and numeric speed. Overlay shows mph, assist, command bars, route prompts, reset and neutral cues. |
| RideVerification.cpp | Development-only opt-in standalone tests from StartPlay. Controller key events are injected after actor ticks. Measurements use completed pawn state. See [test plan](TEST_PLAN.md). |

### Ride tuning and session review

ARiderController owns one FRideTuning per local possession. It reads factory values from the pawn and controller class templates, including the default ride component. It applies those defaults before restoring a compatible session. Each field has a stable name, page, unit, display conversion, bounds and slider step. Values bind to these actors only for their possession lifetime. The model guards edits with weak actor references. The controller removes the panel and releases the model on unpossess or end play.

F2 adds SRideTuning to the viewport, flushes driving inputs and switches to UI focus. The pawn skips motion and course updates while the panel is open. The display shows the last completed sample. Numeric edits bind immediately and refresh the helmet. Closing restores game focus, clears keys and requires neutral before resuming. Camera roll, look and steering effects depend on the current pose. F3 toggles the extra HUD during riding.

RideUnits defines the display factors. Both speedometers read UAssistedRide::GetDisplaySpeedMph. FRideTuning keeps version 1 keys, bounds and values in preset units. SRideTuning converts fields to US units and sends edits back through SetDisplay. Slider steps and two-decimal input precision apply before conversion to stored values. Opening the panel leaves precision intact.

FTuningStore writes version 1 UTF-8 JSON under the ignored project Saved/Tuning folder. Named files live under Presets. A complete compatible LastSession.json restores on possession and saves again on resume and normal exit. Windows saves use a temporary file and same-directory rename. A named overwrite requires confirmation. Missing, nonfinite, unknown or out-of-range fields reject the entire preset. Invalid existing session data blocks autosave to preserve the original. The [rider guide](../README.md) covers recovery.

For tuning follow-up, read Saved/Tuning/MT07/LastSession.json or the legacy Saved/Tuning/LastSession.json if available. Check SavedUtc, Name, Notes and Changed alongside Defaults and Values. These are local rider preferences. A saved tune replaces the full set of parameters, so use Factory defaults in the panel to try newly compiled defaults. Automated riding tests bypass the rider store. Tuning tests have a unique temporary directory under Saved/Automation/Tuning.

### Rider commands

| Field | Convention |
| --- | --- |
| Throttle, front brake, rear brake | Independent values from 0 released to 1 fully requested. Preserve simultaneous brake input. |
| Steer | -1 left, 0 centered, +1 right. Represents rider intent in assisted mode. |
| Look | Separate yaw and pitch intent. No steering effect. |
| Reset | Rising edge handled once by the session owner. |
| Clutch and switches | Pull ranges from 0 released to 1 fully pulled. Ordered requests for upshift, downshift and starter. Kill latches drive off. A starter press used for rearm is consumed separately. |

Map devices before the simulation boundary. The solver must never poll a key, gamepad ID or hardware driver. On input loss clear continuous commands and pending edges, require a neutral sample before restoring drive and show the device state. Future pedals, bars and levers reuse the contract with calibrated ranges. Do not require a hardware SDK to build the keyboard path.

### Physical controller

The target is a custom rig built around actual motorcycle handlebars. The [first controller bench](CONTROLLER_BUILD.md) proposes a USB joystick, five analog inputs and two shift switches. Keep these input channels independent.

| Physical control | Adapter output |
| --- | --- |
| Steering assembly | Signed measured bar angle or torque with explicit units, center and end stops. Map to assisted intent only in the assist adapter. Preserve the measured signal for future countersteering dynamics. |
| Right twist grip and right front brake lever | Separate 0–1 throttle and front brake. Allow simultaneous readings. |
| Left clutch lever | 0 released through 1 fully pulled. Support continuous travel through the friction zone. |
| Right pedal and left foot shifter | Independent rear brake travel and ordered up/down shift edges. |
| Switchgear | Separate starter, run/stop, signal, horn and lighting events as subsystems become available. |

[FRiderRig](../Source/MotorcycleSimulator/RiderRig.h) separates device configuration, raw readings and the normalized output of each assigned channel. Its demo and the opted-in USB path share this mapping. An unassigned axis retains the existing keyboard or pad mapping. The system Win64 DirectInput 8 adapter opens one foreground, nonexclusive game controller by instance GUID. It seeds switch state on acquisition and groups buffered changes by report sequence. It reads at most 512 buffered entries and keeps at most 64 button transitions per poll. Overflow, lost access or an old switch event requires a fresh scan. An analog timestamp is the time of the successful host poll, so detecting a frozen sensor that still reports successfully requires more evidence.

The stationary [F4 panel](../README.md#controller-bench) owns no drive state. Editing freezes motion, scoring and event delivery. USB polling continues during menus. Closing F4 always requires explicit rearm and never activates the demo source. At load or activation require a matching device. Select the source and load by name on each launch. Profiles in Saved/Controllers use a separate v1 JSON schema and an explicit save with overwrite confirmation. Reject malformed, oversized, future or mismatched data before application. Synthetic tests write only under Saved/Automation.

For each enabled axis clip the raw fraction to the endpoints. Rescale either side of the center independently for steering. Apply inversion, remove the dead zone and rescale the remaining span. Optional smoothing uses a first-order filter with a per-axis time constant of 0–100 ms and resets on a stale gap. Zero bypasses it. Preserve the pre-filter, pre-dead-zone bar angle estimate separately using the entered degrees per side. The preview maps steering intent through its usual assisted handling. D02 consumes that angle directly, bounded by ±35° in the solver. It does not infer hand torque from a potentiometer. Test the centered signal before enabling a device.

Treat [steering response, centering, fade and parking boost](PHYSICS_SPEC.md#mt-07-steering-assist) as provisional aids. D02 bypasses direct yaw control and takes over heading and roll in the balance ride. Keep any useful keyboard smoothing upstream of the dynamics. For H01, replay the same calibrated angle or torque trace with different keyboard settings and require identical steering samples at the dynamics input. Never migrate assist values into hardware calibration or physical model coefficients.

### Timing and reset

A game-thread snapshot carries monotonic sample time, increasing sequence, command validity, levels and reset. FRiderBuffer rejects stale samples and pending events older than 100 ms, invalid levels, future or reversed time and repeated sequence numbers. It queues up to 16 ordered rising edges. Frames with no step retain them. The first eligible fixed step drains them once and updates cumulative counters. Additional steps reuse levels only. Simultaneous opposite shifts are discarded. For overlapping presses the first wins and the conflicting second is counted and suppressed. Kill clears pending requests and blocks torque immediately. Clutch and shift requests remain diagnostic on assisted rides.

After focus or input loss, overflow, kill or F4 exit, release controls, press starter deliberately and release it. Normal startup, reset and F2 use a release gate. Neither reset nor a menu can undo an existing lockout. Invalid samples block propulsion and coupled engine drag. Fresh independent brake levels remain available during lockout. Focus is bypassed for unattended and headless runs. Reconnection and real timing still require a device.

Reset reuses the possessed actor. It returns the box to the captured BeginPlay pose and clears speed, lean, substep remainder, pending commands, head movement, gate progress and score. Wheel spin follows integrated axle angles in D01 and swept travel elsewhere. The dropped-frame counter is session-wide. No async simulation or secondary movement component writes motion.

Helmet defaults are -32 cm forward offset, 145 cm height, -13° pitch, 90° horizontal field of view and 35% roll coupling. Look reaches ±65° yaw and ±20° pitch relative to center. Tune the pawn and simulation component defaults in a subclass. The player camera follows a point above the leaning frame with reduced roll.

## Sprint 02 · Neutral engine

[EngineModel.h](../Source/MotorcycleSimulator/EngineModel.h) and EngineModel.cpp hold the shaft parameters, state and update. FEngineModel owns angular speed and limiter state. Step accepts throttle and signed external load at 120 Hz. Read returns the completed sample. The model has no actor, file, device or wheel dependency. FEngineParameters::FullThrottleNm returns net crank torque for the [MT-07 reference](MT07_REFERENCE.md). FEngineModel::Step accounts for drag, idle, throttle and limiter once. Downstream coupling should supply signed load without deducting internal drag again. The verification trace identifies the reference defaults separately from assisted rider presets.

In a standalone development game, `-EngineBench` or `-EngineTest` selects FNeutralBench at BeginPlay. ARiderController bypasses the tuning store. The pawn samples the normal adapter and sends throttle and a rear-brake-derived test load only to the bench. It skips assisted movement and scoring. Lost focus produces zero input and normal neutral gating. R resets both the bench and the stationary pawn. EngineBenchHUD.cpp draws the sample and the bench clock's dropped-step count since reset. The ordinary ride uses its own motion clock. In the MT-07 preview it evaluates the same engine map at road-derived RPM. No free-running second shaft writes to the ride.

EngineVerification.cpp records the test script once, replays commands in different frame groupings and exports the bounded reference trace after simulation. A separate standalone check injects keys, reads completed samples, checks stationary pose and captures the panel. Scripted inputs have no device timing jitter. Their repeatability does not imply identical device samples across frame rates.

## Manual drivetrain and audio

[Manual.cmd](../Manual.cmd) passes -ManualRide -WheelRide -BalanceRide by default, omits -BalanceRide for wheels and passes -ManualRide alone for classic with Flint Bend or the lot. Manual operation is opt-in at process start. Legacy and the neutral bench take precedence over manual drive. The control, tuning and simulation layers share no device bindings. T supplies a light throttle and X holds digital release in ARiderController. C and the pad shoulder request a full pull. The digital lever takes 75 ms from released to fully pulled. Both directions use frame time with a 1/15 s maximum advance per frame. A partial pull reverses from its current position. A shift must meet the pull threshold when consumed. There is no queued retry. FRiderRig replaces assigned channels with calibrated levels. Invalid frames inhibit coupling even when no fixed step runs. A fresh full pull clears the in-gear inhibition.

[ManualDrive.cpp](../Source/MotorcycleSimulator/ManualDrive.cpp) owns crank speed, clutch, stall and gearbox state. It uses FEngineParameters and MT07Reference.h alongside the other modes. Only the selected integrator supplies speed to UAssistedRide. Motion still uses the shared kinematic sweep, contact stops, helmet and selected steering model. The manual ride initializes with ResetOff() in neutral. One starter edge after controls clear cranks the engine. The separate bStalled flag distinguishes a stall from a parked or killed engine. R, course jumps and blocked drive use Recover() to restore neutral. A running or stalled bike returns to idle, a parked or killed bike stays off and a pending crank is cancelled. Isolated warm tests use Reset(). Classic manual F2 uses v3 model `mt07-us-2019-manual` and the separate Saved/Tuning/Manual directory. The Sprint 05 comparison uses v4 model `mt07-us-2019-wheels` and Saved/Tuning/Wheels. Explicit import reads a complete v3 setup, adds eight factory wheel fields and validates before applying. It never writes to the v3 source. Test launches use isolated automation folders.

[WheelDynamics.h](../Source/MotorcycleSimulator/WheelDynamics.h) separates support and steering inputs, bounded settings and step results. FManualDrive owns crank and wheel state, UAssistedRide owns body speed and pose. The wheel path uses two Chaos visibility queries per fixed step and a [custom tire solve](PHYSICS_SPEC.md#wheel-dynamics) with no extra Chaos friction. Reset, course jumps, contact recovery and off-road stops clear both wheel states. F2 freezes the last step, and reconnection rules still inhibit clutch torque. A spinning rear can transfer stored momentum to the chassis while the clutch is open.

### Dynamic steering

[FRiderBalance](../Source/MotorcycleSimulator/RiderBalance.cpp) belongs to FManualDrive. After the wheel solve it owns bar angle and rate, lateral speed, yaw rate, roll angle and rate, and the fall latch. Each patch gets only its remaining lateral budget. [UAssistedRide](../Source/MotorcycleSimulator/AssistedRide.cpp) sweeps the forward and transverse velocity at the midpoint heading and displays the completed roll. The helmet, fork, HUD and recorder read the same state. The upright box remains the collision proxy. No second steering filter or visual lean interpolation runs on this path.

Keyboard and pad supply signed turn intent. Invalid or gated commands clear intent even on a zero-step frame. Existing motion continues with the selected assistance. Calibrated angle bypasses keyboard response, centering and bar torque control. Physical angle delivery is untested. A fall clears shaft and wheel drive, freezes the last roll and prevents restart. Reset or reposition clears the latch, leaves the engine off and retains settings. Collision and course boundary recovery remain separate.

F2 balance profiles use version 5, model `mt07-us-2019-balance` and `Saved/Tuning/Balance`. Explicit import validates all 39 Sprint 05 fields, discards nine legacy handling and display settings and adds the eight factory handling values. The resulting 38-field shape and original complete v5 profiles gain the three digital brake defaults in memory. Partial and mixed shapes are rejected before changing a live setting. New saves contain 41 settings. Original v4 files remain separate.

### Brake commands and review

[ARiderController](../Source/MotorcycleSimulator/RiderController.cpp) samples Space separately from the analog trigger. In the balance ride only, accepted digital brake commands ramp independently once per controller frame using at most 8/120 s. Shift reduces the target of held keyboard brakes. The rear gamepad button retains a full target. The larger of the digital front pressure and the dead-zone-adjusted trigger wins. A mapped USB brake replaces its channel and clears that ramp. Reset, menu gating and stale input discard stored pressure. Fresh braking remains available immediately during a drive lockout. No device-specific code enters the tire model.

UAssistedRide samples completed brake commands and roll every fourth 120 Hz step in a fixed 121-sample ring. Reset clears it, a menu freezes it and a fall or collision stops collection. F3 reads the last four seconds even when enabled after the maneuver. The graph uses absolute roll and normalized commands. The independent tire panel reports grip use and lock.

UBikeVisuals drives the fork, swingarm and wheel phase from the completed wheel state. Pitch comes from the difference in compression across 1.40 m, limited to ±4.5°, and vertical displacement from negative mean compression, limited to ±4 cm. The helmet follows 42% of pitch and 65% of seat displacement. Tires are drawn on the flat plane and the collision box stays upright. F3 reports both ends. Speed and trip use chassis travel. The engine voice still follows crank and signed clutch load.

[EngineVoice.cpp](../Source/MotorcycleSimulator/EngineVoice.cpp) uses the engine's AudioExtensions dependency. Each MT-07 pawn owns a nonspatial procedural source. Completed RPM, throttle, signed crank load, engine phase and gain plus the cut flag and five low bits of the cut counter publish together in one atomic word. The mixer thread runs its own pulse generator and resonators without polling the pawn. The pilot sound also runs on the neutral bench and automatic MT-07, with estimated load in assisted mode. Menus fade it out. Destruction stops the player. The legacy ride remains silent.

[EngineRecording.cpp](../Source/MotorcycleSimulator/EngineRecording.cpp) reads the optional private `Saved/EngineAudio/MT07-v1.wav` once per voice on the game thread. Missing or incompatible headers use synthesis. To recreate the file from this specific take, run `python Tools/PrepareEngineAudio.py <soundtrack.wav>` on the complete 48 kHz PCM16 soundtrack starting at time zero. The [script](../Tools/PrepareEngineAudio.py) selects the first channel, shortens the starter to match existing crank timing, aligns the idle loop and writes four seconds of mono PCM without overwriting an existing file. Keep originals and extracts local.

The mixer switches on the completed manual shaft state. A successful crank starts the catch layer, which fades into idle over the first 0.68 s and yields to throttle. A cancelled crank skips the catch. Resuming a running engine skips the catch. A fresh manual ride remains silent until cranking. Only a running-to-killed transition uses the 0.5 s recorded stop. A stall has a separate 0.16 s synthetic tail. The 2.5 s idle loop advances at RPM divided by an estimated 1,728 RPM (clamped to 0.4–1.4×). Its gain peaks at 0.89 near idle and fades out by 2,200 RPM or 25% throttle. Both voices raise the starter by 2.4 dB and the settled idle by 2.0 dB before output limiting. The idle gain follows the same RPM and throttle window. All higher-speed sound remains procedural.

The 270°/450° clock keeps turning during a cut. A changed count near redline preserves a short interruption even if a frame misses the flag. Suppress firing for at least 32 ms or while cut is asserted. Missed events coalesce. Each skipped firing retains a quieter pumping stroke at the same crank angle with less flow noise and much less resonator excitation. Briefly emphasize the next firing. This audio layer never contributes shaft torque. Output combines six resonators, pulse-shaped flow noise, throttle attack and lift, a crank-synchronous mechanical layer, sub-bass filtering and soft saturation before volume. This is a listening model. It cannot reconstruct sample-accurate combustion timing from game frames.

Each firing also starts a smooth pressure pulse whose duration is measured in crank angle. The two durations occupy 0.345 and 0.465 of a two-turn cycle, each shorter than the gap before the other cylinder fires. Both end with zero slope. The same pulse strength excites the pipe modes. Their contribution fades with rising RPM as the moving harmonics gain weight. Negative clutch torque supplies an overrun level, scaled to full strength at 17 N·m, faded by throttle opening and a 1,500–9,500 RPM ramp. The manual ride therefore keeps upper harmonics while the wheel drives the crank. With the lever in, crank speed still shapes the sound. The neutral bench and assisted ride lack this signed coupling signal. The audio model cannot apply torque.

[BikeVisuals](../Source/MotorcycleSimulator/BikeVisuals.cpp) builds the angular instrument housing and a procedural LCD attached to the steering. A fixed set of quads displays digits and 48 tach segments, each worth 250 RPM. Inputs come from the same completed state as the HUD. The trip counts absolute swept distance per pawn in tenths of miles, wrapping after 999.9. Reset and station jumps do not add distance. The two lamp signals mean neutral and zero engine speed. The blue-violet screen uses a local 12-hour clock polled once a second. Full fuel segments are printed decoration. Fuel consumption and faults remain unmodeled.

[ManualVerification.cpp](../Source/MotorcycleSimulator/ManualVerification.cpp) installs a development-only recorder with 7,200 preallocated rows. It captures completed steps and consumed edges after contact, fails on overflow, and exports CSV after the scenario. The real-time and fixed-rate runs use simulated inputs through the possessed controller.

## Assisted MT-07 preview

UAssistedRide selects the default FMT07Drive or the original scalar integrator via `-LegacyRide` at construction. Both return only one speed for the common sweep, steering, visual lean and collision path. Blocking or missing support resets the derived gear and RPM. The shift and launch helpers are provisional, with no stored clutch energy, stall or manual input. The neutral bench remains separate. V selects three exterior cameras on the same pawn and returns to the helmet. R restores the helmet.

FRiderCommands carries normalized MT-07 steering intent and bSteeringValid. FAssistedSteering inside UAssistedRide filters once per motion step. Its applied travel drives heading, visual bars and F3. A normal release eases to zero. Invalid samples from focus loss, flushing, neutral gating or absent control clear steering state before the next motion step. F2 freezes the pose until resume. This flag covers steering only. Command-wide validity and switch delivery are handled by FRiderBuffer. Keep the speed curve outside any future physical bar calibration.

The assisted MT-07 uses version 2 JSON with Model `mt07-us-2019` and its own Saved/Tuning/MT07 directory. The original version 1 files remain under Saved/Tuning. Check the active model's LastSession.json for rider feedback. Each schema rejects the other before applying values. For a complete early 22-field MT-07 snapshot, add the three missing steering options from factory defaults in memory, validate all 25 fields, then apply. Partial additions fail. Named files change only on explicit save. This avoids importing legacy speed and acceleration as mechanical parameters. Repossession has regression coverage. Cross-model imports remain disabled.

## Mechanical integration rules

The [audit](PROTOTYPE_AUDIT.md) identifies which pieces to keep. Build on the isolated model in the existing module until a concrete dependency warrants a split.

1. **Input adapter.** Use the [rider command contract](#rider-commands). In manual mode consume switch events at the fixed-step boundary before clutch and gear calculations. Treat invalid input as drive inhibition independently of lever position.
2. **Clock and model.** Start with step-indexed inputs in a C++ test independent of actors, input devices and rendering. Pass explicit state, configuration, input and step duration. The engine owns shaft speed. The clutch and transmission compute coupling torque and ratios. The longitudinal model owns road speed. Keep all torque calculations in one step with equal and opposite reactions at the appropriate shaft.
3. **Motion.** An isolated engine test has no connection to the pawn. When integrating, choose the assisted or mechanical speed calculation at reset. Only the selected path supplies motion to the existing flat-lot sweep. Feed blocking results back to the selected model before the next step. Never sum the assisted acceleration with a drivetrain output. If v0.3 transfers motion to a dynamic Chaos body, retire the kinematic writer for that mode.
4. **Readback.** Publish completed state with step number, simulated time, commands, mode, assist flags, model version and contact events. Use it for instruments, audio, camera, traces and evaluation. Bound the trace buffer and report lost records. Keep file I/O outside the simulation step.
5. **Profiles.** Keep the v1 assisted loader and original rider files. Introduce versioned model settings before saving mechanics values. Preserve compatible camera and input settings. Never interpret an assisted acceleration or speed cap as an engine parameter. Validate the full candidate before applying it. Apply structural changes at reset and record the active model and configuration in the trace.

For v0.6, use one course definition for paint, gate planes and scoring regions. Evaluate direction and interpolated crossings from completed movement. Accumulate stop time from simulated steps and preserve event history across each attempt. Reset starts a fresh attempt.
