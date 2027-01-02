# Test plan

See [After Dark](AFTER_DARK.md) for the E06 settings matrix, natural-speed soak, audio review and E08 matched beams. Use both fixed and cycling light, both atlas views, the 90-second parked comparison and the one-hour packaged run for the overnight pass.

## The rider experience

Follow the [2.0 comparison protocol](RIDER_EXPERIENCE_2.md). Require matched physics fields at 30/60/120 Hz, delayed tuck, no low-speed tuck, retained manual controls, graceful recovery and no secondary impacts. Measure post-contact displacement, pitch, latency and residual separately. Audition real isolated and combined mixes, check mute, preview, transitions, clipping and compare posture at fixed speed. Check peripheral masks in motion and time alternating passes.

Use [the local A/B procedure](RIDER_MOTION.md) and [crash measurement protocol](CRASH_PHYSICS_REVIEW.md). Require identical paired gameplay fields, no idle motion, smooth resume, a bounded speed response, contact-specific motor output and a HUD-hidden visual review. Check the actual controller separately.

## Flint River Motor Works

Run [the yard checks](MOTOR_WORKS.md#verification) and Full sequentially. Require supported clear decks, correct independent tire materials, 5% slope, stationary brake holds, both entries, exit, unassisted path clearance in the open bay, both circle directions, asphalt return, grass excursion, local crash recovery, held-trigger gating at all five automated poses and an unchanged public start. Check the same nine pause rows in order on public roads and in the yard. Focus starts on Resume Ride. Two D-pad steps down must reach Return to Start via Recover Motorcycle. Cancel with B, verify recovery to the apron, then confirm Return to Start by keyboard. Inspect the helmet and overhead views, both pins at overview zoom, the postcard, minimap and blocked travel. Repeat in the package. Check the actual analog rig separately when available.

## Flint County sound · Sprint 23 follow-up

1. Use [the audio checklist](FLINT_AUDIO.md). Run the portable score and cue tests with assertions. Check wrap at 192 seconds, rapid reversals, the 620 Hz transition, exact silence, restart and unfiltered recovery. Cover 44.1 and 48 kHz with 30, 60 and 120 Hz updates. Check cue pool saturation and the separate unmodified hard pause path.
2. Run `VerifyManual.ps1 -Rate 60` and again with `-AudioV2 -CompareSession <private-copy>`. Use a fresh private copy of the selected bank for comparisons. Require matching ignition, nonzero recorded contribution, exact recovered samples and no clipping. Run `VerifyExperience.ps1 -HD` with and without `-AudioV2Session <id>`. Verify every level to zero and back, separate control reset, both menu layouts, legacy v1 migration and reload.
3. Run `VerifyAtlas.ps1 -HD` and separately with `-Travel`. Require a single event for an accepted change, no repeat from motion, unchanged choice or a held key, and the correct reject, retry and post-reset arrival. Use `VerifyLive.ps1` for crash, recovery and the constant wind regression. Run `VerifyRegression.ps1 -Tier Full`. Serialize all Unreal work.
4. Run `PackageDemo.ps1 -Verify`, repeat the HD Experience and Atlas checks with `-Windows`, then run the relevant [sound captures](FLINT_AUDIO.md#private-listening-verification). Check the main submix before changing gain. Verify stereo, phase markers, frozen step counts, silent master tail, peak below full scale and audible layers. Use the Before pass for engine comparisons. Listen to the original and a fixed-gain loudness-matched pair. Distinguish game captures from portable fixtures. Check the empty profile without any bank, recording, score or river.
5. Repeat `SetupLocalRide.ps1 -Verify` without specifying the bank. Confirm the selected V2 layers and local hashes. Launch the unmuted personal shortcut. Listen for clicks and overbearing noise during braking, shoulder crossings, slides, rapid menu changes, device loss and a long pause. Try a physical pad, Alt-Tab and the real playback device. Confirm the title can be revisited without overlapping music.
6. Test the Environment mix screen with both voice layouts. Check arrows, D-pad, clicks, wheel, preview, 5% steps, endpoints, cancel, isolated reset, focus loss and restart. Run `CaptureFlintSound.ps1 -Pass Mix` in Editor and with `-Windows`. Check audible 100% and 200% output and settled silence for every row at zero. Require frozen simulation steps, score return on stop and silence after direct resume with the world sources muted. Repeat the packaged Ride, Max and Fallback passes and inspect the captured output for clipping, clicks and leakage.
7. Use `CaptureFlintSound.ps1 -Pass Slide` in the Editor and packaged game. Require supported motion on asphalt, audible sustained contact after the first 500 ms, a sleeping bike and silence before the fall and at rest. Compare matched captures for rain-like bursts and ringing. Verify the Impacts and scrapes preview in Mix and check the 60 Hz live crash trace against its reference.

## Live crashes · Sprint 23

For R03b, run `VerifyRider.ps1 -Crash` and the [crash comparison procedure](CRASH_R03B.md). Require every deep terminal pose within 1 mm for 61 samples, continuous wet motion before rest, one splash, no starter bypass, no powered torque while down and no extra crash cue on the clean return. Test the body, ignition and sound observers separately before comparing their integrated, rendered output.

For cockpit regression run the [Hurricane Creek capture](DEVELOPMENT_LOG.md#2026-12-19--sprint-23-follow-up--cockpit-trails-and-wind) with -LiveCockpit, -LiveShots and an active mixer. Compare the moving mirrors, stalks, display, levers and tank against the stationary reference. The title and settled ride must have zero active wind loops. Listen separately for menu cues, ignition and engine playback on the personal profile.

After building Development Editor, run `Tools\VerifyLive.ps1 -Shots`. For the standalone use `Tools\VerifyLive.ps1 -Windows .\Packaged\<stamp>\Windows -Rate 60 -Shots`. Use one Unreal process at a time. Each invocation creates isolated user directories under `Saved/Automation/QA23`. Preserve local screenshots and QA logs outside Git.

The game replays matched approaches on Winchester Pike at 30, 60 and 120 fixed game frames/s, using a 30 Hz steering controller and the real 120 Hz pawn. The initial speed, tip, airborne heave and bank setup are fixture inputs. It checks three seconds of two-wheel grass travel, deliberate return, grip loss, a moving slide and ten seconds of supported rest. Then it exercises standing and moving tips, pause, held RT and Y recovery, barrier angles, separation and landing, four bridge crossings, a mountain bank, water, held R, emergency kill, map travel, disconnect, reconnect, orbit, world bounds and acquisition of a different road. Compare equal step numbers and allow 0.02 m per coordinate or supported distance and 0.02 m/s peak impact for floating-point and contact iteration differences. These cadences do not measure wall performance. Run the Full regression profile separately.

Inspect the helmet-to-follow transition, horizon, bike clearance, mapped hint and recovery on the local display. Try the two routes in the [current sprint](CURRENT_SPRINT.md) and repeat with a physical controller. Synthetic disconnect and axis injection cannot certify USB device behavior.

Use [VerifyRegression](REGRESSION.md) for tier selection and per-run JSON. The [engineering review](ENGINEERING_REVIEW.md) fixes the time and equivalence criteria. Run the [Development demo](WINDOWS_DEMO.md) independently, then record physical controller checks using the [H01 checklist](HARDWARE_COMMISSIONING.md). Keep historical results tied to their revisions.

## Flint County

Run the [Sprint 22.1 quality probes](COUNTY_ATLAS.md#quality-probes) on changes to atlas demand or session lifetime. VerifyAtlas now includes release checks through Back, Pause, remaps, focus flush, reconnect, and held controls through travel. Scripted axis holds isolate live controller samples until release. Check the gesture log for pan distance, zoom and conflicting samples. Require a blocked UI departure to preserve pose and engine state, clear pan and zoom, visibly reject, and allow a later valid trip. Require both release orders for both Back combinations. Run `Tools/VerifyAtlas.ps1 -Travel` for fresh and seeded profiles. Expect zero new visit files and identical bytes and timestamps on existing files.

Use the [atlas and travel protocol](COUNTY_ATLAS.md) for overlay registration, six protected arrivals and legacy file isolation. Check the diagram and store directions are absent from the map, signs and HUD.

### Player session and lights

Run `Tools/VerifyRegression.ps1 -Only Input,Experience -Build` in PowerShell. Inspect the fresh Ride21 captures under Saved/Screenshots/WindowsEditor and measure a second resolution from the package using [VerifyExperience](../Tools/VerifyExperience.ps1). Keep fixture saves separate. Record package version, duration, adapter, screen size, failures and retries.

- Require actual startup, a fresh input after readiness, no movement or starter leak and correct light defaults. Inject held A, axis motion, clicks and both trigger forms. Verify separate Back presses, presses with X or B, release in either order and no extra camera, shift or map action. Check combined analog input, both weight directions, camera return and cancellation of indicators.
- Exercise all nine pause actions, pointer where available, stick hysteresis, repeat, binding cancellation, confirmed swap, restore and fresh-process readback. Confirm neutralization and clutch reacquisition, frozen pose, speed, RPM, shift countdown and executed count. Send K to F2 and Back + B to F5 through Slate. Test the disconnect handler, held reconnect throttle, keyboard fallback and separate rearm. Require two recoveries and one confirmed home action. Return to title, enter another session and confirm orderly exit.
- Run `Tools/VerifyPolish.ps1` at 1920×1080, then `-Width 1280 -Height 720` and `-Width 2560 -Height 1080`. Use `-Fallback` to suppress live mirrors and TSR. The isolated test checks the two registries by key, uses simulated gamepad and keyboard events, reopens both engineering panels, exercises session and preset round trips and requires 33 rendered frames at the requested size. Inspect the images, including simultaneous warnings and the keyboard. The warning cases replay display events over real rendered roads. Repeat against a staged Development build using `-Windows <Windows directory>`.
- Require matching low/high camera transforms at sun 0.20 and sky 0.025. Inspect the near pool, distant reach, blue lamp, both indicators, lens and separate brake responses. Probe attached components at 16° steering, −27° roll and 8° pitch. Compare three rotating cycles with zero, one and two spots in daylight, each with 0.35 s settling and at least 1.25 s of wall time. Report total milliseconds divided by frames for each mode. This measures the game loop and rendering together.
- Finish the [controller playtest](WINDOWS_DEMO.md#controller-playtest) on the actual system. Check focus loss with menus open and the trigger held. Test the emergency stop over focused F2 and F5 widgets. Check all four views on a hill at both beam settings. Listen for clicks, mix levels and the private recording. Report hardware behavior separately from injected commands.

### Headlight projection

Run [VerifyHeadlights](../Tools/VerifyHeadlights.ps1) after building Development Editor. Add `-Windows <archive>\Windows` to verify a Development package instead. Both use the 1080p DX12 Showcase helmet and isolated test data. Inspect the 18 Beam images under Saved/Screenshots/WindowsEditor or Saved/Automation/Standalone21/Saved/Screenshots/Windows. Off disables projection only. Hold the camera and bike still, slow environmental drift and check unchanged exposure bias within each triplet. Day uses AB 134 m, Shade uses DE 355 m, Golden and reduced light use AB 94 m. Dark is the center case for ±35° displayed lock. Check BeamDrive and BeamBrake separately during a keyboard launch, turn and stop input. These motion captures have different poses.

[MeasureHeadlights](../Tools/MeasureHeadlights.ps1) reports display luma differences on a 0–255 scale. The helmet center strip covers x 47.8–52.2%, split into far, middle and near at y 31.4, 36, 47 and 54%. Use the same renderer and crop when comparing changes. Inspect low minus off for daylight changes within 8 middle and 7 near, shade and golden middle at least 6, reduced-light middle at least 15 and greater than near. High minus low must add at least 12 far and stay within 5 near. Check both weighted horizontal centroids below 35% at left lock and above 65% at right. Different materials and clipping at the viewport edges affect centroids. These are visual regression bounds, not lux or beam certification.

Use `Tools/VerifyCounty.ps1 -Graphics -Quality Showcase`, then repeat with `-NoTSR -ReloadGraphics` for F5 step, apply, reopen, defaults, cancel and readback. Run Experience for matched timing, controls and exterior lighting.

### Sprint 19 gravity, pitch and traction

- Run `Tools/VerifyCounty.ps1 -Rate 60 -Quality Showcase -GoldenHour -Soak`. Repeat the normal Performance run at 30, 60 and 120 Hz. Require Dynamics19 checks and both Steering19 pressure cases. The inherited Road18 suite isolates the earlier solver. Repeat with `-Road18` for an actual comparison ride.
- On level ground check static moment and force balance. On ±8% grades roll from rest in both directions in neutral and first with clutch open. Stop and re-release each brake alone. Check a clutch catch through zero, input loss while backing, stationary rearm, fall latch in both pitch directions and recovery. Verify signed movement in world space on Hurricane Creek.
- Compare a centered 25 mph first-gear roll-on with matched shafts and a 30 mph second-gear release over 80 ms from 8,000 rpm. Settle at prescribed speed with the clutch open for one second before initializing shaft speed. Apply full throttle for two seconds. On dry pavement require under 10% peak slip and no spin flag or lift for the roll-on. Require over 40 mm front lift, below 60% peak slip and transient spin for the rapid release. At 66% grip require sustained spin without lift for both. Check combined force bounds, acceleration and recontact.
- Initialize the model in second at 30 mph, 9,900 rpm, open clutch and full throttle. Settle at prescribed speed for one second. Compare 1.20 s, 80 ms and instant releases on dry and reduced grip. Require lift during rapid dry releases, no measurable gap at 66% grip, more lift with rearward posture and zero unsupported force. Remove drive at 150 mm lift or two seconds, check return. Compare 45 mph braking with a separate front-only stress case using 10 m/s² demand, 0.70 m CG, 1.30 grip and forward posture. Release above 50 mm rear separation. Check recontact.
- On the live controller check U, J, X pause, Z acceleration and normal release. Ride from rest on Winchester Pike, shift to second, release rapidly at 29–30.05 mph above 9,750 rpm, remove power on lift above 120 mm or after 1.65 s and require front recontact. Use `Tools/VerifyCounty.ps1 -PitchView -Rate 60 -Quality Showcase -GoldenHour` for an offscreen helmet capture. Inspect F3 and both lift and spin warnings. Use the tuning run below to verify menu pause and resume.

### Sprint 18 road response

- Run `Tools/VerifyCounty.ps1 -Rate 60 -Quality Showcase -GoldenHour -Soak`. Check CountyContact station, direction, junction, material, grade and repeatability assertions. Require dry, gravel and turf 45 mph stop distances in increasing order. Require finite passive forces, separated contacts with no force, first-wheel bump response, crest unloading, compression, settling, slide recovery and reset. Use separate high-grip/high-CG stress cases for each lift. Release drive or brake after 18 mm separation. Require recontact before the artificial lift cap. Stop downhill on each brake alone and restart after an uphill stall. Check the actual pawn’s hill launches, turns, parking and tour.
- Sweep the lane profiles in both directions at a prescribed 60 mph. Require continuous support, no travel cap and positive load below twice static weight. This isolates vertical response from steering.
- Check Steering18 for left/right pulses at 5, 30 and 60 mph, release, analog angles and contact loss. In a held 72% steering request, ramp one brake to 45%, hold, taper and repeat for the other. Require speed loss above 0.8 m/s, positive bar angle, over 16° lean and at least 20° heading change across each 1.5 s interval. Repeat classic behavior using `Tools/VerifyManual.ps1 -BalanceRide -Rate 60` and `Tools/VerifyCounty.ps1 -ClassicDynamics -Rate 60`.
- For F2 on County run `Tools/VerifyRide.ps1 -Rate 30 -Tuning -ManualRide -WheelRide -BalanceRide -CountyRoad`. Verify Road tab controls, in-motion pause, settings and lane recovery. Inspect TuningRoad and CountyRoadTelemetry from the rendered tuning test and the short profile respectively. Use the same fixed setup on both County launchers for rider review. Record assist settings and hardware before interpreting feel.

### County rendering and navigation

- For [graphics profiles](COUNTY_ART.md) use `-Quality High` (default), `-Quality Performance` or `-Quality Showcase`. Check the matching profile log and loaded finishes. Reject shader errors, missing art, gray fallback surfaces, blank mirrors or obscured signage. Start each profile separately. Keep the same controls and current-road highlight.
- Run `-Views -Quality Showcase` and repeat with `-GoldenHour`. Expect 25 new images per run. Inspect the atlas, 15 road stations, five approaches and four side views at the trading post, Milltown, the river and the lake. Look for ground clipping, unreadable text, missing reflections, rider geometry or obstructions. Verify both panes exceed 20 green levels per road with a range over 40 on at least eight stations per side. Inspect NC and NJ for visible pavement markings through the shade. Compare the scenes against known forward and rear landmarks to assess orientation and freshness. Check the tank, switchgear, instruments and foliage through full sun and deep shade.
- Inspect the High terrain sweep on all roads, especially exposed ridges, shaded cuts, field approaches, reservoir edges and the underside of the forest canopy. Time High with `-Profile` and compare Showcase with `-Short`. The short run is a diagnostic only. In particular, inspect the near gravel at NJ heading 1 and the South Mountain rock cut. Watch for bands stretched across a full polygon.
- Compare the same Showcase stations from the previous milestone and the current run. Check the cockpit at AB in sun and NC in shade, CJ for guardrail continuity and worn paint, NJ for canopy depth, KL for shoreline cover, WH for buildings and SJ for limestone. Verify the panorama, root shade, fine leaves and rear camera log entries in rendered Showcase. Confirm the Performance run skips enhanced art. Check moving shadows, leaf shimmer, mirror latency and readability on the intended display before claiming a presentation sign-off.

Build the Win64 Development Editor. Run [VerifyCounty.ps1](../Tools/VerifyCounty.ps1) serially. Require a current log, a possessed manual balance bike on Flint Bend with the County flag, a clean exit and an explicit pass.

- Sprint 12 checks every terrain triangle for finite geometry and a gradient under 0.95. Check the submitted shared border positions, normals, colors and UVs for exact agreement. Require terrain queries at the tested triangle centers to agree within 0.000001 m. Probe every segment at both ends and halfway across seven offsets, sample junction fans and each apron, and require nominal road elevation to exceed the field by more than 0.045 m. Limit the gap to 0.32 m outside the river corridor. Confirm all four crossings have a bed over 2 m below water. These bounds apply to the fictional landscape and nominal pavement plane.
- With the Win64 Development Editor build, run `Tools/VerifyCounty.ps1 -Graphics -Quality Showcase` then repeat with `-NoTSR -ReloadGraphics`. Require fresh before/menu/after captures, a nonzero benchmark, F5 and Slate key events, a day/low-sun change in place, saved JSON readback, defaults, cancel and stable possession, transform and reset count. The second process must load the isolated automation profile and fall back to TAA when TSR is suppressed. Review the rear view after resuming. Check mouse, controller, real device changes and focus return separately.
- Run `Tools/VerifyCounty.ps1 -DistanceViews -Quality Showcase` with and without `-GoldenHour`. Require 19 fresh 1920 × 1080 helmet frames per run and evidence of the outer stands, upland trees and field margins. Compare CJ at 128, 98 and 73 m before Fire Tower. Check each destination, arrow and distance, including the 0.08 mi approach with no HUD. On NJ check the ridge against the low sun for vertical bands or clipped sky. On WG, FG and GH inspect pasture and branching silhouettes. On SF look across the fields and check the wooded margins. In live riding, check how trees and grass enter the scene on long straight approaches. A settled camera cannot test visible popping in motion.
- Use `-TerrainViews` separately for five headings at 72° intervals at one station on each of 24 roads, including the Fire Tower apron, Cedar Hollow, Hurricane Creek, Skyline Drive, Mill Bridge and the reservoir. Require a supported stationary motorcycle and the active helmet at each site, verified orientation, at least 85° horizontal field of view and 120 unique fresh 1600 × 900 images. Inspect the images locally for folds, holes, hard tile edges, floating scenery and obstructed sightlines. This mode holds the bike still after settling. It does not test transitions at speed.

- Use `-Rate 30`, `-Rate 60` and `-Rate 120`. Check connectivity with each link removed, both lanes of each road, six aprons, four crossings, stacked-road rejection, navigation and every legal through movement. Require support within 1 cm at joins and 1° slope agreement. Exercise M, verify G does nothing, check a held W on resume, all 24 N stations, Home, reverse R, a stall and restart in East Fork and R back to the approach. Then feed continuous commands to the possessed bike's movement component for each non-U-turn pair. Require the expected exit, both contacts, no crash and all 24 unique edges traversed. Require an actual U-turn in each parking apron with reversed direction on the map. Launch along the Hurricane Creek grade both ways, pull the clutch, apply both brakes and require zero final speed with the engine still running.
- Add `-Soak` at 60 Hz for an accelerated tour of all 48 directed links in one attempt. Require over 99 km and one simulated hour. The model and Chaos run in batches with the pawn tick disabled. A virtual tour cannot establish real-time stability or rider comfort.
- Use `-Views` for fresh 1600 × 900 captures of the atlas, districts and junctions. Inspect the helmet, sign visibility, shoulders, light and handoff to structures. Use `-Short` for a single 60 s motion sample at launcher settings (100% TAA on Showcase, add -TSR for an 85% reconstruction comparison) or `-Profile` for the 60 s warmup and three 120 s PL-09 climbs at 1080p, fixed 100% scale for all profiles. Check the log and local Saved/Profiling/CSV files separately for timing acceptance. Process success alone means the ride ran.
- Regression checks include VerifyValley, VerifyManual with Lap, and VerifyRide. Complete the [director ride](FLINT_COUNTY.md#engineering-sequence-and-release-gates) separately. Test parking U-turns, held input across M, map-free navigation from every district and the actual presentation display.

## Flint River Valley

Run [VerifyValley.ps1](../Tools/VerifyValley.ps1) serially on the Win64 Development Editor target.

- `-Rate 60` runs the manual engine start, clutch launch, shift and continuous second-gear lap with automated steering and throttle. Repeat with 30 or 120. Require one ordered lap with no collision, loss of either patch, deck height error over 1 mm, fall, overflow, dropped steps or lateral error over 1.75 m. Require signed slopes beyond ±4%. Compare two seconds of neutral coast from 14 m/s with grade sine −0.06, 0 and +0.06. Require downhill and uphill end speeds respectively above and below level by at least 0.9 m/s.
- `-Views` exercises N across all stops, R on the climb, H off and on and Home. Require a stationary supported bike at each expected spawn, correct orientation, and 11 new 1600 × 900 screenshots. Inspect road seams, landmarks, legibility, sunlight, sightlines and scene clearance in Saved/Screenshots/WindowsEditor. Short station frame means include warmup variance.
- `-Motion` selects Flint Crossing, starts the bike and rides past the steel bridge in real time with the muted mixer. Require both contact patches, no new capped frames after startup, second gear, lane tracking and audio callbacks. Report frame delta statistics after the shift. This short run does not close PL-09.
- Repeat `Tools/VerifyManual.ps1 -Lap -Rate 60` on Flint Bend. Ride the Valley manually during demo rehearsal to check controller feel, visual comfort, live frame pacing and recovery from a rail strike.

## Flint Bend

Build the Win64 Development Editor. Run sequentially from the project root.

```powershell
foreach ($hz in 30,60,120) { .\Tools\VerifyFlint.ps1 -Rate $hz }
.\Tools\VerifyFlint.ps1 -Rate 30 -Views
.\Tools\VerifyRide.ps1 -Rate 60
.\Tools\VerifyRide.ps1 -Rate 60 -LegacyRide
.\Tools\VerifyRide.ps1 -Rate 60 -Inputs
```

- Require a fresh passing log with a possessed assisted MT-07 at Winchester Road, a loop over 4 km and eight stations. Exercise W to 60 mph within 9 s, then both brakes to rest in 10–80 m within 6 s. These are regression bounds only.
- Visit the remaining starts with N, reject repeat or credited sectors and check Home. Aim the bike at the open bridge rail, drive until blocked at zero speed, recover with R, place it in the field and check that Home clears the inhibit.
- Complete one ordered forward lap in under 480 simulated seconds with zero dropped steps, no blocks and at most 1.75 m lateral error. The automated driver follows a target 11 m ahead. Fixed frame rates test simulation behavior, not hardware throughput.
- The separate offscreen run requires seven fresh 1600 × 900 captures. Inspect road paint, guardrails, daylight, dashboard, river, houses, truss, woods and HUD. The landing shot rotates the parked pawn for framing. Compare parking lot, legacy and controller results. Do a manual pass for frame pacing, turn-in and F2 visibility with a personal tune.

## Baseline checks

From the project root run the [Editor build](../README.md). Record engine version, target, compiler, SDK, action count, exit code and warnings. Preserve failed attempts separately. If the build is current, an explicit source check can use the same PowerShell variables.

```powershell
$file = (Resolve-Path .\Source\MotorcycleSimulator\MotorcycleSimulator.cpp).Path
& $build MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex "-SingleFile=$file"
$LASTEXITCODE
& $build MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex
$LASTEXITCODE
```

Check `git status --short --branch --untracked-files=all` and `git remote -v`. Use `git check-ignore -v --no-index` with representative paths under Binaries, Intermediate, DerivedDataCache, Saved, Backup and Plugins. Verify that the descriptor, module rules, defaults, authored maps, assets and documentation remain visible. [Actual results](DEVELOPMENT_LOG.md) belong in the log.

## Standalone regression checks

Run after building the Editor target. From the project root in PowerShell use

```powershell
foreach ($rate in 30, 60, 120) {
    .\Tools\VerifyRide.ps1 -Rate $rate
}
.\Tools\VerifyRide.ps1 -Rate 30 -Views
.\Tools\VerifyRide.ps1 -Rate 30 -Tuning
```

The script uses UnrealEditor-Cmd.exe with the project path, `-game -unattended -NoLiveCoding -nop4 -nosound -nosplash -benchmark -fps=<rate>` and an absolute log under Saved/Logs. Supply `-Engine` for another UE 5.9 root. Only one process runs at a time.

- `-nullrhi -seconds=450 -RideTest` runs without rendering. RideVerification.cpp injects simulated press/release events through the local player controller. It checks the default map, actor counts, view target, rest, sustained drive into the perimeter wall, three stops per brake combination, two ordered gate runs ending inside the box, a deliberate miss, repeated resets and a key flush. Stage 3 is a hit and 4 a miss. The log must contain `RideTest PASSED failures=0`. Inspect the measured summaries in RideTest-*.log.
- `-RenderOffscreen -windowed -ResX=1920 -ResY=1080 -seconds=12 -RideViews` saves center, left, right, moving and exterior PNGs under Saved/Screenshots. Inspect for lane visibility, clipping and display agreement with the logged km/h divided by 1.609344 and rounded to whole mph. The test cycles the same V key views as the rider. The wrapper also checks for fresh captures and errors.
- `-RenderOffscreen -windowed -ResX=1600 -ResY=900 -seconds=30 -TuningTest` exercises the Slate panel, telemetry, motion freeze, key isolation, preset save and overwrite, notes, invalid loads, session restore and reset. It checks a slider in ft/s², converts mph, ft, in and ft/s² edits back to preset units and reloads them, including the upper speed bound. Inspect the Drive panel and summary for mph and ft/s². Check for TuningTest PASSED, a new TuningMenu PNG and the measured tuned ride near 2 m/s², 21.6 km/h and 80° FOV. Files stay in a fresh Saved/Automation/Tuning subdirectory. Other automated runs bypass Saved/Tuning entirely.

For an interactive check, open F2 during a turn and verify the bike holds still. Change the field of view, type a speed, add a note and save a new named preset. Resume, reset, relaunch and compare the values with LastSession.json. Try Factory defaults and load the named preset again. Check window focus and mouse capture after closing with F2, Esc and the Resume button.

These switches require development automation support. All three modes use fixed game-frame deltas and bypass physical window focus. Render performance, OS keyboard behavior, hardware reconnection and manual handling require separate checks. Never infer rendered FPS from a simulation step. The current course driver adjusts steering in response to pose. See the [audit](PROTOTYPE_AUDIT.md) for coverage limits.

## Parking lot protocol

Use the [PL thresholds](PROJECT_SPEC.md) and compare against the [current evidence](DEVELOPMENT_LOG.md). Record pass, fail, blocked or not run per check and input device. Use a Development build in Standalone Game on the target PC with default assist settings. Record build identifier or working tree state, map revision, device model, mapping, tuning, frame cap and scalability. A missing gamepad blocks the gamepad checks.

Use a level 120 m by 80 m dry lot. Mark a 60 m straight lane 4 m wide, opposing 90-degree arcs of 12 m centerline radius with 4 m gates at the exits, and a 4 m wide by 6 m long stop box after the turns. Leave clear runoff. Test straight-line braking independently of the turn course.

Log simulation time, step duration, commands, speed, pose, roll, assist mode, contacts, gate events, reset and scoring. Use ground-projected pawn origin for lane and box checks. A confirmed stop requires ground speed below 0.2 m/s for 0.5 s. Measure stopping distance along the ground path from first positive brake request to the start of that interval.

| ID | Procedure and evidence |
| --- | --- |
| PL-01 | Start three independent sessions. Count possessed motorcycles and inspect the lane, cockpit and near clipping at the center and both look limits. Save a view and actor count for each run. |
| PL-02 | With only the device under test active, sweep each axis both ways where applicable. Test released and held keys, simultaneous braking, look, reset, focus loss and reconnection. Record min, max and time to neutral. Confirm no drive resumes on a held control after reconnect. |
| PL-03 | After a 2 s settle on flat ground collect 30 s of untouched samples. Record maximum displacement from settled pose, speed and absolute roll. Repeat three times. |
| PL-04 | Start centered and apply full drive for 11 s. Record time to 15 km/h, lateral excursion and peak speed before the perimeter wall stops the bike. Repeat three times. |
| PL-05 | Release throttle at brake onset. Apply full front, full rear and both from 15 km/h, three trials each. Record every distance, inactive channel, minimum signed speed and any fall. Repeat out-of-range entries and flag them. Also test both together from 49 km/h to zero before impact. |
| PL-06 | Traverse both turns at the required speed for three runs. Tap steering to track the 12 m painted bends. Record ordered gate crossings, speed range on each arc, cone touches, falls and boundary events. Separately hold D and W from rest through 40 km/h. Estimate radius as chord length divided by twice the sine of half the heading change on the frame reaching 12 km/h. Measure peak yaw change per second. |
| PL-07 | Compare the HUD with the trace. Stop once inside and once clearly outside the box after both gates. Check result and latency. Alternate five rolling and five stationary resets. Verify one pawn within 0.25 m of spawn, speed below 0.2 m/s, cleared input and a fresh score after each reset. |
| PL-08 | Run the whole course twice consecutively on keyboard and twice on gamepad. Each run must cross both gates in order and stop inside the box before reset. Include a continuous 10-minute session with repeated starts, turns, stops and resets. Review logs for errors. |
| PL-09 | Use 1920 x 1080, 100% render scale, dynamic resolution off, no frame generation, VSync off and no FPS cap. Record the graphics preset and DX12 settings. Warm up for 60 s and capture three 120 s runs of the same route with Unreal frame timing tools. Retain CPU, GPU and total frame times. Compute FPS as frames divided by elapsed seconds and p95 from the sorted total frame times at rank ceil(0.95 x count). Evaluate every run separately. |

For PL-03 through PL-06 require all valid repetitions to pass. When command replay becomes available, run the same timed acceleration and braking sequence at 30, 60 and 120 render FPS. Investigate differences above 5% in stop distance or time to speed versus 60 FPS, and any non-finite state or dropped step. Keep this engineering comparison separate from PL-09.

## MT-07 ride preview

Use VerifyRide.ps1 at 30, 60 and 120 Hz for the default MT-07. Add `-LegacyRide` for the v0.1 limits above. Use `-Views` at 30 Hz to check the helmet and V camera cycle, including BikeProfile, BikeFront and BikeRear. Expect a compact 2019-style lamp, exposed twin, shaped tank, split seat, two levers and digital instrumentation. Compare moving mph, selected gear and RPM against the logged sample. Run `-Tuning` for both modes. Check the MT-07 mass conversion, torque multiplier, new speed bound, format rejection and preservation of original files.

- At rest and after reset expect first gear, 1350 ±1 RPM and no creep. Require 15 km/h within one second, 60 mph within six seconds, at least third gear before the wall and 100–160 km/h peak on the lot. These are software regression limits. Keep the independent brake, course, steering, input loss and reset checks.
- Independently run 60 simulated seconds at full request and 30 seconds with both brakes overriding held throttle on an unbounded straight. Require all six locked reductions within 1%, adjacent gear changes, no reversal, continuous speed changes below 0.2 m/s per step and first gear at rest.

### Speed-sensitive steering checks

At each test rate check the MT-07 full-lock chord radius at 12 km/h against 4.8 ±0.05 m. The peak while accelerating through 40 km/h is bounded to 47.4–47.85°/s because the fade begins before the yaw cap, and the game samples frame averages. Check that D release centers monotonically, A followed by an input flush clears steering and reset clears bar position. Keep PL-06's original 6 m and 48°/s limits for legacy mode.

The isolated fixed-step check compares both directions at 5, 30 and 60 mph, measures time to 95% travel and requires progressively slower turn-in. Verify 95% return within 30–32 steps without overshoot, a short tap, partial opposite input and reset. With `-Tuning`, check that original MT-07 named and session fixtures keep 5/s and existing settings, acquire all three defaults, reject partial additions and round-trip edits. Inspect TuningHandling and verify the legacy tab omits the new fields.

## Controller bench and input loss

Run serially with the Development Editor target. The rendered run starts in the same bench mode as [Controller.cmd](../Tools/Presets/Controller.cmd). Scripts use isolated folders under Saved/Automation and bypass OS focus.

```powershell
.\Tools\VerifyRide.ps1 -Inputs -Rate 30 -Views
.\Tools\VerifyRide.ps1 -Inputs -Rate 60
.\Tools\VerifyRide.ps1 -Inputs -Rate 120
.\Tools\VerifyRide.ps1 -Tuning -Rate 30
.\Tools\VerifyRide.ps1 -Tuning -LegacyRide -Rate 30
```

- Require InputTest PASSED with zero failures. Verify a zero-step frame preserves the queue, a single step drains it and eight steps deliver each request once. A simultaneous opposite pair produces a conflict and no shifts. A sequential overlap preserves the first press. Test held and released edges, duplicate samples, time reversal, bad axis values, stale data, overflow, focus flush, loss and rearm.
- Check five simultaneous axes, raw angle separate from steering intent, asymmetric endpoints, inversion, dead zones, filter response, missing or duplicate channels, profile save/reload and rejection of malformed or newer input. Inject C with both brakes, taps and K. Verify queued requests are cleared on pause, reset and kill. On the rendered pass, click the demo slider midpoint and inspect ControllerBench in Saved/Screenshots/WindowsEditor. Check no movement during F4 and no demo drive.
- At the controller poll boundary substitute a single knob and two switches. Send 62.5% throttle with keyboard clutch and two switch taps. Require no ramp on the knob and one request per tap. Simulate disconnect while holding W. Require zero throttle, invalid commands, decreasing speed, no fallback and a separate release plus I to resume after returning to keyboard.
- Both tuning runs must reproduce factory values after changing the tune and repossessing. The legacy pass includes original v1 named and session fixtures and intentionally warns about invalid, newer and mismatched files. Check byte preservation. Never run these fixtures against rider files.
- Physical H01 checks require the board. Follow the [wiring guide](CONTROLLER_BUILD.md#first-power-up) and [F4 procedure](RIDE_GUIDE.md#controller-bench). Record the exposed axis and switch numbers, stable center, noise, usable range, repeats, simultaneous actions, session reload, task switching, actual disconnect and reconnect with controls held. Measure input latency independently of poll age. Keep failures open until the actual device passes.

## Countersteering and balance

Use the Win64 Development Editor build. Run serially. Each fixed-rate or lap run includes the [isolated D02 suite](../Source/MotorcycleSimulator/BalanceChecks.cpp) plus the earlier mechanical checks. The [ride harness](../Source/MotorcycleSimulator/ManualVerification.cpp) uses the possessed bike on Flint Bend.

```powershell
foreach ($hz in 30,60,120) { .\Tools\VerifyManual.ps1 -BalanceRide -Rate $hz }
.\Tools\VerifyManual.ps1 -Lap -Rate 30
.\Tools\VerifyManual.ps1 -Lap -Rate 60
.\Tools\VerifyManual.ps1 -BalanceRide -Views
.\Tools\VerifyManual.ps1 -BalanceRide -Mixer
.\Tools\VerifyRide.ps1 -Tuning -ManualRide -WheelRide -BalanceRide -Rate 30
```

- At 5, 30 and 60 mph apply mirrored 0.75 s pulses on level static loads. At 5 mph expect direct bars. At 30 and 60 require opposite net hand and assist torque and bar angle by step 18 before 1° lean and 0.02 rad/s intended yaw. Require matching magnitudes within 1e−7 in SI. After 3 s release require under 2° roll, 1° bar angle, 0.03 rad/s yaw and 0.2 m/s sideways speed. Check a 100 ms tap, 3 s full travel both ways and invalid input recovery.
- Compare raw torque signs and zero assistance. Apply 6° roll at rest with and without aid. Require recovery with aid and a latched fall without. Check brief and sustained loss of both patches, fall reset, no stationary motion and angle input under two response settings. Brake mid-turn on grip 1.05 and 0.35. Verify load transfer, combined force, lock and speed loss.
- Require two manual cycles, a low-grip D press and release before combined braking, then an unassisted third launch, fall and R recovery to parked neutral. Check fresh `Saved/Automation/BalanceRide.csv` (`mt07-balance-1`) for steering, roll, yaw, slip, support, assistance and fall state. Normal supported rows obey wheel constraints. Fallen rows require stopped drive and an actual reset afterward. Require zero fixed-rate step loss. Check separate Lean and Fall images in addition to the wheel views. Compare capture and mixer hitches.
- The separate lap uses start, launch and shift inputs followed by automated steering and throttle from second gear. Five metres before the first orchard bend, close the throttle, squeeze Space past 50% and hold Shift. Verify 25% pressure during at least 2° of left lean with left yaw. Release 5 m into the bend. Require a speed drop of at least 0.5 m/s and zero front torque by 12 m into the bend. No pose corrections. Require one ordered lap, under 1.75 m lateral error, no fall, stalls, collisions, shortcuts or dropped steps. Measure time from handover after the shift. This checks route and control integration. Evaluate helmet feel with the rider separately.
- In the [corner-pressure checks](../Source/MotorcycleSimulator/BalanceChecks.cpp), enter near 30 mph in second gear with full left or right steering. At the same state close the throttle, hold steering and ramp each brake separately to 0, 25, 50 and 100% at the default rate. At 0.5 s require a speed reduction relative to coasting for each nonzero input, bars still into the corner and over 8° change of course including sideslip. For moderate inputs require over 28° bank. Ease off while holding the turn and expect zero remaining torque, stable yaw direction and no fall. The low-grip hard combined trial must retain lock and friction limits.
- In fixed-rate game runs check Shift + S alone, rear pressure decay and a simulated analog trigger step. Then use Space to reach at least 60%, add Shift and D together, check intermediate pressures and hold at 25%. Verify front torque, rising lean, turn direction and the F3 sample. Release the brake while still pressing D and verify pressure and torque reach zero. Include this corner in rendered checks and inspect ManualTrail. Check that R clears the history.
- In F2 check all 49 settings, upgrade of complete 38- and 41-field profiles, independent v5 storage, complete v4 session and named imports, malformed input rejection, unchanged sources and pause behavior. Repeat the v4 tuning check, earlier manual modes, assisted course and input tests. No physical controller or real-world validation implied.

## Wheel dynamics

Build the Development Editor and run one process at a time. Use the factory wheel setup and isolated automation profiles.

```powershell
foreach ($hz in 30,60,120) { .\Tools\VerifyManual.ps1 -WheelRide -Rate $hz }
.\Tools\VerifyManual.ps1 -WheelRide -Views
.\Tools\VerifyManual.ps1 -WheelRide -Mixer
.\Tools\VerifyRide.ps1 -Tuning -ManualRide -WheelRide -Rate 30
```

- [Isolated model](../Source/MotorcycleSimulator/WheelChecks.cpp) at 120 Hz. Compare half front brake with the effective rolling mass reference within 5%, steady transfer within 40 N and deflections within 3 mm. Check each end against the friction budget, the sum of supported loads within 1 N and no force without contact. Verify all six locked reductions, overspeed protection, drive cut on invalid input, brake hold against clutch drag and simultaneous drive and braking.
- From 60 mph in neutral, require both brakes to stop sooner than either alone and each low-grip stop to be longer. Require no kinetic energy gain from braking or reversal and a stable rest. Compare hard launches on both surfaces and exact repeat on low grip. Verify saturation in both turn directions, reduced turn rate under braking, both wheels locked, and rolling and steering recovery. Sweep opposing parameter extremes through intermittent loss of support.
- Repeat the classic cycle below on Flint Bend with the new solver. In the second cycle select grip 0.35 in second gear, steer right, brake and verify front lock. Check the new ManualBrake and ManualSkid captures along with the original five. The preallocated trace writes Saved/Automation/WheelRide.csv (mt07-wheel-1). Check both measured wheel speeds, travel, load, tire forces, signed slip, grip used, contact, skid flags, yaw, acceleration and tire loss. Check crank lock against rear wheel speed. No contact with obstacles or lost samples.
- Verify 39 tuning values, US units, paused energy, resume with no clutch torque, decreasing chassis plus wheel kinetic energy, cap response, session persistence, isolated named imports from v3, byte preservation and rejection of partial presets. A spinning wheel can temporarily raise road speed after drive disconnects.
- Repeat the prior manual, neutral, input and assisted ride checks for regressions. The measured runs test software only.

## Manual ride and audio

The Audio V2 comparison exporter uses the Editor only. Standalone verification uses [personal setup](WINDOWS_DEMO.md) to confirm the recorded layer becomes active, and VerifyExperience with -Windows and -AudioV2Session for isolated menu and fallback checks. Inspect the packaged Ride21Ride and CountyPitch19 captures for a fitted map without footer text and left instruments only with F3. Preserve earlier automation outputs, then use Tools/VerifyManual.ps1 -Rate 60 -AudioV2 -CompareSession <identifier> with a prepared private bank and unused output names. Require the unchanged startup and bypass probes, six measurable gain effects, bounded maximum mix, load sweeps every 250 RPM, sustained limiter audio, a real shift, overrun and clutch return. Compare the same 60 Hz command history on both voices. Inspect onset, wrap steps, changes in loudness and repeated pulses by ear. Run Tools/VerifyExperience.ps1 -HD -AudioV2Session <identifier> to test menu navigation, separate test settings, cancellation, reset and reload. Verify the preview shortcut separately with muted CountyTest. Preserve originals and check the default and previous preview independently.

Require the V2 comparison to detect a quiet stationary click, sample-identical output for moving events at 200% versus muted in both directions, no delayed click after stopping, and no change in decoded engine load from lever position alone. Check the depth filter retains 100 Hz within 0.5 dB and attenuates 420 and 600 Hz by at least 10 and 16 dB respectively. Listen for a rising whistle on acceleration and lift.

For a private Editor comparison, preserve automation audio and run Tools/VerifyManual.ps1 -Rate 60 before repeating with -CompareSession and a prepared local session name. Use fresh output paths. Require unchanged standard exports, identical ignition, nonzero sample contribution in range, signed torque reversal at lift and return to the original voice when disconnected. Check the common trace, loudness, peaks, seams and level-matched renders. Muted replay tests loading only. Never package review files.

Run serially after building the Development Editor. All profile fixtures and recordings stay under Saved.

```powershell
foreach ($hz in 30,60,120) { .\Tools\VerifyManual.ps1 -Rate $hz }
.\Tools\VerifyManual.ps1 -Views
.\Tools\VerifyManual.ps1 -Mixer
.\Tools\VerifyRide.ps1 -Rate 30 -Tuning -ManualRide
```

- Fixed-rate runs require ManualChecks.cpp to pass the M05–M07 criteria below. At 60 mph compare coast and braking in neutral with the continuous reference integral for dv/dt = −a − bv². The stop distance is ln(1 + bv²/a)/(2b), with a = brake demands in m/s² plus rolling resistance divided by effective mass, b = aerodynamic drag factor divided by effective mass. Use 0.15 m absolute tolerance and 1 J for brake work against the numerically integrated distance.
- On both manual maps verify zero RPM at spawn. On Flint Bend require neutral, valid input, zero speed, no stall, kill or rearm latch. Fixed-rate runs apply throttle and reset before starting. Require zero drive and no automatic start. Live passes tap I directly. Require exactly one starter event, 36 powered steps and no motion. Check parked, killed, cranking and stalled recovery in the isolated model.
- Require two controller-driven Flint Bend cycles. Select first with C and Q, launch on T with and without a partial X hold, accelerate with W, shift with C and E, toggle F3, brake to a stall, crank with C and I, then reset with R. Check K, separate rearm and neutral restart. Require no collision, trace loss or fixed-rate catch-up drops. Inspect Saved/Automation/ManualRide.csv. Each run replaces this test trace. Verify RPM conversion, shaft closure while locked and nonnegative slip work. Check the mt07-manual-2 trace identity. The first C sample must be intermediate. Require full travel at 75 ms within one frame at 30, 60 and 120 Hz. Record live timing separately with and without screenshot stalls.
- In the rendered pass force wireframe, press F1, require Lit, then repeat F1 and tap F5. Confirm the viewport remains Lit. In both passes tap X at zero pull and check for a hint only. While the lever is releasing, hold X for at least 0.2 seconds. Require constant pull and a hold indicator until release. Inspect ManualBite for the amber pause marker and ManualReady for the hint. Retain F2, F3 and F4 checks.
- The synthetic 48 kHz mono fixture Saved/Automation/EngineVoice.wav must repeat exactly, remain finite below full scale, produce 45 ±1 pulses over two idle seconds and 100 ±1 during one second at 6,000 RPM, respond to load and fall silent after stall and pause. Views and Mixer use live frame timing, a running audio device and muted final output. Require mixer callbacks. Views requires five 1600 × 900 captures including ManualOff with a single-tap start prompt. Compare startup and subsequent capped frames to Mixer without capture. Listen separately for pitch tracking, harshness, discontinuities and restart with personal audio settings.
- On the 11 s manual neutral preview (Saved/Automation/MT07Preview.wav), publish 30 frames/s to the same generator with two blips, a sustained pull and release. Require at least 20 cut entries, equal rendered entry count, skipped firings, cut RMS between 45% and 70% of firing RMS in the second half of each frame over 5.8–7.7 seconds, every 1/60 s window above 30% of firing RMS and finite output below full scale. This tests generated PCM before the device.
- Inspect Saved/Automation/MT07Coast.wav from the same 48 kHz generator. Publish shaft state at 60 Hz. Start in third at 7,500 RPM, reach limiter and lift above 80 mph at 3.5 s. Require five seconds of falling RPM, locked clutch, negative clutch torque and zero drive torque. Pull the lever at 8.5 s. Require free idle and zero clutch torque by 12 s. Require at least one cut frame before lift and every such 1/60 s frame above 30% of the 1.5–2.5 s pull RMS.
- For each one-second closed-throttle window before clutch pull require RMS between 40% and 100% of the pull window from 1.5–2.5 s. First-difference RMS (a proxy for upper detail) must exceed 20% of the pull and three times the settling window at 10.5–11.5 s. Require over 8% of energy tracking the third harmonic of the two-turn cycle, estimated by projecting samples onto sine and cosine at shaft RPM / 40 Hz in six equal intervals per second. These thresholds guard against the previous tone dropping out. They do not measure similarity to a real bike.
- Run the 11 s ignition test twice, first synthesized and then with the local file if present. Check `EngineVoice ignition recorded=1` to confirm actual use. Require silence until 0.5 s, 35 published cranking steps, starter RMS ≥0.02, catch RMS ≥ idle RMS ≥0.03, kill at 10 s, shutdown RMS ≥0.005, silence from 10.625 s and finite peak below 0.8. Probe cancelled crank and menu resume for false catch or stop. Listen to the fresh Saved/Automation/MT07Ignition.wav across loop wraps and the blip at 8 s.
- Check ManualReady, ManualSecond and ManualStall at helmet distance for readable white digits against blue-violet, local clock, gear frame, tach bar, neutral and stopped lamps. Cross-check against the HUD. Session trip increments once per tenth of a mile. Longer-distance rollover remains a manual check.
- The manual tuning run expects 31 settings, manual-only controls and a separate v3 session. Check panel freeze, resume inhibit, US units, changed settings after reload, repossession, preset rejection and a measured capped launch. Repeat the existing neutral, assisted, legacy, controller and tuning tests. Physical lever feel and measured sound comparisons require independent evidence.

## Mechanical simulation

Run `.\Tools\VerifyEngine.ps1` and then `.\Tools\VerifyEngine.ps1 -Views` with the Development Editor built. M01 and M02 use the [mt07-us-2019-v2 reference](MT07_REFERENCE.md) at 120 Hz. M03–M08 define the remaining software gates for [v0.2](BACKLOG.md).

Scan the net crank curve every RPM from 0 through 10,000. Require maximum torque 68.00 ±0.01 N·m at 6,500 RPM, maximum power 55.00 ±0.01 kW at 9,000 RPM and full-throttle shaft torque equal to the curve within 1e-8 N·m before cut with zero load. Use 0.055 kg·m², 1350 RPM idle, 10000 RPM cut and 9800 RPM resume. Require at least 50 RPM idle spread inside ±5% over five seconds with mean within 10 RPM of 1,350. Check both unloaded rides against the bench within 0.001 RPM. Measure 9.5–12 cuts/s unloaded and 7–10 cuts/s in locked first over two seconds under full throttle. Check actual cut state, zero combustion torque and entry counts. These are simulator targets.

Hold idle 5 s, ramp over 2 s, hold full throttle 3 s, coast 6 s, apply a 2 N·m load for 1 s and recover for 7 s. Expect a 10000–10075 RPM peak, cut and resume on the first step after each threshold, a drop of more than 50 RPM under load while staying above 85% of idle and no numerical clamps. Replay all 2880 steps exactly and detect a changed command at zero-based step 720. Reconstruct torque, angular speed, RPM and elapsed seconds from the CSV within 0.0001 in each unit. Time the first samples reaching 6,000 and 9,000 RPM from the start of the ramp and separately from the injected W press. Require the 9,000 RPM crossing within 2.25 s on the ramp and 1.00 s on W. These are software targets for faster response. The separate 60 Hz standalone input run must keep the bike still through revving, a held-throttle reset, neutral rearm and load application.

| ID | Scenario and pass condition |
| --- | --- |
| M01 | Replay identical 120 Hz step inputs grouped into 30, 60 and 120 Hz frames on the same build. Compare every step and flag the first mismatch. Require equal event order, step counts and state values for identical step sequences. Mutate one throttle step to prove detection. Separately inject a 234 ms hitch and check the eight-step cap and dropped-time accounting. |
| M02 | With controls disabled and inertia 1 kg·m², apply 10 N·m net torque for 120 steps from 100 rad/s. Expect 110 rad/s within 0.001 rad/s. Reverse torque to return to 100. Reject zero inertia and nonfinite inputs. From configured idle, hold 5 s, ramp throttle 0–1 over 2 s, hold to limiter, release and apply a recoverable load pulse. Verify limiter cut and recovery, bounded finite RPM, idle within 5% of target for the final 2 s after 5 s recovery, zero wheel torque and repeatable reset. |
| M03 | Inject valid, lost and stale samples, held keys and opposing shift requests with zero, one and eight steps per frame. Verify edge count, documented conflict policy and cleared events on pause, disconnect and reset. Require zero transmitted drive until explicitly rearmed. |
| M04 | Load synthetic v1 named and rolling fixtures, including bounds, notes and edits. Verify unchanged assisted values, factory reset after repossession, US conversion, round trip and original file hashes. Reject malformed or future versions without partial application or overwrite. |
| M05 | Compare pulled, slipping and locked clutch under known load. Verify zero transfer when open, torque within capacity, nonnegative dissipated slip energy and matching locked shaft speeds. Launch, coast in gear, force a timed stall, restart and reset. |
| M06 | Exercise neutral and all six gears up and down including end stops and invalid requests. At steady locked drive require the measured engine/wheel speed ratio within 1% of the [stock total reduction](MT07_REFERENCE.md). No duplicate shifts or instantaneous road-speed change from selecting a ratio. |
| M07 | Replay equal entry speed with coast, each brake, both and simultaneous throttle. Require zero inactive brake torque, no brake-driven reversal and no energy gain from braking. Compare stopping distances against a declared straight-line reference with drive disabled. |
| M08 | Complete two manual starts, shifts, stops, stall recoveries and resets in Standalone Game. Reconcile RPM and gear with traces. Retest assisted mode, camera, F2/F3, compatibility and the factory scripts. Log the selected mode and active assists. |

Retain step index, time, normalized levels, validity, event sequence, applied load, individual torque terms, angular speed, RPM, limiter state and configuration ID. Extend the trace with clutch slip, ratio, brake torques, speed and contact as each model lands. Separate model replay from device-to-pawn testing.

## Evidence record

For each run record date, revision, test ID, setup, expected result, observation, measured values, disposition, trace location and next action. Save local captures under `Saved/` and summarize measurements in the development log. Recheck affected cases after changes. Compare physical claims separately using the [validation requirements](PHYSICS_SPEC.md).
