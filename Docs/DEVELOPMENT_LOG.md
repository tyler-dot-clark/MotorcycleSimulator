# Development log

## 2026-12-31 - Miltown 02

Private local ride revision. [Engineering notes](MILTOWN_02.md) cover the 56-file road release, four-lane 155, paired sign supports, utilities, forecourts and powered checks. The complete previous district remains available as rollback. Native frame timing and ride exceptions stay in the private report.

## 2026-12-22 · Fire Tower M6 review corrections

[Findings, exact commands, frozen hashes, before/after failures, warnings and timing tables](FIRE_TOWER_M6_REVIEW.md). Local checkpoints `7f29973` (restore the good generation without retaining a damaged redo), `6b2cf7a` (audit E against its own profile while preserving D), `f9b1270` (verify trial identities and require both pace runs).

MotorcycleSimulatorEditor Win64 Development compiled on retry after correcting C4458. Review03 passed all 24 offscreen runs on one frozen build. The third sketch measured −8.88221% at 220–250 m in Unreal. All three edits matched clean generation and all four inputs rebuilt zero bytes on repeat. The restored selection matched healthy contact, recovery and scenery. Neither timing run dropped steps. Missing or mislabeled evidence failed as expected. County60 and Pitch passed at `f9b1270` with 25 editor warnings each. All 134 protected hashes matched, including the personal selection and its undo target. No full regression, controller, sound, packaging, publication, visual changes, sprint advance or district work.

## 2026-12-22 · Fire Tower M6 · Move one bend

[Ride, command, rollback, evidence and test procedure](FIRE_TOWER_M6.md). Local checkpoints `091cb76` (runtime and instrumentation) and `11f858d` (generation and verification tools). The director accepted D by controller before M6. No sprint advance, UI, physics, packaging, publication or district work.

- Ran `powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyFireTowerM5.ps1 -Stage Build` for MotorcycleSimulatorEditor Win64 Development on UE 5.9. Corrected an initial narrowing error. The first successful compile/link ran five actions. Trial01's faster automated crossing reached 3.564 m/s uphill due to the scripted throttle cap. Adjusted only the fast test driver's authority, rebuilt in four actions and restarted the proof on frozen binaries in Trial02. Non-preferred MSVC 14.52 and Fab ToolsetRegistry warnings. No subsequent rebuild.
- The M6 verification sequence rechecked D, unchanged E, the single vertex, rollback, the bend and independent full datasets. Original Fire Tower passed 3,281 checks. Bend E passed 75,382 drive checks. Test runs were offscreen with sound disabled. Startup catch-up cap and editor plugin warnings appeared before the measured passes. No missed wheel support or dropped simulation steps in the measured intervals. Reviewed four matched D/E frames, archived locally.
- The initial fault assertion compared a list with a tuple. Corrected the harness, verified selection intact and repeated on disposable copies. A Windows SQLite cleanup error obscured the bad-input message. Added read-only preflight and verified the command now reports a missing spur spatial index. The activation interruption, damaged/missing/mixed candidates and live rollback are recorded in the report.
- `Tools/VerifyFireTowerM5.ps1 -Stage Regression` ran VerifyRegression County60 and Pitch on `11f858d` with docs and an unrelated untracked file present. Passed in 38.84 and 33.67 seconds, respectively, 25 warnings each including TextureGraph and editor widget registration. See `Saved/Automation/Regression/20261222-160120-853-26436/results.json`. The full suite was not run.
- Ran `Tools/SetupFireTowerM6.ps1`, matched 42 private files and opened the new E shortcut. Confirmed responsive manual uphill ride, generation 09E65753, 5.20 m lane, 14 m pad, both tires on QT, XInput connected, local recording and Audio V2 enabled with 20 loops. Checked the last-ride reader on the live log and automated return. Rider evaluation, listening and physical validation remain open. Visual work is deferred.

## 2026-12-22 · Fire Tower M5 · West Overlook

[Ride card](FIRE_TOWER_M5_RIDE.md) · [Report, measurements and exact reproduction commands](FIRE_TOWER_M5.md). Local checkpoints `f45c10c` for generation, `e9f7fa5` for runtime and `0d6ac39` for tests and D setup. Isolated experiment. Active sprint unchanged.

- Read the accepted M4 study in place, verified master, input, preset and audit digests and ran the documented QGIS Python build, audit and staging commands. The first candidate changed the selected face at a tied asphalt edge. Stable ordering fixed that. Candidate02 matched CheckDeterminism on all eight files. Staged Data02 separately.
- Ran `Tools/VerifyFireTowerM5.ps1 -Stage` with Build, Drive, Cycle, Views, M3Up, M3Down, M5Up, M5Down, Regression, Control and Pace as separate serialized jobs. Win64 Development Editor compiled and linked in 25 actions, then four on the harness rebuild. Fab ToolsetRegistry and non-preferred compiler warnings. Automated DX12 runs were offscreen without sound. Evidence is in `Saved/FireTowerM5/<stage>-20261222-*/<stage>/`.
- Drive passed 75,340 checks on the runtime in `e9f7fa5`. The forced NW cycle passed. See the report for the separate sweeps, six live movements, split braking, three crash resets and timing checks. First survey captures repeated the helmet view. Switched the test to a verified separate camera, repeated Views and inspected the resulting helmet, bearing and bank views.
- First M5 descent recorded one extra fixed step at batch frame 972 without a dropped step. Cleared the startup fraction with Clock.Recover at the beginning of the comparison harness only. The first regression invocation refused a stale Editor DLL during the capture fixes. Rebuilt and repeated both directions on both datasets, Views and Regression. Final runs on `0d6ac39` matched frame, step, station, speed and discarded-step columns in TowerDrive.csv across M3 and M5. Uphill 161,678 steps to 5043.385 m. Downhill 137,450 to 15.614 m. Each crossed all nine cuts with zero drops, holds, stale reads or rejections. County60 and Pitch passed at `0d6ac39` in 38.84 and 32.19 s, 25 editor/plugin warnings each. See `Saved/Automation/Regression/20261222-082059-241-12196/results.json`.
- Ran SetupFireTowerM5 once and verified nine runtime files plus 42 copied settings and private audio files. ReadFireTowerM5 parsed the drive log and the personal log. Launched D from its own fullscreen shortcut. Personal log confirmed QTCELL05, QT-WO, manual MT-07, both wheels on QT around station 12, XInput connected, local recording=1, V2 enabled, 20 loops, six impact layers and stereo environment. Personal riding, audio judgment and visibility acceptance are pending. No packaging, physical validation, full regression suite, A/B replay, publishing or M6 work.

## 2026-12-22 · Fire Tower M4 · Offline road engineering

[Study, design decisions, exact one-command rebuild and M5 gate](FIRE_TOWER_M4.md). Local checkpoints `6cf9da4` (survey, parent, grade) and `5a27d4a` (civil geometry, preview and verification) on the accepted M3 ride revision `212e03d`. No sprint change.

Ran the documented Windows PowerShell command, then the same command with `-Verify` on the untouched WO-01 kit using the installed QGIS 3.44.16 environment. Audit passed for the code in `5a27d4a`. Local results are under `Saved/FireTowerM4/verify-20261222-001719-158-24560/audit.json`. The standalone generation and both audit passes gave the same manifest SHA-256 `932ed001ca68b083b1a5cd98bb3fa7a1bbcbba344a6a6b0b144c634e974c79c6`. All nine files matched byte for byte in the two audit runs on this machine.

- All 11 extracted files matched the archive. Verified 571,551 original crop samples, the master manifest, four cell digests and QT.route before and after. All 5,063 locked positions matched within 2.85 × 10⁻¹⁴ m, with zero deck height error. The Notch reference elevations remain 339.382545 and 345.955472 m in the county frame.
- Preserved all 196 saved vertices. Independent station and grade checks passed. Steepest outbound 30 m changed from −13.203% to −9.000%, 100 m from −7.452% to −7.051%. A 20 cm westward edit of vertex index 161 in a disposable copy changed the 619.935886 m length to 619.929286 m and moved the crossing from 513.229076 to 513.237313 m, easting 3206.575910 to 3206.404717 m. Surface hash changed.
- Reopened nine GIS layers. Verified 20 surface polygons, 39,237 OBJ vertices, 115,146 edges and 75,910 triangles, positive projected area, topology, raster differences and protected clearance. All 12 role and recovery cases passed. Enabling the example rail and disabling the view opening changed the inventory while keeping the OBJ identical.
- Expected failures rejected a 2.18 m bend at 508.67 m and missing DEM inputs affecting the centre and outer blend. All provided corrective diagnostics and preserved previous outputs. Separate probes rejected reversed orientation, a duplicate vertex, wrong classification and out-of-coverage sampling. Another 24 synthetic profiles at 0.25, 0.5 and 1 m spacing met grade, rate and terminal limits.
- Inspected the generated review in headless Edge. Extended the terrain context after seeing blank margins, then checked turnoff, proposal, worst cut, worst fill, boundary, roadside table and first QT sightline. The initial screenshot file appeared shortly after the browser process returned. Subsequent captures waited for the file. Git reported normal Windows line-ending conversion notices.

Offline tool tests only. No Unreal build, runtime integration, packaged test, controller ride, full simulator regression or physical validation. Review the turnaround earthwork, junction, actual foliage sightlines, barrier terminations and drainage before accepting a playable connection. M1–M3, the personal package and player files remain untouched. No publication.

## 2026-12-21 · Fire Tower M3 · Controller ride and source review

The rider reported no perceptible difference from M2 on the manual
MT-07. The uphill log confirmed both tires at all nine crossings,
including the return through cuts 9 and 8. SE and NE each released
their detail, reloaded from disk and supported both tires on generation
2. No safety holds, rejected loads or stale reads. The personal session
did not capture individual frame times. See the [matched M3 tests](FIRE_TOWER_M3.md)
for timing and remaining scale limits.

The director authorized publishing M3 source, verification tools and
documentation for engineering review. This remains an untagged
Development Editor experiment. The fixture, rider files, personal
shortcuts, logs and captures stay local.

## 2026-12-21 · Fire Tower M3 · Tile streaming

Isolated Development Editor comparison to the controller-approved M2.
[Lifecycle, boundary, performance evidence and rider guide](FIRE_TOWER_M3.md).
Local source checkpoints `0ea3c3c` (release), `16a3a50` (motion),
`0758adc` (verification and launcher tools). The first A compile exposed a
copy of a move-only future result. Changed to consuming the result and
rebuilt before testing. A passed 11 NE release cycles, B passed both
full traversals. The separate fault run `20261221-220618-24632` passed
missing, corrupt, delayed and obsolete-read scenarios.

Ran `powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyFireTowerM3.ps1 -Stage C`
at `0758adc6b3324f397a48aceb5fe63f3ada0f2006`. Evidence in
`Saved/FireTowerM3/20261221-220831-19820`. MotorcycleSimulatorEditor
Win64 Development succeeded in 36.05 s (two compiles, two links,
metadata). Fab dependency and compiler preference warnings remain.
County60 passed in 38.27 s and Pitch in 33.10 s, 25 warnings each
including editor widget registration and TextureGraph. See
`Saved/Automation/Regression/20261222-040831-893-19820`. Other
regression tiers, standalone packaging, physical validation and
personal M3 controller acceptance were outside this run.

M3C passed. Repeated A and B, faults, 21 matched helmet pairs and six
absent/restored pairs, real-time approach and 26-window motion comparison.
Both tires used both disk-rebuilt east cells uphill. No holds outside the
fault script or dropped steps in sampled motion. M2/M3 warm p99 was
22.313/22.445 ms. Two/one frames exceeded 33.3 ms, respectively.
The real-time reload run had none. Review cut 8 and the direction
change manually. All four tiles still initialize together. No large-world
or long-session validation.

Ran `Tools/SetupFireTowerM3.ps1 -RunDirectory` against that C run.
Six fixture and 42 private files matched. Verified report text with
up, down, fault, pace, view and cycle logs. Inspected link targets and
arguments. Used local `CheckLinks.ps1 -Label AudioUp` and
`-Label AudioDown -Down` to start the four configurations sequentially
on disposable profile copies with sound on, offscreen 1080p and
`-seconds=5`. All reached manual MT-07 ride ready at matched poses,
reported local recording 1, V2 enabled 1, 20 loops and exited 0.
Only C registered streaming. C uphill released SE and NE. These
startup checks did not exercise physical Xbox input, fullscreen display
or subjective audio quality. Existing shortcuts and personal files
remain local. No sprint change, publication or M4 work.

## 2026-12-21 · M2 · Four resident Fire Tower cells

Local Development Editor experiment. [Implementation, evidence, per-crossing
results, limitations and Xbox instructions](FIRE_TOWER_M2.md). M1 control
from the passing 56e0ce4 offline run. No change to the active sprint,
motorcycle simulation, standard ride, playtest package or original profiles.

* Offline checkpoint 2ccd4cb. Two matching generations, 187,955 comparison
  probes, all 27 lane/center intersections, the four-way corner, both Notch
  passes, source addresses and the near-plane triangle fan checked.
* UE 5.9 `Build.bat MotorcycleSimulatorEditor Win64 Development -Project=<uproject> -WaitMutex -MaxParallelActions=4`
  succeeded, ten actions including compile and links. MSVC 14.52 preference
  and Fab/ToolsetRegistry dependency warnings. Initial probes passed for the
  four-tile climb and 26 moving windows, and the control descent.
* `powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyFireTowerM2.ps1`
  passed at 10407ac37832dc87c30602938591e73b23df0e05. Regression
  20261222-030538-595-16680 included an up-to-date build with zero actions,
  County60 (38.70 s) and Pitch (33.15 s), both passed with 25 warnings each.
  The single pre-existing untracked design document was left alone.
* `Saved/FireTowerM2/20261221-210533-16680/report.json` records all eight
  sessions. Two intentionally invalid inputs rejected before spawn.
  All six valid runs passed with zero errors and 33 warnings each, including
  editor registration, deferred commands and first-frame catch-up. The
  climb and descent each passed 3,849 M1 and 3,853 M2 checks. No missing
  support, overlap away from shared edges or lost sliver collision detected.
  All 21 paired helmet poses reviewed. Warm p99 21.782 / 21.779 ms over
  9,207 / 9,189 frames, one / zero over 33.3 ms. No repeatable new hitch.
  Sustained 60 FPS remains unmet.
* `Tools/SetupFireTowerM2.ps1 -RunDirectory Saved/FireTowerM2/20261221-210533-16680`
  created separate local comparison profiles and verified the saved
  shortcut arguments. Personal review pending. Full regression, standalone
  packaging, physical validation and streaming were outside M2.
* Extra offscreen checks of both shortcut pairs using temporary profile
  copies loaded local Audio V2 in all four normal launches. A separate
  fixed-rate pass matched 5,200 physics rows and 650 camera rows at CSV
  precision. Reviewed paired renders covering each crossing both ways.
  The only verifier edit after the run corrected the M2 output label.

## 2026-12-21 · M1 · Reproduce the smooth climb

Local engineering experiment outside the active sprint. [Architecture review,
comparison report and reproduction](FIRE_TOWER_M1.md). Reference 1a7a95b
with the approved blended terrain. Offline build e2734e8 and isolated
Development Editor replay 56e0ce4. No change to riding physics, default
terrain, standard county, shortcuts, personal data or private package.

* UE 5.9 `Build.bat MotorcycleSimulatorEditor Win64 Development -Project=<uproject> -WaitMutex -MaxParallelActions=4`
  succeeded with six compile, two link and one metadata actions. MSVC
  14.52 newer than preferred and Fab/ToolsetRegistry dependency warning.
* `powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyFireTowerM1.ps1`
  passed at 56e0ce472808eed51be780613be86b961aa1e0db. Evidence in
  `Saved/FireTowerM1/20261221-203119-18536/report.json`. Two matching clean
  builds, source integrity checks, malformed input and rejected replay
  checks. The runner invoked `VerifyRegression.ps1 -Only County60,Pitch -Build`.
  Incremental build up to date (zero actions), County60 passed in 37.21 s
  and Pitch in 33.14 s. Each reported 25 warnings. Local regression ID
  `20261222-023123-630-18536` uses UTC.
* Both paths passed uphill and downhill CountyTest, signed pitch,
  wheel support, landing, recovery and separate FireTowerMotion comparisons.
  Maximum pavement error 0.11786 mm on both. Inspected 21 paired views.
  Each successful mountain session logged 33 warnings and zero errors.
  These included editor/plugin registration, deferred display commands
  and catch-up capped on the first frame. The intentionally corrupted
  copy produced four expected errors and no ride. No dropped counter
  increase during the moving samples. Warm p99 was 21.878 / 22.093 ms
  with no frame above 33.3 ms. Sustained 60 FPS remains unproven.
* Full regression suite, new manual controller ride, sound, packaged
  runtime and physical validation were not run. The opt-in path ends at
  M1. Terrain splitting, loading and new road design remain future work.

## 2026-12-21 · Fire Tower corner jitter follow-up

Local change 4dd0fcf. [Comparison and method](ROAD_GENERATION_REVIEW.md#remaining-jitter-on-sloping-bends). Preserved the two source tile hashes and original survey points. No changes to suspension, steering, camera damping, launchers or private package.

* Rebuilt with the Development Editor command below. A Windows macro collided with a local name in the first compile. Renamed it and completed ten build actions including both links. MSVC 14.52 preference warning remains.
* Independent MSVC C++17 grid check on both files verified all 155,815 original vertices per file, 588 outside boundary edges, paired interior edges, winding and every deck triangle centroid. The worst of 60,744 sampled errors dropped from 8.733 to 0.118 mm.
* Same isolated offscreen test arguments as below. Blended uphill with `-FireTowerViews`, blended downhill and original terrain downhill passed 3,281 checks each, including landings, verge rejoin and crash recovery. Zero unloaded frames on the scripted traversals. Inspected matching helmet views at the Notch and summit. Planting checksum, 21 rails and 12 walls matched.
* `-FireTowerMotion -FireTowerBlend` passed 1,602 checks, and 1,604 with `-FireTowerCoarseDeck`. The Notch peak helmet step fell from 0.2055° to 0.0253°. Small increase at 4,444.5 m. Local logs, traces and comparison captures in Saved/FireTowerEngineering/Jitter.
* `Tools/VerifyRegression.ps1 -Only County60,Pitch` passed at 4dd0fcf in 70.72 s with 25 warnings per test. Report 20261222-014853-407-26996. Full suite, high-speed end-to-end ride, physical validation and subjective controller comfort not tested.

## 2026-12-21 · Fire Tower ride and roadside study

Local Development Editor experiment at 7bb6a2e. See the [independent pitch and grading comparisons](ROAD_GENERATION_REVIEW.md) for the launch matrix, control runs and reusable checks. Verified the kit manifest and both installed tile hashes. The original stayed in place. No packaging or sprint change.

* Built FireTowerPitchProbe, Smoke and RoadsideCheck outside the module with MSVC 14.52, `cl /O2 /EHsc /std:c++17 /UNDEBUG /I Source/MotorcycleSimulator`. Both tiles passed the same pitch controls, 402,173 smoke probes and 120,911 roadside samples each. Separate mesh audit checked structure support, deck, boundary and face correspondence. These stand-ins supplement the in-game checks.
* Ran `Build.bat MotorcycleSimulatorEditor Win64 Development -Project=<uproject> -WaitMutex -MaxParallelActions=4`. Fixed a shadowed Trace name after C4458. Final incremental build succeeded with four actions including compile and link. Toolchain preference and Fab dependency warnings remain.
* Ran `-game -FireTowerRide -CountyTest -RenderOffscreen -windowed -ResX=1280 -ResY=720 -nosound -unattended` with separate profiles. Early rolling tests fell on faster bends with direct bar input. Changed those test controls to normal steering intent. Normal-time original-terrain `-FireTowerMotion` runs passed 1,594 face and 1,603 corrected checks. Four `-FireTowerViews` runs passed 3,279 checks each before adding the drop test. Reviewed 84 matched stills including the hairpin, walls, shoulders, passes and overlook. No obvious voids, displaced structures or floating roots in these views.
* Final blended verification passed 3,280 checks per direction. Both 32 cm drops gave 29 airborne steps and landed at the expected slope. The scripted rider traversed the road both ways at up to 4.69 m/s. Checked edge crashes, recovery and gravel/grass rejoin. Separate `-FireTowerMotion -FireTowerSequence -benchmark -fps=30` runs passed 1,609 / 1,617 / 1,617 checks for original face / original corrected / blended corrected. Inspected moving frame comparisons and verified all 528 decoded frames of the silent half-speed review. Captures and logs remain under ignored Saved/FireTowerEngineering. Startup and screenshot stalls are excluded from normal motion measurements.
* `Tools/VerifyRegression.ps1 -Only County60,Pitch` passed at 7bb6a2e in 79.17 s. County60 exercised all 24 roads, 120 turns and six parking U-turns. Each run reported 25 editor/plugin warnings. Local report 20261222-012902-867-28308. Other regression tiers and a full high-speed human ride were not run.
* Launched the blended uphill shortcut with the existing profile. Confirmed a responsive game, uphill spawn at The Fork, manual MT-07, saved 22:00 preset, XInput connection, local recording, Audio V2 with 20 loops, night ambience and six impact layers. Initial 325 ms frame hit the catch-up cap. Four prior links and 39 sampled profile/audio files retained their hashes. Controller feel, listening and ride comfort remain for the rider. No physical validation.

## 2026-12-21 · Fire Tower local experiment

The [mountain ride](FIRE_TOWER.md) uses the supplied smoothed tile with no rebake. The archive manifest and installed copy matched. Both supplied C++17 checks ran from an ignored Windows working directory with MSVC 14.52 (`cl /O2 /EHsc /std:c++17`). Smoke passed 402,173 geometry probes. RoadsideCheck passed 93,728 off-asphalt samples of the supplied structural layout. These checks do not test Unreal collision.

Kept early failures under Saved/FireTowerReview. A monolithic support ribbon gave zero-height or missed visibility hits. Cooking in local coordinates in 96-span sections fixed the trace discrepancy. The automated rider initially stalled on the grade. It now uses rear brake and a progressive clutch release. A brief crest transfer occurred inside The Notch. Computing signed grade from both reachable patches avoids a suspension input jump at triangle boundaries. Shortened the test rider's lookahead through the hairpin. The road, drivetrain and suspension tuning are unchanged.

Local checkpoint `11ef9c3` contains the base ride. Added woodland, a visual-only horizon beyond the surveyed boundary, 21 guardrail runs, 12 retaining wall runs and a 24.7 m lookout including aerial. Reviewed the rendered approaches in both directions. Extended detailed trees, increased verge cover, added rail folds and reflectors and refined the wall joints, drainage and coping. Qualified the existing CountyPlaces tower function to resolve a unity build name collision.

Built `MotorcycleSimulatorEditor Win64 Development -WaitMutex` on UE 5.9 at `40076df` with six actions including three unity compilations and the module link. UBT warned about the newer MSVC toolchain and Fab's ToolsetRegistry dependency. No packaging, sprint change, tag or publication.

At that revision the editor ran the shortcut arguments with `-CountyTest -FireTowerViews -RenderOffscreen -windowed -ResX=1536 -ResY=864 -unattended` for both starts. Each passed 3,265 checks. Both began engine off with two loaded tires, 12 m from the respective end and 1.75 m right of center. All 88 visibility probes per run matched the contact deck within 0.001 cm across the eleven required stations. Both directions passed the off-deck queries, wheel reach and lane clearance checks. The automated low-speed rider braked near station 5,043.38 m uphill and 15.63 m downhill with no observed unloaded wheels. The separate verge exercise crossed gravel and grass before rejoining and braking. A committed crash at 3,611 m, recovery, rejected travel and Home passed. Reviewed 24 final views. Logs and captures are local under Saved/FireTowerRide/Review-40076df.

Stock `-CountyTest -PitchView` in an isolated profile passed at the same source revision with 24 roads, no mountain load and a loaded landing. No Unreal errors or ensures found in those runs. A first-frame catch-up cap appeared in the editor. Accelerated tests and screenshot stalls do not establish sustained frame rate. Full regression, high-speed mountain rides, physical controls, subjective listening and independent physical validation were not run.

Launched the local uphill shortcut fullscreen with sound enabled. Verified a responsive game window, manual MT-07, correct uphill transform, V2 local recording, 20 loops, impact audio and stereo environment initialization. Copied audio and preferences matched the existing 41 source file hashes. The regular standalone and user discovery files remain separate.

## Sprint 23 · Single personal launcher

Consolidated eight project-root links into **Flint County.lnk** for the verified Valley Store build. Preserved the prior links under ignored `LocalBuilds/Shortcuts`. SetupLocalRide reuses the active managed profile and impact option. Development and preview tools write secondary links in that subfolder.

Ran `Tools/SetupLocalRide.ps1` and verified one root link, matching executable, arguments and working directory, and 45 unchanged profile and audio file hashes. A fresh-profile lookup and an isolated SetupRiderComparison run passed. SetupImpactAudition with AfterDark and Overnight used WhatIf only. No game changes, Unreal build or interactive relaunch for this shortcut cleanup.

## Sprint 23 · E06 · Valley Store lights and overnight approval

The director approved the overnight ride and sound with two unlit standards at Valley Store. Both had cream mesh lenses without emitters in CountyDetails::ServiceYard. Revision `e43cb64` connects both to one dusk circuit and two inward-facing 16 m unshadowed pools. No movement, crash, sound or exposure changes.

- Win64 Development Editor build passed in six actions. `Tools/PackageDemo.ps1 -Verify` rechecked Editor with zero actions and built Win64 Development in five. MSVC preference and Fab dependency warnings remain. Cook reported zero errors and warnings. Package `20261221-101728-922` passed the 4,571-file archive review and rendered CountyTest landing replay.
- `Tools/VerifyHeadlights.ps1 -AfterDark -Windows <package-Windows>` passed on this revision. The prior head-on shot missed both poles. Inspected new helmet captures StoreWestLow and StoreEastLow at 10 PM. Both diffusers glow and light the parking stripes. StoreEastDayLow at noon shows an unlit lens. Logs and captures stay local. Retargeted the separate overnight shortcut after backup, preserving all arguments and the existing private profile.
- The 17 overnight checks and real-hour run below cover the preceding build. No repeat of the full suite, clock soak, personal launch or hardware ride for this fixture correction. Approved for public source release as `v0.4-after-dark-overnight`. Private recordings, profiles and launchers excluded.

## Sprint 23 · E06 overnight review · local only

Goal — preserve the Fire Tower sunset, let a day take one active hour, place the motorcycle and destinations in the same light, ease the night chorus, and make both county maps follow local time. Keep the two existing controls and all seven arrivals. No changes to rider dynamics, collision response, engine mix or user defaults.

Started clean at `071ecea`. Local work in `2a481c8` (wildlife and atlas), `8e1453e` (clock, finishes, lights and verification), `9134820` (expanded night views), `15210d5` (station capture repair). See [After Dark](AFTER_DARK.md) for the contract. Review evidence is private in `Saved/NightPolish`. The relative file names below refer to logs there.

### Build and isolation

- UE 5.9 on Windows. Regenerated only M_CountyBike with the `Tools/CreateMirrors.py -BikeFinishOnly` commandlet path. An early compile overlapped a reflected header edit. Repeated after source settled. Build.bat MotorcycleSimulatorEditor Win64 Development and MotorcycleSimulator Win64 Development succeeded. Final incremental editor run 5 actions, game 4. The toolchain reported a newer than preferred MSVC and the Fab / ToolsetRegistry dependency warning.
- `Tools/PackageDemo.ps1 -Verify` produced `Packaged/20261221-005002-147/Windows` (FinalPackage). Cook reported zero errors and warnings. Audit passed for 4,571 files. Rendered replay passed with second gear release at 30.043 mph and front load on landing. First candidate superseded after the diagnostic route correction. All final PowerShell game checks used `-Windows` and separate test saves, one instance at a time.
- `Tools/SetupImpactAudition.ps1 -Overnight` staged a new private profile from the active After Dark ride and checked 43 file hashes, including 20 engine loops and six impact layers. The original launcher, profile and private samples remain separate from this build and Git.

### Canoe Landing

- `CaptureFlintSound.ps1 -Pass Night` and `-Pass NightMissing` passed (Audio, NoOwl). 48 kHz master, 93.035 s uninterrupted parked, peak 0.11684 over the full review with zero clips. Three review cues tested owl playback, then pause and map held the step count, dawn, noon, dusk and the 80 mph pass. Missing OwlFarB exercised silence for the absent cue. Normal call scheduling is unchanged.
- Isolated 90 s, 15 linked fades. Matched gain −3.098 dB. Largest fade edge step 0.008129 against a source step of 0.033377. At the old 22.5 s period, isolated correlation −0.00102 and master left/right −0.00344 / −0.00278. Listened to old and revised sections and all 90 s in overlapping mono excerpts with listening gain. The high chirps recede against the steady water, with small lulls and no obvious looping seam or clicks. Stereo localization and the final balance still need rider review. Local stereo files at original gain in `Review`.

### Light, places and riding

- `VerifyAfterDarkSettings.ps1` (EdSettings, Settings) exercised 16 preset/cycle combinations through menus and F5, title, cancellation, migration, unrelated changes, travel, recovery, map, save/restart and both fixed overrides. Live hour 15.25085 held through map and travel and 15.25113 after recovery. Saved start remained independent.
- `VerifyWorks.ps1` passed 5,431 / 5,430 / 5,431 checks at 30 / 60 / 120 Hz. `-Views` produced 21 daytime frames and `-Views -Night` produced 31. Reviewed approaches, illuminated apron and bays, practice markings, stops, turns and incline from the helmet, and the dark river. The far side of the circle is faint under low beam. The lamps have finite ranges, no shadow maps and a 35% distance fade. No abrupt lamp loss stood out across the sampled approaches. Continuous motion and glare need a rider.
- `VerifyHeadlights.ps1` daylight and `-AfterDark` passed (DayBeam, Perf), including live braking to 17.96° peak lean in the night test. Matched `-NightBike` with and without `-OriginalFinish` (FinalBike, Original) isolated artificial sky reflection on the tank, metal and rims. Dark upright and 78° staged bike now lose the blue fill while lens and instrument lights remain. The lamp still picks out the paint and rims. Noon and early evening agree visually. EdBench covered disabled mirrors in Editor. The fallen pose isolates lighting without a physical crash.
- Uncapped 1920 × 1080, RTX 3070, DX12, TAA 100%, grass/trees/shadows 2 and 30 Hz live mirrors. Perf measures elapsed frame intervals in short stationary windows before screenshots. Mean and p95 in ms, respectively.

| Scene | Frames | Mean | p95 |
| --- | ---: | ---: | ---: |
| Wooded 6 AM | 175 | 17.17 | 22.54 |
| Wooded 6 PM | 184 | 16.42 | 21.54 |
| Wooded midnight | 255 | 11.82 | 15.34 |
| Motor Works | 305 | 9.88 | 12.80 |
| Milltown | 382 | 7.88 | 9.77 |
| Valley Store | 368 | 8.19 | 9.86 |

Dawn was 0.22 / 0.29 ms above the supplied baseline. The first package also showed 17.16 / 22.36. These differences do not isolate a cause. Dawn is over the 60 FPS budget. Night locations have headroom in these samples. No settings reduction.

### Roads and atlas

- `VerifyEveningRoutes.ps1` completed both scripted 60 Hz manual pawn rides in Editor and standalone (Trip). Batched simulation elapsed from 6 PM, aiming for 13 m/s on open road with slower junctions. Both crossed the red bridge at 96 s (6:38 PM). Hurricane Creek and Rattlesnake Cut reached JD 73 m after 6,594.6 m at 553.30 s (9:41 PM). Copper Gap and Skyline Drive reached it after 9,894.9 m at 813.33 s (11:25 PM). Both missed the sunset. The unchanged orbit crosses 0° at 252.85 s and −7° at 461.68 s. Local terrain and canopy can hide it earlier.
- First packaged `VerifyHeadlights.ps1 -Route` failed when it looked for mountain chevrons on the opening straight. Restricted that check to the original beam test, held the diagnostic pose on grades, then repeated in Editor and the final package. RouteFinal captured 30 off/low pairs at fixed pose and exposure including the earlier tower reference. Low beam adds modest pavement detail at 25.8 s, most clearly useful on the bridge rails and deck at 96 s. Central 112 × 100 px road patch at the bridge went from 58.2 to 84.1 in sampled 8-bit luma. By 3:32 on BC and 3:55 on BN the bend and edge are much easier to trace. These are visual judgments from sampled stations, without photometric calibration.
- `VerifyAtlas.ps1 -HD` passed 369 checks. `-Travel` twice logged 15 visits, 7 exits and 23 resets with the legacy files unchanged. `-HD -AfterDark` passed 100 checks, 21 captures and matching raw hashes across four presets. `VerifyAtlasQuality.ps1 -Audit -HD` passed with 27 frames. Checked night overview, intermediate and close coverage, neighboring pins, neutral roads before and after the BK / KL turn, inset, original postcards and crossings. No obvious tile seam in inspected views.

### Personal launch

The separate fullscreen `Flint County - After Dark Overnight.lnk` points directly to the packaged executable. Launch.log shows Sunrise with cycle enabled, a responsive manual MT-07 title, running audio mixer and stereo music. Closed cleanly after the check. A separate offscreen ride with a copy of that profile, title skipped and output muted, verified local engine recording=1, V2 enabled=1, all six impact clips without fallback, stereo river and all four night clips. Audible mix checks used the separate Night capture. Hardware and the personal listening test are pending.

### Last run · parked clock

`VerifyHeadlights.ps1 -Soak` on the final package, DX12 offscreen at 1080p, engine off, no audio, 30 FPS cap, no fixed time step. Independent 216,000-step test and all 25 hourly samples passed. The real elapsed readings from 6 PM were 900.029 s at midnight, 1,800.023 s at sunrise, 2,700.031 s at noon and 3,600.016 s at the return to 6 PM. Simulated elapsed at return was 3,600.017 s. No live display mismatch, speed drift or ignition detected. Verified all 25 rendered dash times after waiting 0.35 s for temporal settling. Opening and closing bridge views agree visually. No evidence of a live minute lag, so the dash calculation is unchanged. See Soak.log and the private `Review/index.html` with 98 images and two WAV files.

The 17 checks in FinalTests, personal startup and the final soak passed. Checked that no Unreal game, Editor or build test was still running. No publication or release tag.

## Sprint 23 · E06 After Dark / E08 visibility checks

Local implementation 9ab5c00 on 79dc3ce. [Operating instructions and verification contract](AFTER_DARK.md). No dynamics, gameplay bindings, existing shortcuts or original recording edits. The director approved publishing the tested source, materials, tools and documentation as `v0.4-after-dark`. All recordings, profiles and review media stay local. The approval checkpoint changes documentation only.

- Generated M_CycleSky and the two rear materials using the Unreal Python commandlet with -AllowCommandletRendering -RenderOffscreen -dx12, CreateCycleSky.py and CreateMirrors.py -RearSurfacesOnly. The initial NullRHI attempt could not compile materials. Regenerated with the renderer, then revised the generator to suppress stars until late twilight. Both original fixed sky assets remain unchanged.
- Built MotorcycleSimulatorEditor and MotorcycleSimulator Win64 Development via Build.bat -WaitMutex -MaxParallelActions=4 and Tools/PackageDemo.ps1 -Verify. Final increment had 6 Editor and 19 game actions. Cook succeeded with zero reported errors and warnings. The archive audit passed 4,571 entries. Packaged CountyTest passed release at 30.043 mph and landing with loaded front wheel. MSVC 14.52 is newer than preferred and Fab reports a ToolsetRegistry dependency warning. Startup also reported toolset registration, PSO misses and a deferred-command hitch.
- Tools/VerifyAfterDarkSettings.ps1 passed in Editor game and packaged Development, five fresh processes each. Exercised 16 applied combinations via simulated gamepad and Slate keyboard events, draft discard, unrelated apply, both v1 IDs, invalid cycle rejection, title, parked progression, pause, map, travel and recovery. The saved Sunrise and Night values relaunched at 06 and 22 after seeks to afternoon and predawn. Both fixed launch overrides held without rewriting the saved cycle.
- Tools/VerifyHeadlights.ps1 -AfterDark passed in both. The clock model checked all 24 hours at 60 Hz including wrap, noon and midnight. Inspected 1920 × 1080 helmet images, mirror darkening, Lower Bridge water, Mill Bridge, the landing counter, Skyline Drive and a moving Winchester Pike launch, turn and brake. Packaged motion reached 17.9° lean, 2.43° pitch, 6.44° bar and full braking. The diagnostic Rattlesnake Cut triplet at 556 m held camera and bias (+0.75) fixed. Low revealed the road edge and rail below the signs. High revealed arrows 44, 68 and 92 m along the curve. The fourth at 116 m was indistinct. Mean 8-bit image luma in the 92 m sign patch (9 × 11 pixels centered at 1060,316) was 2.1 / 1.9 / 50.2 for off / low / high. MeasureHeadlights.ps1 -Cases Midnight gave +89.33 far and −0.26 near high versus low. Retained existing optics and manual controls.
- Performance on the RTX 3070, DX12 offscreen, Showcase TAA 100%, mirrors 30 Hz, uncapped 1080p. Three seconds per view after 0.75 s settling, excluding screenshots. Moving shadow bias reduced the early Editor evening/dawn means from 21.84/24.86 to 17.41/18.48 ms. Final packaged results below use the refined 2.25 Ultra moving bias. These are short frame intervals, not a county-wide 60 FPS guarantee.

| View | Frames | Mean ms | p95 ms |
| --- | ---: | ---: | ---: |
| Wooded evening | 186 | 16.18 | 21.56 |
| Wooded midnight | 259 | 11.66 | 15.32 |
| Wooded dawn | 178 | 16.95 | 22.25 |
| Landing night | 325 | 9.27 | 12.21 |
| Lower Bridge dusk | 224 | 13.43 | 17.86 |
| Lower Bridge dawn | 225 | 13.38 | 17.69 |
| Midday ridge | 228 | 13.25 | 17.72 |

- Tools/CaptureFlintSound.ps1 -Pass Night in Editor game captured 70.656 s at 48 kHz stereo, peak 0.1181, zero clips, all three completed calls and two wraps. Listened across both boundaries, map return, dawn, noon, dusk and speed. The short dawn sample lacked a clear bird call so the packaged review uses 28.5 s. NightMissing completed with only OwlFarB absent. Its original wrapper expected V2 playback with the engine off. Corrected that expectation while retaining V2 playback verification for the moving run.
- SetupImpactAudition.ps1 -AfterDark created a new fullscreen shortcut and separately hash-checked 43 profile files including 20 V2 loops, six impact recordings, the original startup, river, music and all four wildlife recordings. Confirmed the personal environment wind value is 1.5. No physical controller, acoustics or real-world lighting calibration was performed.
- Packaged Tools/CaptureFlintSound.ps1 -Windows <archive-Windows> -Pass Night produced 94.93 s at 48 kHz stereo, 9,113,600 interleaved samples, peak 0.124814, zero clips. Crickets, OwlDeep, OwlFarA and OwlFarB loaded with 1,080,000 / 158,880 / 72,000 / 125,760 frames. Heard both cricket boundaries and the three scheduled calls (completion mask 14). The 28.5 s dawn segment has faint bird detail that is hard to separate from the river. Used extra playback gain for inspection only. Pause held simulation step 5811, map held 5993, and the 80 mph segment used local engine audio V2. NightMissing disabled only OwlFarB and the two other phrases completed (mask 6).
- Packaged Tools/VerifyHeadlights.ps1 -Windows <archive-Windows> also passed the existing daylight, shade, golden, dark, left, right and motion cases. Day low minus off in the middle sample was +4.98. Controller checks used simulated input. No unrelated full regression run or physical rider evaluation.
- Packaged continuous test passed at Lower Bridge. Used the -Soak scenario directly (-BeamTest -AfterDarkSoak -AfterDarkHour=18) on a separate copy of the personal profile with Audio V2 and impact files present, 1080p offscreen at 30 FPS, audio output muted for this timing test only. With the engine off, midnight arrived after 450.033 s, sunrise after 900.012 s, noon after 1,350.009 s and evening after 1,800.028 s of game and wall time. Captured 25 hourly frames. Opening and closing light matched visually. Some first-frame captures show the previous dash minute during the change. The local review page in Saved/AfterDark/Review has 39 original frames and the unamplified packaged stereo capture.
- Launched the personal fullscreen After Dark shortcut. Confirmed a responding standalone window, active audio mixer, stereo menu music, manual MT-07, title ready and legacy preset 1, cycle 0, 18:00. The original profile remains separate.

## Sprint 23 · Impact audio playtest

The director reported improved sound after riding the rebound correction at 6056372 and authorized publication of the impact audio code, tools and documentation. The verified package and test evidence are recorded below. Recordings, profiles, launchers and review media remain local. This documentation checkpoint changes no runtime behavior. Blind material recognition and physical acoustic calibration remain unverified.

## Sprint 23 · Rebound sound correction

The director heard rain-like metallic taps throughout the first impact audition. Removed the synthetic bracket, trim, panel, rim and surface resonators plus random dry debris impulses in FlintImpactVoice.h. Keep a short low thump, filtered noise, selected recordings and existing loaded drag. FlintEnvironmentDSP.h reduces small repeat attacks only, with full weight above 3.8 kJ. See [crash sound](CRASH_SOUND.md) for the listening thresholds. No changes to the solver, engine, tire chirp or controls.

Tools/PackageDemo.ps1 -Verify produced a fresh Win64 Development standalone. First VerifyRider.ps1 -Crash failed a new exact-strength check. Reproduced an optimized float difference of about 0.00000012 in an isolated renderer probe. Bypassed scaling altogether at full transfer, kept the strict check and verified exact equality. Final Editor and Game builds ran 4 and 3 actions. Cook, inventory, CountyTest and packaged CrashReview passed, including the five-rebound sequence and subsequent hard catch. Nonpreferred MSVC warning remains.

Packaged VerifyCrashFrames -Weight -Pass Sound -Mix All and CompareCrashRuns --weight matched the first audition on all 3,900 steps, loads and cue histories. 159/159 cues rendered with zero soft trims or drops and 0.408949 main peak. In the Slope window 3.73–5.80 s recorded layer starts fell from 12 to 2 and stereo RMS from −41.3 to −58.9 dBFS. Full Slope RMS changed only 0.21 dB. Overlook 2.31–4.95 s had 14 starts before and 2 after. Packaged CaptureFlintSound -Pass Slide -Impact All passed at 48 kHz, peak 0.223705, no clips and 50.062 ms pair separation. Listened to the slide and equal-gain stereo comparisons. Remaining soft scuffs and secondary landings are intentional. Human listening pending. Updated only the private audition shortcut, preserving its profile. No new film or full ride sweep in this audio-only pass.

## Sprint 23 · Local impact audition

[Design, controls and reproduction](IMPACT_AUDITION.md) · Tested source 8f4a3d3 against the existing 53737c0 checkout. The original private shortcut used the manual County Development package and active recorded V2 engine. Its contact voice was synthesized. No previous impact bank was active. Preserved both old launch files and their hashes. Compared 1,105 private and settings files with their original hashes, zero differences. The normal package contains no loose WAVs. The optional post-package script checked 39 local copies and created a separate direct fullscreen shortcut. No reference movie, reference mix or audio assets entered source control.

- Baseline · Ran native Weight Sound and Settle on the existing executable. Retained the 120 Hz loads, cues and 48 kHz stereo output. Repeated with a disposable copy of the actual player profile after checking which test flags activate it. Wind at 150%. Heard wind and engine through the camera change. No abrupt change in acoustic perspective stood out. Tire roll leaves the mix as free-body contact takes over. No separate camera or wind adjustment.
- Iteration · Auditioned the body and tire separately, shortened weak recorded tails and brought the short rubber breakaway up through the ride bed. Fixed a case-insensitive PowerShell bank variable collision in the capture helper and a test that sampled the initial volume ramp. Rebuilt and reran Editor Crash, Slide and both Weight sound routes. The final package adds two extra diagnostic wheel controls. Editor and Game differ slightly on late contacts so comparisons below use packaged against packaged.
- Build · Tools/PackageDemo.ps1 -Verify passed UE 5.9 Win64 Development Editor (9 actions), Game (8), cook, archive and rendered CountyTest. Warnings included nonpreferred MSVC, Fab/ToolsetRegistry, shader waits and deferred startup commands. No engine changes.
- Verification · Packaged VerifyRider.ps1 -Crash passed including a 44.1 kHz renderer check of transfer, mute, chirp eligibility and reset. VerifyRider.ps1 at 30/60/120 Hz and CompareCrashRuns.py --rides matched 2,760/5,520/11,040 clean samples across 22 cases with the installed ride. The separate Impact case still committed. Packaged VerifyCrashFrames.ps1 at 30/60/120 Hz passed 13 cases with all 4,860 physics samples identical across cadences via --frames.
- Playback · VerifyCrashFrames.ps1 -Weight -Pass Sound delivered 159 of 159 cues across nine scenes with no soft trim or drops. Main peak 0.423397. The 6,361 N·s wheel catch played ForkLoad and SteelLoad at the same onset. The 68 N·s control used neither. No extra attack in free flight or on the recoverable brush. Overlook, Slope and Bluff had 20, 14 and 12 recorded starts after cutoff. The separate recovered braking skid generated one tire fragment and zero strike events. No qualifying scrub on Overlook.
- CaptureFlintSound.ps1 with -Impact All passed Slide, Mix and Max with peaks 0.240366, 0.113296 and 0.153436 at 48 kHz stereo, no clips. Slide measured 4.86 s pavement, 43.41 m and 145 contacts. Pair onsets separated by 49.896 ms. Muted turf and cleared transient tails measured zero. All 11 muted Mix checks measured zero. Max includes map, travel, recovery, pause, engine kill and master mute. MissingSteel and Missing Slide runs passed with the expected individual and complete fallback. Full runs decoded all six WAVs. Independently matched their time-scaled waveforms in actual stereo captures and listened to the result. Layer times and peaks remain in the local listening report.
- Comparison · Packaged Weight Film, baseline and revised native Sound agreed on 3,900 steps including budgets, loads and cues. Overlook used the same 2,820 ticks, 4,899 events and 88 cues for all three mixes. Reused the same rendered frames and retained more than two seconds asleep. No tire event qualified there, so a second identical 540-tick skid plays with and without the chirp. Reviewed the private 49 s movie by ear and sampled the frames at each scene. Decoded 1,470 frames, stereo AAC peak 0.326263, minimum zero-lag source correlation 0.98466 per edit. No per-take gain change. Independent real-time taps reported up to 81.33 ms scheduling lateness. Natural ambience varies, including a bird call at rest in the impacts-only take. A few frames of the tumble are obscured by foliage.
- Review · Generated a shuffled blind material WAV and separate key, six extra full-mix pairs and a wheel test. The post is more apparent above wind. Several loud transients still share a sharp attack. Listening used game submix previews, without an in-room speaker test or physical controller. Driver and speaker latency unmeasured. Director approval and blind material identification pending. No physical calibration. No publication.

## Sprint 23 · Crash weight playtest

The director authorized publication of the tested changes through 4b002ff. Impacts still sound weak and hollow across materials. Keep the existing recordings and test fixtures for a follow-up with the project manager. This handoff changes documentation only. No retuning, rebuild or additional gameplay tests.

## 2026-12-20 · Sprint 23 crash weight, local review

Started from clean a18a852. Reviewed the assignment, three supplied films with sound and the previous playtest log. Retained the approved 181341-716 package, launcher copy and 1,105-file baseline digest inventory privately. No push or tag. [Crash weight](CRASH_WEIGHT.md) lists recreated stations, cause, audio routes, A/B index, limitations and repeat commands. The user’s video shows the symptoms. No exact input log was available.

- Stock Development Editor was already current (zero actions). Tools/VerifyRider.ps1 with -Crash and separately without passed before edits. Added instance metadata, 120 Hz event and budget sheets, mixer audit and road cameras. Corrected an ambiguous narrowing conversion in brush cell indexing after the first compile. Surveyed release offsets, then saved 1080p cadence, Sound and Film reference runs on b446277 with original dynamics and audio. Reviewed the full mix. Fixed lost first rail drag, generic blockers, the missing turf chassis bus and a repeating brush attack in the first revision. Replayed on identical old motion. See [audio design](CRASH_SOUND.md).
- Verified the two tire catches took energy out. Fixed excessive rigid trim loading and inspected the new trajectory. The initial mirror-only fix exposed excessive grip loading. Added shared bar limits, a direct trim-to-frame test and regression for the next real trunk contact. Added world-space impact marks, dry camera trail and overhead clearance. Review showed a momentary wheel close-up, then gaze lag when the eye escaped a trunk. Bounded the aim error on abrupt dry retractions in c484977 and added a separate developer-only long observation in e830f84.
- Development Editor Win64 built 16 actions before the last camera adjustment. Tools/VerifyRider.ps1 -Crash passed, including actual body, haptics, ignition and DSP checks. In the long bank fixture the bike was still moving on the 42% grade at the 12 s limit, while bank_drop reached sleep. Ordinary VerifyRider.ps1 passed 23 cases per rate. Tools/CompareCrashRuns.py --rides compared 22 clean cases with the stock capture, 2,760 / 5,520 / 11,040 rows identical at 30/60/120 Hz. The separate Impact case must commit and is excluded from equality.
- Tools/VerifyCrashFrames.ps1 -Rate 30, 60 and 120 completed the prior 13 cases. CompareCrashRuns --frames matched all 4,860 ticks including early recovery, return, manual kill, bridge and shore. Repeated with -Weight plus its 30 Hz -Pass Film and Sound runs. CompareCrashRuns --weight verified all 3,900 ticks, loads, budgets and accepted cue histories across all five runs. Corrected the fixed-view comparison to require a new audio generation while comparing its contents. Additional -Weight -Pass Sound -RigidTrim matched all 3,060 baseline load rows in common columns. The nine-shot camera captures and physical comparisons above precede the last aim-only correction.
- Tools/CaptureFlintSound.ps1 -Pass Slide, Mix and Max passed at 48 kHz, peaks .226713, .116257, .153436, zero clips. Reviewed private taps including starter, pull away, map, audition, return, abrasion and materials. Slide measured 4.88 s pavement, 43.41 m sliding, 145 contacts. The two injected attacks were 49.854 ms apart. Steel/wood peaks .159520/.132524 and turf body/soil solo peaks .106773/.065829. Fully muted grass, at rest and cleared transient windows had zero peak. Tools/VerifyLive.ps1 -Rate 60 -Shots passed 586 checks, 62 matched samples, maximum compared difference zero. Inspected live off-road, return and bridge screenshots.
- Tools/PackageDemo.ps1 -Verify produced Win64 Development 20261220-200605-529 (Editor 5 and game 6 actions). Cook, pak inventory and rendered CountyTest passed. Inspected the pitch frame. Warnings included nonpreferred MSVC 14.52, Fab/ToolsetRegistry dependency, invalid profiler tool list, shader waits and startup command delay. Rider log confirmed the VSM non-Nanite marking job queue overflow. No repeat in the corresponding DX12 RTX 3070 1080p 60 Hz offscreen -Weight comparisons. Editor reference / revised / packaged mean ms 16.05 / 15.02 / 15.81, p95 23.18 / 21.52 / 22.34, maximum 60.93 / 61.08 / 77.23. These are wall intervals over nine scenes including transitions. No inference of GPU speedup or a VSM fix. No graphics quality changes.
- Packaged VerifyRider -Crash passed. Cooked trunk and rail had distinct instance and sound IDs with matched controls. Cross-target exact comparison failed. Small rotation and energy differences accumulate during repeated contacts. Overlook, Slope and Bluff maxima were .0364, .0127 and .678 m respectively. All ignition transitions matched. Both rail catch ticks and normal impulses matched to the nearest N·s. No tolerance was used to claim cross-target equality.
- Packaged VerifyCrashFrames -Weight at 60 Hz and Film and Sound at 30 Hz matched all 3,900 simulation steps, loads and accepted cue histories via CompareCrashRuns --weight. Final Editor -Weight at 60 Hz also matched all five prior revised Editor runs (mean 15.59 ms, p95 21.99, max 103.83 in this repeat). Packaged -Settle extended the three shots without sound. Overlook, Slope and Bluff slept at 20.80, 8.20 and 8.99 s, zero final kinetic energy and zero exhausted sweep budgets. Drag targets ended by 20.32, 7.55 and 6.35 s. The long tail was a simulation check only.
- Packaged Sound at 150% wind delivered 159/159 cues including 116 at or after engine cut. Peak .310197 with no clips. Inferred block timing −26.67 to +11.67 ms, median −2 ms (r=.863, no absolute hardware latency measurement). Driveway tip 203 N·s, sleep .88 s. Packaged CaptureFlintSound Slide passed with peak .226709, no clips. Turf chassis and soil solos .106695 and .065836. Muted turf, cleared and at-rest windows zero. Reviewed the final film with sound, including the overhead clearance move and closely spaced bank landings. The camera can still retract quickly. Saved/Weight/Flint-County-Crash-Weight.mp4 decoded 2,130 frames at 30 fps, 48 kHz stereo, AAC peak .303344, minimum zero-lag source correlation .99535 over 15 clips.
- Tools/SetupLocalRide.ps1 -Verify passed standalone CountyTest with recorded V2 active. All 1,105 paths and SHA256 digests for personal media, tuning and settings matched before the interactive launch. No physical controller, speaker response or real motorcycle validation. The remaining approval is the director's listening and riding test. Launched Flint County.lnk on 200605-529. Rechecked the responsive window, stereo environment, local recording=1 and V2 recorded layer active in the interactive log.


## 2026-12-20 · R03b source approval

The director rode the standalone and approved publication as `v0.4-crash-physics`. The full regression suite passed 25/25 on `e48b05e`. Only the packaged test runner and documentation changed afterward. The offscreen rerun and the packaged live checks passed as recorded below. Recordings, profiles, comparison footage, launchers and builds stay local.

## 2026-12-20 · Sprint 23 R03b local ride candidate

See [the private film index, results and five-minute route](CRASH_R03B.md). Local review only. Reference source `1a1b64d`, prior standalone `20261220-153819-508`. Its executable hash and working shortcut remain under ignored `Saved/R03b/ref.txt` and `Approved.lnk`. The labels below refer to logs there. Each harness log points to its isolated run. No new player bindings or UI.

* Reproduced with UE 5.9 `Build.bat MotorcycleSimulatorEditor Win64 Development -Project=… -WaitMutex -MaxParallelActions=4` (reference up to date), `Tools/VerifyRider.ps1 -Crash` and the ordinary three-rate rider pass (Baseline-0 through 2). Retained all 14 original cases. The appendix checker failed all four water endings by 67.490–219.016 mm. Added frame and stereo capture before changing the solver (Fixture-0, Before-0/1). Corrected a local FFrame naming collision and a failed loaded-height test which had the wrong spring datum. Smoothed transient slide gain after listening to Inspect-0.
* Final-0/1 rebuilt the Development Editor in seven actions and passed all 15 crash cases, including turf. All 23 crash engine checks passed. Three loaded poses peaked at 0.000001 mm visual hub mismatch. A sleeping tipped bike still cut on tick 60. The appendix check passed on both binaries with at most 0.001 mm error including 60 post-stop ticks. See Final-1-water and PersonalB-0-water. The synchronous numerical check uses the generated voice. Sound-enabled checks below cover the real V2 bank.
* `Tools/CompareCrashRuns.py --rides` matched all fields of 19,320 samples across 22 unaffected scenarios against the approved ride (River-5, Matches.txt). Only the deliberate Impact scenario was excluded. `Tools/VerifyLive.ps1` passed 310, 586 and 1,138 checks at 30, 60 and 120 Hz with zero delta at 62 common samples (Proof-3). Inspected the 60 Hz shots. `Tools/VerifyWorks.ps1 -Rate 60` passed 5,430 checks.
* Final-2 ran `Tools/VerifyRegression.ps1 -Tier Full -Build` on e48b05e, incremental build up to date, 25/25 passed in 1,516.3 s. See `Saved/Automation/Regression/20261220-234824-843-28444/results.json`. The 1080p RTX 3070 profile recorded 10,233 frames in 120.003 s, 85.27 fps, p95 13.053 ms, maximum 33.008 ms and four cumulative caps. Nonfatal warnings included toolchain preference (MSVC 14.52), Fab, editor UI, TextureGraph and deferred console variables.
* Final-3 ran `Tools/PackageDemo.ps1 -Verify` for Win64 Development. Audit and rendered County replay passed in `Packaged/20261220-181341-716`. Inspected the pitch image. Personal-0 stopped before gameplay on an Unreal cooked static mesh assertion with NullRHI. Switched only the packaged numerical runner to offscreen DX12. PersonalB-0 passed, as did the packaged live ride at 60 Hz with 586 checks (PersonalB-3). Inspected rail, bank, return and recovery views. No game code changed after packaging.

### Cadence, contact and ignition

`Tools/VerifyCrashFrames.ps1 -Rate` and `Tools/CompareCrashRuns.py --frames` matched 4,860 ticks across 13 scenes at 30, 60 and 120 Hz within each executable, including event order, RPM and shutdown. The 30 Hz audio replays and Editor film also matched the respective physics rows. The rates are fixed game clocks, not real-time frame rate claims. Offscreen DX12 1080p RTX 3070 frame times in ms follow. The standalone had occasional long frames.

| Clock | Editor mean / p95 / max | Standalone mean / p95 / max |
| --- | --- | --- |
| 30 | 12.603 / 16.383 / 30.092 | 13.841 / 18.236 / 76.899 |
| 60 | 13.126 / 17.069 / 24.508 | 13.366 / 17.003 / 86.537 |
| 120 | 13.442 / 17.594 / 32.437 | 13.245 / 17.183 / 76.710 |

Compared 60 Hz Editor and packaged frames in ShotGap.txt. All event counts and crash, sleep, stop and ignition states agreed. The largest positional difference was 0.1061 mm. Extended numerical runs (BodyGap.txt) kept crash, stop and shutdown timing but diverged during repeated contacts. NJ first exceeded 1 mm at step 349 on turf after 347 contacts. Closing speeds differed by 0.00467 m/s. Raised bank first exceeded 1 mm at 618 with 275 vs 277 contacts. Maximum separation was 1.068 m and 0.1024 m respectively. Grounded path and rest were 24.47 m / 11.55 s and 31.90 m / 8.72 s in standalone. The extreme symmetric drop reached a 1.41 mm gap and a different final contact count. No exhausted budget. This is consistent with sensitivity to small numeric differences through repeated contact. Exact cross-build reproduction remains unresolved.

### Local listening and launch

* `Tools/CaptureFlintSound.ps1` Slide, Mix and Max passed at 48 kHz with peaks 0.104622, 0.083140 and 0.153436 and zero clips. Two injected events in one publication produced peaks 0.008288 and 0.104622, 50.292 ms apart. Packaged Slide passed at 0.080716, zero clips. Very quiet residual rustle during rocking was audible in amplified isolation. Reviewed the actual sound-enabled packaged rail replay with V2 active (PersonalB-2, mix peak 0.107709, maximum reported lateness 62.67 ms).
* Private `Saved/R03b/Before.mp4` (21 s) and `After.mp4` (47 s) use matched 720p30 pictures and a separate synchronized 48 kHz stereo game capture. Captions use trace data. Inspected rendered scenes and listened to selected original, revised and encoded passages. Estimated first strike timing was within a frame in the reviewed samples, not sample-locked. Revised film decoded to 1,410 frames with AAC peak 0.123840 and zero-lag source correlations 0.99894–0.99994 near checkpoints. See After.mp4.log. No recordings or footage added to source control.
* `Tools/SetupLocalRide.ps1 -Verify` passed on the new Windows package. The local recording, V2 layer, score and river were present. The earlier ride refreshed its session snapshot on exit. Named presets, wind preference and recordings were unchanged. Launched the console-free personal Flint County shortcut in fullscreen. The window responded and the title and stereo music loaded. No physical validation. Impact damage cutoff remains disabled pending reliable failure criteria.

## 2026-12-20 · Rider Experience 2.0 source approval

The director rode the personal standalone and approved public source publication as `v0.4-rider-experience-2`. Commit `ef0256a` records the implementation tested in the working tree on `697a2e6`. Full passed 25/25 before the commit. Only documentation changed after that test. The source milestone includes the original peripheral material and local reproduction tools. Recordings, preferences, shortcuts, captures and packaged builds stay local.

## 2026-12-20 · Rider Experience 2.0 · local only

Starting point 697a2e6, clean main. The director requested uncommitted local review. See [tuning and measurements](RIDER_EXPERIENCE_2.md). Added the separate posture spring, shared airflow model, wind DSP, supported front contact response, optional graphics pass and Development comparison tools. Existing dynamics, motor output, recording banks and mix defaults stay in place.

* Win64 Development Editor via Build.bat MotorcycleSimulatorEditor Win64 Development -WaitMutex -MaxParallelActions=4 and the project path. The integration build compiled and linked in 16 actions. Full's subsequent build was incremental. Existing Fab dependency, MSVC preference, editor widget, TextureGraph and non-target SDK diagnostics remain. Shader preloads produced startup waits.
* Ran Tools/VerifyRider.ps1 in New and Previous at 30/60/120 Hz, Original at 60 Hz, the edge-enabled run at 60 Hz and -Crash. All passed. Tools/CompareRider.py matched 20,370 physical samples across the three rates and all 5,820 in the final edge-enabled check. Initial gravel replay entered loose ground without exiting. Corrected the yard fixture start and verified the transition. Inspected the two landings, pull, high-speed posture and overrun through matched -Film frames and compared -Film -Edges at speed.
* Tools/CaptureFlintSound.ps1 with WindPrevious, Wind, FilmPrevious, Film, Mix, Max and Fallback. Increased the highway body after the first wind audition. The final Wind run used 48 kHz stereo, local V2, peak 0.117 and no clips. Mix, Max and Fallback peaks were 0.083, 0.153 and 0.148 with zero clips. Auditioned isolated, full and encoded samples. Both 750-frame soundtrack replays match the common columns of the corresponding image traces. The revised traces also match byte for byte. Maximum reported mixer scheduling lateness 20 ms. Decoded the paired 688-frame and 128-frame videos with audio. Keep these under ignored Saved/RiderExperience2.
* Tools/VerifyRider.ps1 -EdgeProfile, RTX 3070, DX12, Showcase 1920×1080, offscreen, no VSync. After warmup, 2,400 frame intervals each. Mean wall frame time 13.351 ms off and 13.421 on. Average of segment p95s 18.218 and 18.257 ms. This is a small observed difference in the complete frame, not an isolated GPU measurement. Kept the effect optional and off. Inspected the F5 capture from VerifyCounty.ps1 -Graphics -Quality Showcase. VerifyExperience.ps1 -HD passed 30 initial and 1,374 reload checks.
* VerifyLive.ps1 -Rate 60 passed 555 checks with 62 matched samples. VerifyWorks.ps1 -Rate 60 passed 5,430. VerifyRegression.ps1 -Tier Full passed 25/25 in 1,422.88 s. Report Saved/Automation/Regression/20261220-211436-220-26048/results.json. The three sustained High profile passes measured 88.52, 88.43 and 88.47 fps on this system.
* Tools/PackageDemo.ps1 -Verify built the Win64 Development game in 16 actions. Cook reported no errors or warnings. Archive audit passed 4,569 files, no private audio. Reviewed the rendered pitch replay at Packaged/20261220-153819-508. Packaged Previous and edge-enabled New matched all 5,820 physical rows at 60 Hz. Physical accuracy, comfort and hardware use remain unvalidated.

* Packaged VerifyExperience.ps1 -HD passed 30 initial and 1,419 reload checks in the isolated fallback profile. CaptureFlintSound.ps1 -Pass Wind used the local V2 bank, peak 0.129, 48 kHz stereo, no clips. Auditioned posture and acceleration. At fixed 100 mph the side component fell 12.69 dB and overall wind RMS fell 1.23 dB when tucked. SetupLocalRide.ps1 -Verify confirmed recording=1 and V2 recorded layer active in the personal profile. SetupRiderComparison.ps1 verified three comparison links. All 1,105 checked personal audio, settings, calibration and tuning files matched pre-work hashes. No commit or publication.

## 2026-12-20 · Rider experience source release

The director authorized GitHub publication as `v0.4-rider-experience` after local handoff. The release retains the tested code from `2a56999` and the Full regression evidence from `bf48ba0`. Only documentation changed after that run. Personal media, profiles, shortcut files, captures and packaged builds stay local.

## 2026-12-20 · The rider experience · Local comparison

Kept the original on `codex/rider-original-3fcef6a`. Tested the changes on `codex/rider-experience` at `bf48ba0` with source from `2a56999`. Local only. [Morning review, A/B measurements, footage and remaining limits](RIDER_EXPERIENCE_REVIEW.md) · [Tuning](RIDER_MOTION.md) · [Crash investigation](CRASH_PHYSICS_REVIEW.md).

**Development failures and fixes.** The first collision replay ended before contact at 60 Hz and the test session bypassed interactive camera behavior. Exercised the live path and allowed five seconds for contact. The original film harness advanced after the camera tick. Discarded the partial sequence from evaluation, advanced before camera update and checked camera manager position against the helmet to within 1 mm per capture. Review also exposed a possible snap on drive inhibition and pause. Fresh inhibited coasting now retains pressure. Pause holds the eye and clears momentum. Added regression assertions and reran original and revised tests. No changes to the drive, crash or audio models.

**Development Editor on Windows.** UE 5.9 Build.bat MotorcycleSimulatorEditor Win64 Development with the project argument, -WaitMutex and -MaxParallelActions=4 passed 17 actions on the corrected build. The full suite rebuilt three unity files and linked in six actions. The following commands ran serially from Tools. Logs are under Saved/RiderExperienceReview, including Aligned, Acceptance and Personal.

- VerifyRider.ps1 and -Original passed 18 cases per mode at 30/60/120 Hz with pause, manual look, rear look, simulated lost input, recovery and travel checks. Synthetic RiderHapticsTest passed 3,171 checks. The final Editor traces New-20261220-004919-707 and Original-20261220-005050-283 agreed on the physical fields for 15,750 paired rows. The -Film runs with and without -Original produced 822 PNGs each. Inspected corrected paired frames, obtained independent review and decoded both full-size clips and the comparison end to end. VerifyRider.ps1 -Crash recorded 8,576 rows across 14 initial states.
- VerifyLive.ps1 -Rate 60 -Shots passed 555 checks and the screenshot count check. VerifyWorks.ps1 -Rate 60 passed 5,430 checks.
- VerifyRegression.ps1 -Tier Full passed 25/25 in 1,457.54 seconds at a clean revision. See Saved/Automation/Regression/20261220-065424-901-16808/results.json. VerifyCounty.ps1 -Profile -Quality Showcase ran before and after the change. The 1080p Showcase average moved from 72.45 to 73.26 FPS. Maximum revised p95 was 18.727 ms. See the comparison for individual passes, spikes and High results.

**Standalone.** PackageDemo.ps1 -Verify reported zero additional Editor actions, six game build actions, successful cook, 4,567 archive entries checked and a rendered County pass. Inspected the packaged wheel-lift image. Against Packaged/20261220-012619-610/Windows, VerifyRider.ps1 -Rate 60 in both modes matched on 4,500 paired physical samples. VerifyLive.ps1 and VerifyWorks.ps1 at 60 Hz repeated the Editor counts. VerifyAtlas.ps1 -Travel passed both runs with 15 visits, seven exits and 23 resets each. VerifyExperience.ps1 -HD passed 30 and 1,392 checks.

SetupLocalRide.ps1 -Verify passed the muted mixer replay with local recording=1, V2 enabled=1 and the recorded layer active. SetupRiderComparison.ps1 saved and read back both shortcuts. The same 1,105 files in the checked audio, County, controller and tuning folders retained their hashes before interactive launch. Launched the new shortcut's target with its exact options. The responding 1920 × 1080 client covered the monitor at (0,0), title ready, headphone output initialized and menu music loaded. Left it at the title. No live ignition or human listening check in this session.

**Warnings and limits.** Fab dependency and nonpreferred compiler warnings, missing non-Windows SDK messages, editor widget registration, shader preload waits, deferred command time and startup catch-up warnings remain. No measured post-warmup catch-up increase in either revised long profile. Camera cadence tests are fixed-time replays. Physical motors, hot unplug, OS focus changes, comfort and final creative approval remain for hands-on testing. No tag or remote publication.

## 2026-12-19 · Fullscreen launch and Motor Works pause follow-up

Approved for GitHub as `v0.4-fullscreen-and-pause`. Interactive FlintCounty.cmd and the two personal shortcuts request fullscreen. The two offscreen verification runs retain 1600 × 900. No engine or gameplay changes in the display update.

Tools/PackageDemo.ps1 -Verify reported both Win64 Development targets up to date (zero compile actions). Package 20261219-225726-145 passed archive review (4,567 files) and rendered County replay. Tools/SetupLocalRide.ps1 -Verify passed the personal replay with local recording=1 and the V2 recorded layer active. Checked both shortcut arguments. Launched Flint County.lnk and confirmed title readiness and a responding 1920 × 1080 client at (0,0), matching the monitor bounds. The Editor shortcut and other display configurations were not run interactively. See below for the pause regression results.

## 2026-12-19 · Motor Works · standard pause menu

Local review b989eb8 removes Restart test, its submenu, prompts and remembered pose. No separate input binding existed. Standard recovery prefers the clear apron. The five marked starts remain available to the automated replay. The destination, site and riding model are unchanged.

- Built MotorcycleSimulatorEditor Win64 Development with Build.bat (11 actions). Tools/VerifyWorks.ps1 passed at 30, 60 and 120 Hz with 5,431 / 5,430 / 5,431 checks. Verified nine identical pause rows and default focus inside and outside the yard, controller cancellation, held throttle gating, recovery after impact and from the pause menu, and keyboard Return to Start. Inspected WorksPause at 60 Hz in both builds.
- Tools/VerifyRegression.ps1 -Only Input,County60,Experience,Atlas,Travel -Build passed the incremental build check and all five selected cases (265.53 s, report 20261220-043009-070-13356). Warnings included Fab dependencies, nonpreferred compiler, editor widget registration, plugin and TextureGraph messages, deferred graphics commands and ride catch-up caps. Full and physical controller checks were not rerun. Menu inputs were simulated.
- Tools/PackageDemo.ps1 -Verify produced Win64 Development 20261219-223434-933 (editor up to date, game six actions). Archive review passed for 4,567 files and the rendered County replay passed. Against its Windows folder, VerifyWorks.ps1 -Rate 60 passed 5,430 checks. VerifyAtlas.ps1 -Travel passed both runs with 15 visits, seven exits and 23 resets each. SetupLocalRide.ps1 -Verify passed. All 1,105 surveyed local media and profile hashes matched before interactive launch.
- Launched the personal standalone with the one-time -MotorWorksReview flag. Live log confirmed workshop arrival at (230, 621) m facing north, local recording=1 and V2 enabled=1. Normal launcher startup is unchanged.

## 2026-12-19 · Flint River Motor Works · source approval

The director approved public source publication as `v0.4-flint-river-motor-works` after local review. The tested source and runtime atlas match f49fec9. Later changes only record verification and approval. The Windows package, personal recordings, profiles, launchers and review captures remain local. Physical controller testing is still open.

## 2026-12-19 · Flint River Motor Works · local review

**Final verification on f49fec9** · Local only. UE 5.9 Win64 Development Editor rebuilt in nine actions before the final survey. Full's incremental build was a separate up-to-date check.

- Standalone VerifyAtlas -HD passed 369 checks, including rejected travel. Both -Travel passes completed 15 arrivals, seven powered exits and 23 resets. The local 48-frame gallery includes the restart panel, map previews, arrival and rejection. CaptureFlintSound -Pass Ride recorded a 48 kHz game submix with the personal engine, score and river. Peak 0.141737, RMS 0.014137, zero clips. SetupLocalRide -Verify passed with 20 loops and an active recorded layer. Compared 1,105 private file hashes against the original manifest before interactive launch. Zero changes.
- Used the verified personal shortcut target, working directory and arguments plus -MotorWorksReview for this process only. Interactive D3D SM6 window responding. Realtek headphones active. The log recorded inspection arrival accepted=1, pose (230,621,0.96) m at −90°, local recording=1, V2 enabled=1 and stereo river. An initial 75 ms frame hit the ride catch-up cap. Player listening, handling and physical controller validation remain pending.

- Ran Tools/BakeCountyAtlas.ps1 twice without reuse. Final inventory matched the catalog of 1,214 JPEGs including seven new captures. VerifyAtlas -HD passed all 369 checks again and VerifyAtlasQuality -Audit -HD converged in all 27 views. Inspected overview, separate nearby pins, postcard, approach, roof, map paint, rejection banner and inset.
- Tools/VerifyCounty.ps1 -Profile -Quality Showcase, RTX 3070, DX12, 1920 × 1080 offscreen. Pre-work timed climbs 74.21 / 74.11 / 74.05 FPS, p95 18.509 / 18.511 / 18.527 ms. Final 74.90 / 74.69 / 75.07 FPS, p95 18.334 / 18.511 / 18.287 ms. Logged working memory rose from roughly 4,751 to 4,824 MB. These runs measure the existing County climb only.
- Tools/VerifyRegression.ps1 -Tier Full on clean f49fec9 passed 25/25 in 1,438.73 seconds. Report Saved/Automation/Regression/20261220-034505-582-17640/results.json. Covered 24 roads, 120 ridden turns, six public U-turns, 48 tour legs, 156 menu assertions, input, tuning and prior motion paths. High measured 90.10 / 89.96 / 90.37 FPS, p95 12.382 / 12.379 / 12.319 ms. Warnings included Fab/ToolsetRegistry metadata, unavailable non-Windows SDKs, shader preload, startup commands and capped initial catch-up. Both profiles held cappedTotal at 4 throughout.
- Tools/PackageDemo.ps1 -Verify built Windows Development 20261219-220904-687. Archive review passed on 4,567 entries. Rendered replay passed. VerifyWorks -Windows with -Rate 60 passed 5,404 checks, the river loop covered 1,038.28 m and the stop left 85.808 m. Both -Views runs passed with 21 captures each. Inspected the adjusted gravel sign and paired day and Golden Hour screenshots. Open Saved/Works/MotorWorks.html locally. Physical pad, analog controls and rider approval remain open.

Started from f7900f98 on a separate branch. [Field guide, survey, dimensions and test commands](MOTOR_WORKS.md). Checkpoint 0b38f85 joins the KL apron to the service yard. Road topology, the existing six bays, motorcycle equations, device bindings, settings and audio sources are unchanged. Local captures and private files remain outside Git.

- UE 5.9 Win64 Development Editor. Build.bat with -WaitMutex -MaxParallelActions=4. Fixed C2668 in the verification probe using explicit FVector extents. The first integrated test exposed missing visibility support in the combined ribbon. Splitting the query-only yard component fixed the trace and seventh arrival. A free coast at 4 m/s found a crest fall on natural ground east of the shoulder. Extended the flat grass and eased the grade. No change to handling or crash thresholds.
- Tools/VerifyWorks.ps1 on the manual coupled County pawn at 30, 60 and 120 Hz passed 5,405 / 5,404 / 5,405 assertions. Extra paused frame for the 60 Hz menu capture changes the repeated frame count. Each pass checked 4,675 clear deck points, largest measured elevation discrepancy under 0.001 mm at those samples, highest sampled underlying soil −0.080 m, measured rise 3 m in the constant 60 m. Tire material changed independently in both directions across gravel boundaries, minimum grip 0.66. Grass returned 0.40.
- Fixed starting poses and normalized simulated bar, clutch, brake and throttle inputs. The rider steered the live pawn from both sides of Mill Bridge Road, back out, through a U-turn in Bay 02, full circles in each direction, creep, loose strip, 304 m grade route, 1,038 m river route and a grass loop. No corrections during passes. Tested wall impact, local recovery, public exit, session memory, all five starts and held RT. Captures under Saved/Automation/Works/880ad0e558d04e1b96eb7eefc8114e91.
- Separate seeded coast with clutch in. Ramped front to 58% and rear to 23% over 250 ms from the first sample past the finish. Entry 26.15–26.16 m/s. Stop positions Y 205.977 / 205.808 / 205.898 m leave at least 85.8 m to the turnaround. Both 5 m/s grade holds recorded zero drift to five decimals. This is a repeatable simulation check with ideal reaction time.
- Tools/VerifyLive.ps1 passed 293 / 555 / 1,078 checks. All 62 compared samples matched across rates. Tools/VerifyAtlas.ps1 -Travel ran twice with 15 arrivals, seven exits and 23 resets per run. The workshop launch reached 28.24 m. The two legacy visit files were unchanged. The initial -HD atlas run passed 369 checks and -Endurance -Quick completed seven visits, seven recoveries and one climb with peaks of 55 entries and four jobs. The 30-minute soak was not run.
- Inspected the actual day and Golden Hour views with -Views and -Views -GoldenHour. Iterations corrected sign orientation and visibility, bay light, grass edges and directional guidance. The 21 views in 808877cdfc8245b5a63081ca982edf06 and f55fa1a1a8d44711a2b17f569b9340c4 include the garage, road, gate, clearances and aerial views. Then moved the gravel sign 4 m farther into view, adjusted atlas labels and omitted subpixel roof seams during the map survey.

## Sprint 23 · cockpit and controller publication

The director approved the QoL source milestone `v0.4-county-player-polish` for the public repository. It includes the controller and cockpit work at 5dcb5c3, the notes display adjustment at 67441ce and the verification record at cb5de64. The approval update changes documentation only. Personal recordings, profiles, launchers, screenshots and standalone builds stay local.

## Sprint 23 · local controller and cockpit review

Starting point 38e3e35. The [player polish checklist](PLAYER_POLISH.md) covers the six feature areas and the handoff. Source checkpoint 5dcb5c3 changes menu navigation, presentation, the atlas and graphics settings. Simulation and sound rendering stay with their previous owners. No publication. The first Win64 Development Editor build completed 34 actions including a link. The next completed 16 actions. MSVC 14.52 is newer than preferred and Fab reports a missing dependency declaration.

- Ran `Tools/VerifyRegression.ps1 -Tier Full` at 5dcb5c3. All 25 checks passed in 1428.91 s. Report in `Saved/Automation/Regression/20261220-020039-317-4968/results.json`. Startup warnings included TextureGraph, ModelContextProtocol and EditorDataStorageUI. Some rendered fixtures reported deferred commands and the existing eight-step catch-up cap. The four Editor profile runs measured 91.36, 88.19, 88.28 and 88.32 fps. The cap count stayed at three across those passes. These are local profile results.
- `Tools/VerifyExperience.ps1 -HD` with the optional personal bank selector passed 172 menu checks, 30 main checks and 1,406 reload checks. The default Full configuration passed 156 menu checks. Mouse hit tests ran on the menu and sound controls. The tuning replay checked 49 fields, a paused 18.52 km/h ride with 0.000 cm drift, import validation and repossession.
- Ran `Tools/VerifyAtlas.ps1 -HD` and `-Travel`. The 324 atlas checks include 99 release checks and 13 rejected-trip and retry checks. Both travel processes passed. No fresh history files appeared and two existing files retained identical hashes and timestamps.
- Inspected the rendered title, first in-game loading frames, clean ride, icons under two exposures, F3 and hidden HUD, pause, input guides, atlas and nested settings. Shortened sparse detail cards and added note paging. The 1920×1080 and 1280×720 fallback probes passed 37 checks each plus field and cockpit checks. The latter disabled TSR and live mirrors. Live Ultra scheduled 0.03333334 s, disabled mirrors scheduled zero. These checks inject inputs and HUD events. They do not test a physical controller or record the asynchronous MoviePlayer layer.

- Editor `Tools/VerifyCounty.ps1 -Graphics -Quality Showcase` and the `-NoTSR -ReloadGraphics` variant passed, including the TAA fallback. `Tools/VerifyLive.ps1 -Rate 60` passed 555 checks. After Full, 67441ce refined the notes capacity and text range display. The Win64 Development Editor rebuild completed four actions. Repeated `Tools/VerifyPolish.ps1` at 1280×720 and 2560×1080 in Editor and 1920×1080 packaged, 37 checks and 33 frames each. Full was not repeated after this display-only change.
- `Tools/PackageDemo.ps1 -Verify` produced Windows Development 20261219-203145-311. Six game build actions, Editor already up to date, 4,566 archived files checked, rendered replay passed. Non-Windows SDK discovery was unavailable. With `-Windows` pointing to this archive, `VerifyExperience.ps1 -HD` with the personal V2 bank passed 172 menu, 30 main and 1,418 restart checks including a saved exhaust gain of 1.05. `VerifyAtlas.ps1 -HD` passed 324 checks. Both `-Travel` runs passed 13 arrivals, six exits and 20 resets each with zero new visit files and both legacy files unchanged.
- Packaged `CaptureFlintSound.ps1` Ride and Mix recorded 48 kHz stereo with the local starter, V2 enabled, 20 loops, music and river loaded. Ride measured 50.39 s and −17.35 dBFS peak. Mix measured 50.99 s and −21.60 dBFS peak. Neither clipped. Reviewed downmixed excerpts of startup, acceleration, pause, atlas, return to riding and all nine previews. Every channel got louder from 100% to 200%, settled to silence at 0% and allowed the score to return on leaving preview. Local recordings in `Saved/AudioReview/20261219-203400-403-Ride` and `20261219-203503-272-Mix`.

- Packaged `VerifyLive.ps1 -Rate 60` passed 555 checks with zero failures. `SetupLocalRide.ps1 -Verify` confirmed local recording=1, V2 enabled, 20 loops, recorded layer active, music and river present, and CountyTest passed. Before interactive startup, all 1,105 inventoried personal files matched the pre-test SHA-256 manifests by path and content. The managed shortcut targets 20261219-203145-311 directly. Started it with personal audio and no console. Confirmed a responsive game window, title ready, Realtek headphones selected and stereo title music loaded. The log reported graphics PSO cache misses. No physical controller, USB disconnect, actual write fault or second GPU trial. Director listening and riding review pending.

## Environment mixer and pavement sound · source publication

After listening to the revised crash sound, the director authorized `v0.4-environment-mix` for the public repository. The milestone includes the mixer at a97fb68, verification at 9416d73 and the pavement audio fix and replay at d7b7f3c. The publication update changes documentation only. Recordings, music, captures, profiles, launchers and packaged builds stay local.

## 2026-12-19 · Pavement crash sound

The rider reported a tinny patter during road wipeouts. Added `Tools/CaptureFlintSound.ps1 -Pass Slide` to the isolated submix review. This starts a 22 m/s fall on AB with only Impacts and scrapes audible. After seeding the roll and wheel speeds the live simulation runs normally. In the baseline recording, the patter continued while new contact events were below the threshold for another hit. The hard scrape modulated bright noise with about 49 random spikes per second. Separate impact synthesis added two ringing partials and a delayed second attack.

Replaced the spikes with filtered friction and a finer abrasive layer, both fading with speed. Gave the hard hit a single damped attack. A first listening pass was too diffuse, so the final mix restores some abrasive texture and smooths short gaps in support. Hard barrier scrapes share this path. No changes to physics, the engine voice, the grass mix controls or saved levels.

- Built MotorcycleSimulatorEditor Win64 Development via Build.bat and captured baseline, first and final revisions. The final incremental build ran four actions. MSVC preference and Fab dependency warnings remain. `Tools/PackageDemo.ps1 -Verify` built the game in five actions after a current Editor prerequisite. Non-Windows SDK notices remained. Win64 Development 20261219-185848-559 passed the 4,566-entry archive review and rendered County replay.
- Listened to the three Editor captures and the packaged replay. Each baseline and final fall covered 39.87 m with 29 contact serials and 3.02 s of supported asphalt sliding. At 48 kHz, 0.5–2.5 s after the fall marker, left-channel RMS was −41.30 dBFS before, −51.95 in the revised Editor and −51.98 packaged. No clipping or settled sound before the fall or at rest on the isolated bus. The local comparison uses the same +13 dB listening gain on each five-second section.
- Local C++ channel isolation checks passed at 44.1 and 48 kHz. Four 200-second overlap tests with synthetic and recorded water and 60 Hz updates had zero clipped samples and silent mute recovery.
- On the new package, `CaptureFlintSound.ps1 -Pass Mix` passed with zero clips and eleven silent windows. Listened to the impact preview at both gains and score return. `VerifyLive.ps1 -Rate 60` passed 555 checks and matched 62 motion samples exactly. `SetupLocalRide.ps1 -Verify` confirmed local ignition, V2 playback and County replay, then updated the personal shortcut. The current profile, bank selection and private audio copies matched their references. Full was not repeated for this sound fix. Rider listening pending. Local only.

## 2026-12-19 · Local environment mixer and surface sound

Reviewed the consolidated patch against the clean public base 6252200. `git apply --check` succeeded and the consolidated patch applied directly. Kept work on a separate local branch. Checkpoint a97fb68 covers nine saved levels, a separate preview renderer, live menu controls, surface-aware sound and a [main-submix replay](FLINT_AUDIO.md#private-listening-verification). The crash model reports contact surface for audio. Steering, impact forces, recorded engine processing, ride bindings and atlas logic are unchanged. Saved music including zero wins over the new 30% default.

### Integration fixes and isolated tests

- Gave preview its own score envelope and held the score down through direct resume. Tested rapid reversals, return, loop position and silence with local C++ fixtures at 32, 44.1, 48 and 96 kHz. Fixed stale gain on wake from hard mute when a channel was silenced in the same update. Replayed individual layers with recorded and synthetic water at 44.1 and 48 kHz and 30, 60 and 120 Hz updates. Equal input at 200% doubled solo samples. Settled muted previews were silent.
- A forced 20-minute overlap of loud environment layers and repeated impacts produced four full-scale excursions in 115,200,000 samples, peak 1.05236. Added a linked stereo soft knee only above 0.8 on the environment path. Repeated the 48 kHz stress run with zero clips, peak 0.89408. This is a synthetic overload test, separate from game captures.
- In isolated 48 kHz fixtures, wind RMS changed from −36.47 to −49.26 dBFS, pavement from −39.89 to −45.03, scrub from −37.05 to −47.55 and grass from −34.94 to −40.73. These are test levels, not acoustic calibration.

### Win64 Development verification

- UE 5.9 `Tools/VerifyRegression.ps1 -Tier Full` passed 25/25 in 1,446.48 s, including the incremental Editor build, controls, manual shift, wheel, balance, county 30/60/120, tour, atlas, travel, original menu layout, views and profile. Report under `Saved/Automation/Regression/20261219-235231-135-27676`. Warnings included Fab dependencies, nonpreferred MSVC, editor widget registrations, delayed console commands and capped catch-up on long rendered frames.
- `Tools/VerifyManual.ps1 -Rate 60 -AudioV2 -CompareSession <private-copy>` passed both loops and 1,858 trace samples. The 1,246,400-sample comparison reported active V2 recordings, identical ignition and bypass, peak 0.5754.
- Editor `Tools/VerifyExperience.ps1 -HD -AudioV2Session <selected>` passed 141 menu checks, 28 riding checks and 1,290 follow-up checks. The original menu passed 127 checks in Full. Exercised injected keyboard, controller and viewport mouse input, save and reload, legacy levels, isolated reset and cancellation, simulated focus loss and disconnect. Inspected the 1080p mixer. `Tools/VerifyLive.ps1` passed 293, 555 and 1,078 checks at 30/60/120 Hz. Each matched 62 reference motion samples with zero maximum component difference.
- Ran `Tools/CaptureFlintSound.ps1` with `-Pass Mix` and `-Pass Ride` using the Editor game at 48 kHz. Final captures peaked at −21.60 and −18.03 dBFS respectively. All 32 paused markers stayed at step 416. Eleven settled silence windows were exactly zero. Heard the score dip and return, distinct rolling and sliding sounds, recorded starter, quick map reversal, river and verge.
- `Tools/PackageDemo.ps1 -Verify` produced Windows Development 20261219-182620-027. The packaging Editor prerequisite was current, then the game ran five actions including the link. Missing non-Windows SDK notices did not block the Win64 build. The 4,566-entry archive audit and rendered silent County replay passed. No private audio paths or files appeared in the inventory.

### Packaged sound check

Repeated `Tools/CaptureFlintSound.ps1 -Windows <archive>/Windows -Pass <pass>` with sound enabled, separate profiles and the 48 kHz stereo game output. Inspected unmodified float samples and listened to downmixed excerpts with additional listening gain. No clipped or nonfinite samples across the four captures. The V2 ride reported local ignition, 20 loops, active recorded playback, river and the 9,216,000-frame score.

| Pass | Seconds | Peak dBFS | Observation |
| --- | ---: | ---: | --- |
| Mix | 50.99 | −21.51 | All nine rows louder at 200% than 100%. Nine mute tails, Environment mute and direct resume after the gesture all measured zero. Step 419 throughout 32 pause markers. |
| Ride | 50.39 | −17.77 | Recorded start, pull-away, map and pause reversals, travel, river, engine-off coast, recovery and restart. |
| Max | 50.39 | −16.28 | All groups full and environmental levels doubled. Engine remained audible. |
| Fallback | 50.39 | −16.52 | No private bank, ignition recording, river or score. Map feedback remained audible. |

Master mute tails were exactly zero in the three ride passes. No persistent hiss, abrupt score cut or music leak was apparent in the reviewed passages. Gravel is conspicuous when doubled. Rider approval on the actual playback device, physical pad, unplug and desktop focus changes remain open.

With the same Windows directory, ran `VerifyExperience.ps1 -HD` with and without the V2 session. Both exercised viewport clicks and wheel input, passed 141 and 127 menu checks respectively, and reloaded the changed Wind level across processes. Inspected the packaged 1080p mixer. `VerifyAtlas.ps1 -HD` passed 312 checks and `-Travel` covered 13 visits and six exits. `VerifyLive.ps1 -Rate 60` passed 555 checks and matched 62 fixed samples exactly. Ran `SetupLocalRide.ps1 -Verify` twice with the remembered bank. Both replays passed with the local recording and active V2 layers. Confirmed unchanged player profile and selection hashes and matching ignition, score and river copies. Launched the updated personal shortcut with audio enabled. The window responded and the log confirmed the title, headphone device and stereo score. No tag or push.

## Flint County sound · source publication

The director lifted the local publication hold for the tested source at 5b0507d and the listening report at b75c612. The milestone is `v0.4-flint-county-audio`. The public repository includes code, tools and documentation. The soundtrack, recorded bank, river recording, profiles, listening page and Windows builds remain local. No runtime changes since the [sound verification](FLINT_AUDIO.md).

## 2026-12-19 · Flint County sound · local Sprint 23 follow-up

Worked from cd23d1d on a local branch. Reviewed the assignment, stereo reference, starter patch and local material. Kept the original 192 s Ambient 1 master, the engine source media, the approved V2 blend and F3-only HUD. Kept the previous Windows package and a copy of its personal shortcut. No changes to ride dynamics, controller assignments, graphics or map artwork. No publication. [Signal flow, media and replay recipe](FLINT_AUDIO.md).

### Implementation and listening

Local checkpoint 5b0507d separates interactive scene release from emergency silence in MotorcyclePawn and EngineVoice. The final filter includes the recorded layer. Added FlintMenuWave, FlintEnvironment and FlintCueWave, outcome-based atlas events, optional Music and retained Environment levels, legacy profile coverage, allowlisted personal setup and an isolated main-submix capture tool. Actual water is an 18.30 s edit of three clean stretches with 950 ms overlaps. Kept music and the test kit outside Content. The supplied MP3 is reference only.

First offscreen capture failed the output check even with active generators. The unfocused app was silent. Applied au.DisableAppVolume only in the capture process and corrected the scripted ignition rearm after kill. Listened to the resulting Editor recording, reduced loose-surface brightness, varied call timing on recovery, balanced light clicks against the music and recaptured. Auditioned all twelve isolated menu designs and the environmental fixture. Reviewed the packaged stereo capture in short downmixed listening excerpts, including a matched direct-map comparison and selected maximum and missing-media excerpts. Physical stereo placement, real controller unplug, desktop focus changes and extended rider listening still need human review.

### Build and regression evidence

- Win64 Development with UE 5.9. Generated headers for all three new waves in Editor and Game. Editor rebuilds included a final six actions in `Tools/VerifyRegression.ps1 -Tier Full` on clean 5b0507d. All 25 checks passed in 1,454.59 s, including `VerifyManual.ps1 -Rate 60`, input flush, County 30/60/120, Atlas, Travel, Experience and profiling. No inference about unmuted frame cost from this suite.
- `VerifyManual.ps1 -Rate 60 -AudioV2 -CompareSession <private bank copy>` passed 1,858 trace samples and 16,081 model steps. Recorded contribution 1, loops 20, peak blend 0.820, ignition and bypass identical. V2 hold tests across 44.1/48 kHz and 30/60/120 updates measured high-band changes of −21.46 to −17.89 dB, worst peak 0.9271, zero clips. Per 48 kHz case, 47,520 recovered samples matched the dry reference and 31,200 silent samples equaled zero. Retained hard pause test. This test preceded the final legacy-profile test addition.
- Standalone C++17 tests, MSVC /UNDEBUG. Score loop wrap, cursor hold, mute and 180 reversals passed at 32/44.1/48/96 kHz. The 48 kHz two-tone check gave −38.54 dB at 6 kHz relative to 160 Hz. This is accelerated rendering of a full loop. Environment tests used 44.1/48 kHz at 30/60/120. At 48 kHz and 60 Hz forest measured −50.2 dBFS RMS, water −45.7, pavement −43.9, gravel −38.8 and grass −40.4. Hard mute and paused tails were zero. Cue tests exercised 12 designs through six slots and burst/mute at both rates.
- Editor `VerifyExperience.ps1 -HD` with and without `-AudioV2Session` passed including reload and legacy music default. Menu assertions 71 and 57 respectively. `VerifyAtlas.ps1 -HD` passed 312 checks with 115 cue requests, three departures, one rejection and two arrivals. Separate `-HD -Travel` passed 13 visits and six exits. `VerifyLive.ps1` passed 293/555/1,078 checks at 30/60/120 with 62 matching samples and zero maximum component difference. Simulated disconnect, held input, return to title, crash and recovery are automated.
- `PackageDemo.ps1 -Verify` produced Development Windows 20261219-170241-567. Editor recheck ran zero actions, Game compiled and linked in six. Audited 4,566 inventory entries, no private files. Rendered County release and landing passed. Existing Fab ToolsetRegistry, newer MSVC, editor widget and graphics console warnings and unavailable non-Windows SDK diagnostics remain. No software or engine modifications.

### Non-muted packaged output

`CaptureFlintSound.ps1 -Windows <Windows> -Pass <pass>` recorded four 50.389 s, 48 kHz stereo runs from the real game. Sample measurements precede any review gain. Each file ended with a full second of bitwise zero after Master mute.

| Pass | Peak dBFS | RMS dBFS | Clipped frames |
| --- | ---: | ---: | ---: |
| Before · same recorded engine, prior hard mute recreated | −17.20 | −37.92 | 0 |
| Ride · personal media, default levels | −17.46 | −34.88 | 0 |
| Max · all groups 100% | −16.28 | −33.79 | 0 |
| Fallback · no private media | −16.95 | −37.43 | 0 |

Ride loaded the local startup, V2 bank and active layer, stereo score and river. At 20 mph and 4,364 rpm the direct map held step 1,117 across the full interaction. Pause through map and back held 1,281. Kill in pause returned at step 3,185 with zero rpm. Fallback had no recording, score or river asset. Synthetic motor, water and cues remained audible. Two independently timed game runs measured −31.92 and −31.87 LUFS integrated. Fixed gains of +8.92 and +8.87 dB yielded −23.0 LUFS each. Verified unchanged float data in the original-level WAV. Headless Edge decoded all five review files, sought to the map, switched mixes in place and verified exclusive playback. Keep the private page, its audio and personal IDs under ignored storage.

### Personal standalone handoff

Repeated `VerifyExperience.ps1 -HD -Windows <Windows>` in both layouts including V2 reload, `VerifyAtlas.ps1 -HD -Windows <Windows>` (312 checks) and the separate travel replay (13 visits and six exits). All passed. Ran `SetupLocalRide.ps1 -Windows <Windows> -Verify` twice without supplying a bank. Both reported score and river present, local starter, V2 enabled, 20 loops and active recorded playback. Confirmed matching hashes for score, river and startup across Editor and standalone profiles. A muted setup replay verifies wiring separately from the listening evidence above.

Launched the personal Windows shortcut target and arguments with no mute or diagnostic flags. Verified a responding game window, Realtek headphones as output, ready title and 9,216,000 stereo score frames loaded. Did not advance the title. To roll back this session, close the new game and use the saved personal shortcut in the private extraction folder. It still targets 20261219-154934-704. Keep both package directories. Await director listening before publication.

## Standalone MT-07 Audio V2 and Flint County HUD

The director approved the revised sound and requested public source publication. Personal setup now remembers the selected V2 bank outside the package. Only the startup WAV, numbered loops, two stationary mechanical clips and manifest are copied into the existing private profile. The original audio remains in place. The standalone has its own six mix controls. The standard distribution runs without private files. Both left HUD sections move to F3 on County rides. The map keeps its overlaid labels and loses the entire footer. Brief input, crash and wheel alerts remain separate.

Tools/PackageDemo.ps1 -Verify built Win64 Development Editor and Game, cooked, audited and ran the rendered County replay. Initial builds took 12 and 11 actions. Existing Fab dependency, newer MSVC and unavailable non-Windows SDK warnings. A first packaged menu check failed at 105% with a stored float of 1.05000007. Round the menu step once from double precision, compare with 0.000001 tolerance and check profile isolation separately. After rebuilding in five and four actions, Tools/VerifyExperience.ps1 -HD -Windows with -AudioV2Session passed 59 menu, 28 first run and 491 reload checks. Reload reported 1.05. This test uses a separate profile without recordings and exercised fallback. Inspected Ride21Ride at 1080p and CountyPitch19 at 900p with F3.

Tools/SetupLocalRide.ps1 -Verify passed with -AudioV2Session, then again on the next package without specifying the bank. Verified matching hashes for 23 bank files and the startup WAV. The offscreen real-time replay logged local recording=1, V2 enabled=1, 20 loops and a recorded layer contribution from the audio callback. Muted output, no physical controller or loudspeaker acceptance, no Full suite or independent physics validation.

Tools/VerifyAtlas.ps1 -Windows <package> -HD first failed the simultaneous gesture at phase 14, then sustained pan at phase 22. A live pad sent conflicting axis samples during scripted holds. Used the existing controller replay guard only during those test holds, keeping the movement thresholds and live riding inputs unchanged. The only source edits after the successful settings reload were in AtlasVerification.cpp.

Final Windows Development package 20261219-154934-704 rebuilt in four Editor and three Game actions. The archive passed the 4,566-file audit and County replay. Atlas passed 263 checks, with 85 input release checks and 17 retry checks reported separately. Zoom moved from 0.402 to 0.778 with 24 conflicts isolated. Sustained pan covered 3,352.81 m with zero simulation steps. Inspected Atlas22Minimap at 1080p and CountyPitch19 at 900p. The left panels appear only in F3, with the map frame ending at the imagery in both views. Setup verified the remembered bank and recorded layer again, then updated the personal shortcut. Public scope covers source, scripts and documentation only.

## Local Audio V2 · exhaust and shifting follow-up

Reduced pitched content in the depth control, separated the event slider from combustion transients and reduced stationary shift and lever gains by about 16 dB. Moving shifts and releases no longer start either recording. Corrected a shared voice decoder bug that allowed five lever bits to inflate the load during clutch pulls. No simulation or saved mix changes.

Build.bat MotorcycleSimulatorEditor Win64 Development -WaitMutex succeeded in 10 actions and four more after a second listening pass. Existing MSVC version and Fab dependency warnings. Tools/VerifyManual.ps1 -Rate 60 -AudioV2 -CompareSession with fresh local banks passed both times. The default path also passed. Each reported 1858 samples over two cycles with zero losses. Linux SDK unavailable. Prior automation WAVs and private startup WAV retained their hashes.

The final 48 kHz generator check compared events at 200% with events muted. Audio was sample-identical at −0.3, 0.05, 13.4 and 30 m/s including return to rest. Stationary default event peak difference 0.02972. Lever isolation, bypass, ignition, 20-loop coverage, six controls and limiter checks passed. The depth filter measured −0.18 dB at 100 Hz, −11.55 at 420 and −17.51 at 600. Listened to the prior mix and both revisions. The first still had an audible rising tone. After adding a tracking cut, 100 ms measurements of the eighth harmonic at 8.9, 9.9 and 12.5 s were about 11, 12 and 14 dB below the prior V2 render. These are offline measurements at default settings. Live speaker and rider evaluation, full regression and packaging not run. Local only.

## Local MT-07 Audio V2 · full-range listening preview

Separate Development Editor preview on the local listening branch. Original launchers, package, wind removal, simulation inputs and dynamics retained. The private bank uses seven pull loops, six overrun loops, six unloaded loops, one light-drive approximation and two isolated mechanical events. Retained the original startup, idle and shutdown. Replaced two noisy upper overrun candidates during audition. After listening to the first 18-loop render, added low unloaded and higher overrun material and refined light-drive sensitivity and high-RPM balance. RPM, load and timbre are provisional. Steady notes can repeat, and high-RPM overrun near the limiter relies on synthesis.

Build.bat MotorcycleSimulatorEditor Win64 Development -WaitMutex succeeded in 11 incremental actions plus four after refinement. Existing Fab dependency and newer MSVC warnings, unavailable non-Windows SDKs. Tools/VerifyManual.ps1 -Rate 60 passed on the default path, with -AudioV2 -CompareSession and separately with a copy of the prior preview bank. Each reported 1,858 samples in two cycles with no failures or losses. Preserved automation audio before reruns. Standard regression WAVs and both previous unadjusted preview renders retained their hashes. Original ZIP and startup WAV hashes also unchanged.

Final A/B used a single ideal-road manual drivetrain, 120 Hz simulation and 60 Hz updates to the actual voice generators. Each exported 1,246,400 mono frames at 48 kHz. Startup, idle, kill and bypass comparisons passed before listening adjustments. Peak 10,009.8 RPM with 11 cuts and 50 cut frames, minimum cut-frame RMS 0.150. Six individual gain probes changed RMS by 0.0139–0.1276. Separate neutral, drive and overrun probes exercised 2,500 through 10,000 RPM in 250 RPM increments. Recorded contribution required through 9,200 for overrun and through 10,000 otherwise. Matched listening copies measured −20.0 LUFS each and −7.5 / −7.7 dBTP using fixed gain and short file-edge fades. Checked loop seams and listened to the exports. Muted local browser test decoded both tracks, switched and sought to the limiter.

Tools/VerifyExperience.ps1 -HD -AudioV2Session passed the 58 menu checks and reported 28 first-pass and 471 reload checks. Inspected the 1080p menu and confirmed a separate test exhaust value of 105% persisted. Offscreen muted CountyTest with the preview shortcut arguments loaded the private recording and 20 loops and passed. These runtime checks verify loading and automated controls. Physical controller and live-speaker listening were not tested. No full suite, packaging, uploads or publication. Keep all source media, cues, settings, shortcut and listening outputs local.

## MT-07 listening experiment · private Editor preview

Local listening work after Sprint 23. The default ride, wind removal, player settings, normal launchers and package remain unchanged. Personal media, sample banks, analyses, comparison renders, traces and the separate shortcut stay in ignored storage. Original archive and four-second voice hashes rechecked unchanged.

Analyzed both channels in overlapping windows and listened through all takes. The preview uses three pitch-aligned loops with overlapped ends. A short plateau approximates light drive. RPM estimates follow multiple harmonics of a two-revolution cycle. No synchronized throttle or tachometer evidence. The first comparison crossed out of the recorded range before lift. Narrowed the test ride to keep overlap at lift and adjusted pull and overrun levels. Repetition at steady speed remains a listening risk.

Built MotorcycleSimulatorEditor Win64 Development with Build.bat -WaitMutex (five incremental actions, then four after refinement). Existing Fab dependency, newer MSVC and non-Windows SDK warnings. On the final build, Tools/VerifyManual.ps1 -Rate 60 with and without -CompareSession passed two loops, 1,858 samples, zero failures or losses per run. Preserved previous automation audio. Voice, coast, preview and ignition WAV hashes were unchanged. The fourth-gear test rendered the two voices from one trace with 60 updates/s and 538,400 mono frames each at 48 kHz. A separate start, idle and kill check matched exactly. Delivered files measured -20.0 LUFS each with peaks below -4 dBTP after fixed gain and short endpoint fades. Checked loop joins, listened to both renders and verified all 24 player durations and the A/B switch position in muted Edge.

Offscreen Development Editor CountyTest with -PitchView -MT07Preview -MT07Session=<identifier> -muteaudio -AudioMixer passed and logged the original voice plus three loops. Listening was to exports. Live hardware listening, full suite and packaging were not run for this private experiment.

## Sprint 23 publication

The director authorized a public GitHub push after local playtesting. The `v0.4-live-crashes` milestone includes the cockpit and wind follow-up below. The earlier local-only notes describe the original delivery. Reviewed the five outgoing commits through ff17db7 for credentials, personal files, generated output and third-party assets. Only project source, documentation and the live verification script changed. This release note and status update change no runtime code. The personal recording and packaged build stay local.

## 2026-12-19 — Sprint 23 follow-up · Cockpit trails and wind

**Defects and scope.** The reported 13:51 Hurricane Creek frame came from a Golden Hour session at 100% TAA. Its log showed EngineVoice local recording=1. Sprint 21 had introduced an eight-second filtered random wind loop independent of speed, engine or weather. Removed the generator and its audio component entirely at the director's request. Hid the unused Environment volume row but retained the saved player field. Menu sounds, recording and engine synthesis are unchanged. No listening test of the user's device. The wind loop was active during testing. We cannot identify every sound heard on the player’s device.

Sprint 23 had used TeleportPhysics on every supported and rigid transform. UE 5.9 records those moves as primitive teleports in renderer velocity history. LiveMotion now uses continuous transforms for the two integrated paths. Keep the original explicit obstacle sweeps, physics equations and timing, plus real teleports for recovery and travel. No renderer settings or engine files changed.

**Evidence.** Test revision 06866af. Ran the Development Editor and packaged game on /Game/Maps/FlintBend with -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -CountyTest -LiveTest -LiveCockpit -LiveShots -GoldenHour -UseFixedTimeStep -FPS=60 -unattended -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -dx12 -muteaudio -AudioMixer using separate -UserDir profiles. The fixture coasts from a seeded 32 m/s on BC, captures at step 240 (66 mph, X 564.362 Y −73.050 Z 2.185 m), then holds the exact same pose for one second to let TAA settle. Look for Live23_40 and Live23_41 in Saved/Automation/QA23/{CockpitBefore,CockpitAfter,CockpitWindows}/Saved/Screenshots. Inspected captures. Original title and ride each retained the wind component. Revised checks counted zero active plain procedural waves before input and after the menu cue. Engine audio uses a separate class.

Mean absolute moving-versus-held RGB differences in 8-bit channel units, Editor before / after / Windows, were 11.552 / 1.900 / 1.918 for the dash (810,602 to 1110,730 exclusive), 6.638 / 2.375 / 2.375 for the left lever (453,708 to 748,810) and 9.800 / 2.033 / 2.037 for the tank (800,967 to 1120,1070). These are image comparisons for one view. Road textures around thin edges and mirror contents can still differ in motion.

**Checks.** Incremental MotorcycleSimulatorEditor Win64 Development build succeeded with 11 actions. Tools/PackageDemo.ps1 -Verify built Windows Development 20261219-135910-460, audited 4,566 files and passed the packaged pitch replay. Existing Fab, ToolsetRegistry, nonpreferred compiler and other platform SDK warnings remain. Tools/VerifyLive.ps1 -Rate 60 -Shots against that package passed 555 checks. All 77 selected trace and transition lines in Saved/Automation/QA23/7448d2622b754e19aa617f3751b09046/60/QA.log matched the previous packaged 60 Hz replay in 7630b7d1a2ff414e846b910819cb60f6/60.

Tools/VerifyExperience.ps1 -HD -Windows .\Packaged\20261219-135910-460\Windows passed the 1080p controller, menu and lighting replay (499 checks, isolated profile without a recording). Tools/SetupLocalRide.ps1 -Verify updated the local shortcuts. Personal standalone CountyTest passed with EngineVoice local recording=1 in AudioCheck-e7a2b70162bc4850aa8f22b234aecc1d.log. Confirmed the standalone shortcut targets this build and the Player.json hash is unchanged. Targeted regression only. Full suite, physical controller and audible playback on the rider’s setup were not retested. Local only.

## 2026-12-19 — Sprint 23 · Keep the ride alive

Local only. Protected b835631 on codex/pre-sprint23. Implementation e7ca3e0. Tested candidate 74def7d, documentation follows. Traced the old County invalid-position stop, batch cancellation, blocked drive reset, pawn gate, unsupported timeout and destructive roll and pitch handling. Only the coupled manual County ride now uses the live-motion path. See [ownership](ARCHITECTURE.md#county-motion-ownership--sprint-23), [assumptions](PHYSICS_SPEC.md#sprint-23--live-county-motion) and [manual routes](CURRENT_SPRINT.md#two-rides-to-try). No real motorcycle validation.

**Implementation.** The surface and obstacle pass shares contact geometry across graphics profiles and registered 24,860 static proxies in the rendered Showcase test. Main trunks, hedgerows, major rocks, store, pumps, parked equipment, guide sign posts, tower footings, bridge and guardrail elements block. Thin fences, small foliage, minor rubble, distant canopy and some decorative geometry remain permeable. Riding still uses an upright sweep. The body, grip and impact approximations need calibration. Paved recovery candidates exclude wheel loss, slipping, blocked or invalid states. No changes to recordings, traffic, rider models, control layout or new roads.

**Editor.** Built MotorcycleSimulatorEditor Win64 Development using Build.bat with -WaitMutex -MaxParallelActions=4. The first integration caught an in-progress obstacle declaration, and the expanded test initially shadowed a member. Both corrected. The candidate incremental build ran 11 actions including compile and link. Warnings include Fab/ToolsetRegistry, compiler preference and editor widget registration. Isolated DX12 offscreen tests ran serially.

**Focused test.** Tools/VerifyLive.ps1 -Shots, 1600×900 Showcase under Saved/Automation/QA23/687cbf3ad7b5441b9203f9b6b523f8c0. 293/555/1078 assertions at 30/60/120 game frames per second. Counts depend on the number of frames checked. All 62 sampled step times and XYZ, slide and impact values agreed at logged precision within the 0.02 unit tolerances. Each 0.5 s sample in the matched runs landed on the same 120 Hz step. Inspected rendered captures including the first passing excursion under QA23/Meadow. Screenshot suffixes give the fixed-step number followed by the Unreal image serial. Early captures taken on the same frame as the next test reset missed the bike. Moved those requests earlier and inspected the replacements.

The two 8.7 m/s Winchester Pike runs took the same path before the turn. At 0.5 s grip was 0.67 front and 0.96 rear. At 3 s both runs were 8.19 m left of center, with 1,247/1,353 N on grass and 0.40 grip each. Gentle steering kept both tires outside for the full 3–6 s window and returned to pavement at 5.07 m/s by 12 s. Hard steering at 3 s produced front/rear slip angles −0.240/−0.023 rad at 4 s and utilization 1.00/0.99. Roll transfer preserved 7.395 m/s and −0.223 m/s lateral speed. At 4.5 s it was still moving at 6.236 m/s. First sampled sleep at 7 s, supported slide 7.0387 m, peak normal impact 3.3835 m/s. Position (−869.4504, −11.8537, 0.2333) m remained unchanged through step 2644, with a separate 10 s transform check. The first exploratory right turn instead hit a tree and settled later than the fixture expected. I moved the matched maneuver to an open grass strip, reduced artificial roll support when tire demand exceeds capacity and retained the tree blockers.

Standing tip traveled 0.149 m on support. A 15 m/s tip retained 12.53 m/s at 0.4 s. At the bridge, 14 m/s at 5° retained 13.39 m/s after 1.2 s. At 37° peak impact was 8.42 m/s and slide 5.17 m, with no through-rail passage. A seeded 3.6 m/s vertical pulse reached about 0.64 m above nominal height and returned upright at 11.97 m/s. Each of AB, EF, KL and SF carried the bike over 140 m. A seeded drop on the 0.369 rise/run Skyline Drive bank (D 175 m, 35 m left) lost about 10 m elevation and traveled 19.02 m on support by 4 s. The first bank search expected a steeper grade than the sampled corridor contained. I expanded the search and measured the actual slope. Below the deck the bike reached deep water, with no road snap. A separate field approach picked up Cotton Bottom Road despite a different prior road ID.

Pause and map held both transform and step count. Confirmed travel cleared the sliding body. Recovery via Y mid-slide with RT held and after rest, held R from water, explicit kill in map, pad loss and reconnect, look after a fall, and the out-of-bounds fallback passed. Automated devices, seeded approach speeds and a synthetic crest are software checks only. Real controller, private listening, worst-case scenery contact, display pacing on other PCs and rider comfort remain manual checks.

**Regression.** Tools/VerifyRegression.ps1 -Only County60 -Build passed during integration. Tools/VerifyRegression.ps1 -Tier Full -Build passed 25/25 in 1402.63 s with clean 74def7d, incremental build up to date with zero compile actions. See Saved/Automation/Regression/20261219-190248-313-10140/results.json and sibling logs. Preserved historical mode checks. County completed 120 junction turns, six parking U-turns and 24 discoveries/reloads per cadence. The 60 Hz uphill/downhill replay stopped in first gear with the engine running. Playback covered starts, shifts, braking, lean and stall. Tour completed 48 legs, 99,940.3 m, peak elevation 199 m and max path error 0.598 m. Atlas 263 checks and travel 13 visits, six exits.

**PL09.** RTX 3070 1080p High measured 88.03/87.86/87.94 FPS over three 120 s passes, p95 12.654/12.685/12.668 ms and worst 33.517 ms. Profile startup capped three frames, discarding 108 steps (0.90 s). Warm phase executed 51,658 requested steps with zero discards. Atlas logged a separate 104 ms capped frame. Sustained performance met target. Hitches remain possible.

**Standalone.** Tools/PackageDemo.ps1 -Verify built and linked Win64 Development, cooked and reviewed 4,566 files, then passed the rendered replay in Packaged/20261219-132620-250/Audit. Non-Windows SDK setup warnings remain. Tools/VerifyLive.ps1 -Windows <archive>/Windows -Rate 60 -Shots passed 555 checks, 28 screenshots in Saved/Automation/QA23/7630b7d1a2ff414e846b910819cb60f6/60. Among 77 trace and transition lines compared with the editor, one bank sample differed by 0.0001 m in Y and Z. VerifyExperience.ps1 -HD and VerifyAtlas.ps1 -HD -Travel with the same Windows argument passed player, lighting, settings reload, travel and discovery persistence. Isolated profiles intentionally use synthesized audio.

**Local handoff.** Tools/SetupLocalRide.ps1 -Verify checked WAV equality outside the archive, rewired the two direct project shortcuts, logged EngineVoice local recording=1, released at 30.05 mph in second and confirmed loaded touchdown after 145.5 mm front lift. See LocalBuilds/FlintCounty/Saved/AudioCheck-de74c64c656a4f28a138c4499ea738ed.log. Both shortcut targets reached title ready offscreen with isolated profiles (QA23/Title and QA23/EditorMenu). The first Editor probe included -unattended, which explicitly disables the title, and was repeated without it. No audible listening check. Kept the older package and private WAV intact. No remote changes.

## 2026-12-19 — Sprint 22.1 · Reliability and aerial quality

Completed locally under the overnight instructions. The director then authorized publishing the reviewed commits and `v0.4-atlas-reliability` tag to the public repository. Recovery branch `codex/pre-sprint22-1` protects 755a526. The original 1,214 images also remain in ignored QA storage. Final tested source **5993512** includes the runtime fixes at fb74082, art at 1caf2c5, and the soak at 87013dd. Documentation followed verification. No changes to road geometry, lighting, rider mappings, dynamics, brakes, engine, profiles or audio assets. Personal audio, saves, captures and the packaged executable remain local.

### Reproduction and correction

Used Win64 Development Editor, offscreen DX12, isolated CountyTest / AtlasTest profiles and instrumented baseline probes. The 1080p default focus cases exactly reproduced the six estimated demands. Parents, visible cells and neighbors competed for the same 47 reusable slots. Three views kept evicting, decoding and uploading with no input. Fire Tower, Milltown, Lookout Dam and all 900p views did settle. With the [revised tile policy](COUNTY_ATLAS.md), the idle count was zero for **every** sweep view, including all six at each of three zooms, overview, four crossings and confirmation. The budget stays at 54 total entries, four jobs and two uploads per poll.

| Focus | 1080p demand before → after | Uploads during one stationary second | First complete after, ms | 900p demand before → after |
| --- | --- | --- | --- | --- |
| Valley Store | 52 → 42 | 196 → 0 | 147.52 | 24 → 20 |
| Fire Tower | 40 → 30 | 0 → 0 | 78.83 | 20 → 16 |
| Canoe Landing | 55 → 42 | 194 → 0 | 46.93 | 29 → 25 |
| Old Mill | 55 → 42 | 196 → 0 | 11.51 | 29 → 25 |
| Milltown | 45 → 35 | 0 → 0 | 27.67 | 24 → 20 |
| Lookout Dam | 45 → 35 | 0 → 0 | 57.99 | 24 → 20 |

Across each 24-view sweep, 1080p requests fell from 1,853 to 429 and evictions from 1,810 to 386. At 900p requests fell from 385 to 301 and evictions from 342 to 258. Final sweep pairs had 135,264 hits / 1,622 misses at 1080p and 128,055 / 986 at 900p. A lookup miss may already be queued. Matched final views had no incomplete frames or pending jobs in the idle sample. First complete ranged from 8.73 to 147.52 ms at 1080p and 9.29 to 61.42 ms at 900p. Times depend on cache history. Peak nominal image storage stayed 123.45 MiB. Whole-process sampled peaks were 4,876 → 4,954 MiB at 1080p and 4,860 → 4,884 MiB at 900p. The separate final `Tools/VerifyAtlasQuality.ps1 -Audit -HD` sweep passed all 24 captures.

- Reviewed the rendered pairs, including six bays, all cards, field and hill views, water, bridges and confirmation. Used `Tools/BakeCountyAtlas.ps1 -ReuseSurvey` to replace directional water streaks with irregular currents, vary crop rows and soften dense canopy shadows. Added contrast behind the selected name. Checked transition, rejection and inset frames. No obvious seams or misplaced routes in sampled views. This is still an illustrated summer survey. Local gallery, raw sweeps and Stationary.csv are under Saved/Automation/QA221.
- Six of 31 initial release assertions failed on preheld LB, A, combined remap, focus and reconnect paths. Ride-side button state was cleared before menu ownership transferred. Premature rearm reproduced. Actual unintended clutch or brake actuation did not. Triggers and stick alone passed the original focused run. Preserve held mapped buttons through Pause and Map, track the initial reconnect poll and require release. Kill, ignition and neutral checks remain in place.
- With a physical bay obstacle, the original UI protected the bike but retained two keys, stick magnitude 1.02 and trigger commands 0.84/0.30. Departure had ignored releases. Rejection now clears navigation, retains progress and pose, displays the parking error and accepts a subsequent valid choice. With an isolated read-only save, two roads remained in memory and only one on disk even after permission returned. Windows now replaces a full snapshot from a sibling temp file, retaining prior credit and retrying without another discovery. Confirmed two on disk after retry. Permanent failure remains a risk.
- Reviewed input, pause, disconnect, recovery, discovery, image lifetime, lighting, recorded voice and obsolete store routing. No active store navigation found. No additional reproducible gameplay regression in those checks. One logical pad remains the supported case.

### Endurance and performance

`Tools/VerifyAtlasQuality.ps1 -Endurance -Quick` passed seven trips and one short climb. `-Endurance` on the 87013dd implementation ran **1,884.28 real seconds** on Windows 11, Ryzen 7 5700G, RTX 3070 and 32 GB. Native 1080p High, muted mixer, uncapped DX12 Editor game, atlas anisotropy and sharpening, no timed screenshots. Verified 121 arrivals and recoveries, 33 starts, 12 climbs and 16,542 m with the inset. The test alternates input types and includes deliberate kill and rearm. The driver resets to Copper Gap before each climb. The later harness isolation is disabled for endurance.

| Segment | Frames | FPS | Slowest 1% FPS | p95 / p99 / max ms | Mean game / render / GPU ms |
| --- | ---: | ---: | ---: | --- | --- |
| All | 171,389 | 90.96 | 72.18 | 12.675 / 13.177 / 38.547 | 3.400 / 10.989 / 10.412 |
| Map | 35,765 | 97.72 | 76.01 | 11.828 / 12.454 / 33.226 | 3.141 / 10.228 / 9.645 |
| Riding | 109,922 | 87.23 | 71.80 | 12.814 / 13.270 / 38.547 | 3.635 / 11.459 / 10.885 |

One interval exceeded 33.33 ms, none exceeded 50 ms. Sampled working set after five minutes was 4,630–4,696 MiB. First and last ten warm samples averaged 4,648 and 4,671 MiB. Startup peak 5,128 MiB. RHI streaming and nonstreaming samples held at 246.39 and 1,183.61 MiB after warmup. Peak cache 54, peak jobs four, 25,786 accepted decodes and uploads, 25,732 evictions, no pending jobs at finish. No timed loading warning, error or unexpected package flush found in the log. This duration cannot rule out a slow leak.

### Final regression

The pilot compiler caught a shadowed local name, corrected before testing. First Full on 87013dd passed 24/25. An intermittent 900p release test saw steering go neutral. Unreal forwards even small changed XInput values. Instrumented reruns saw actual raw 0.0251 during simulated 0.884 steering. The original failed frame was not instrumented. Isolated live axes only for those scripted release and rejection holds, kept assertions and repeated the analog sequence ten times. The 900p and 1080p probes counted 32 and 23 conflicting samples. Both passed 263 checks, including 85 release and 17 retry checks.

Final Win64 Development Editor build compiled and linked in seven actions. `Tools/VerifyRegression.ps1 -Tier Full -Build` on clean 5993512 passed **25/25** in 1,408.30 s, manifest 20261219-085839-414-6220. Its incremental build was already up to date. The earlier failing run is 20261219-083043-978-24116. Final Full included travel restart, Atlas, Experience and the following three native 1080p High 120-second profile passes after warmup.

| Pass | Sprint 22 → now FPS | p95 ms | Peak ms | Working MiB | CSV mean game / render / GPU ms |
| --- | --- | --- | --- | --- | --- |
| 1 | 88.59 → 87.46 | 12.815 | 32.105 | 4,387 | 3.815 / 11.429 / 10.838 |
| 2 | 88.70 → 87.40 | 12.864 | 30.873 | 4,386 | 3.812 / 11.437 / 10.847 |
| 3 | 88.69 → 87.44 | 12.754 | 32.312 | 4,389 | 3.782 / 11.431 / 10.841 |

Mean 87.43 vs 88.66 FPS at a1414b9 (about 1.4% lower). The earlier Full predates the late Sprint 22 inset change. The difference cannot be assigned to one change. Rendering remains the main cost. Two catch-up caps were already counted at warmup and did not increase. Warnings included Fab dependency metadata, nonpreferred MSVC, editor data storage, TextureGraph, MCP notice, deferred console commands, startup catch-up and the intentional discovery fault. No changes to visual quality or fixed step.

### Windows Development

`Tools/PackageDemo.ps1 -Verify` built and linked the game, cooked, archived 4,566 files including 1,214 atlas entries, and passed the packaged replay. Non-Windows SDK setup messages during cook were unrelated to Win64. Local archive 20261219-032218-663. For the Windows folder ran `VerifyAtlas.ps1 -Windows` with and without `-HD`, then both with `-Travel`. Each resolution passed 263 atlas checks, 13 visits, six powered exits and restart with one credited road. Showcase 1080p / 900p first HUD 11.74 / 10.84 ms, rapid pan p95 11.02 / 10.06 ms, inset 1.146 / 1.375 texels per pixel. Brief post-travel helmet p95 was 18.00 / 16.29 ms, above a 60 FPS frame budget at 1080p Showcase.

Packaged `VerifyExperience.ps1 -Windows … -HD` passed session and reload, including menu, light and motion checks. `VerifyHeadlights.ps1 -Windows …` passed 18 matched views and the moving beam test. Observed lighting wall deltas +0.37 ms low and +0.39 ms high against off in the session probe. `Tools/SetupLocalRide.ps1 -Verify` confirmed the private WAV matches the preserved original, logged local recording=1 and passed muted replay. No private audio in the archive. Verified both project-root GUI shortcuts and no separate Desktop copies. The standalone shortcut executable and ride flags reached title ready with a disposable user directory, muted offscreen rendering and timed exit. Also inspected the packaged title capture. Tests exited. No physical pad, real focus switching, subjective audio, human riding or physical accuracy validation.

## 2026-12-19 — Sprint 22 · Riding minimap detail

**Defect and acceptance.** A 770 m crop of the 8 m/px overview supplied only 96.25 source pixels for the 336 px HUD at 1080p. Keep the projection, contrast and road overlays, show at least one source pixel per settled display pixel at start and after travel, and retain bounded streaming. In d2ac787, the inset requests local 2 or 1 m/px tiles and a 128 m margin. The overview remains available during jumps. No optics, input or physics edits.

**Evidence.** Development Editor Win64 built in seven actions, with the existing Fab dependency and nonpreferred compiler warnings. Tools/VerifyAtlas.ps1 -HD passed 158 checks. Tools/PackageDemo.ps1 -Verify built the Development game in five actions (Editor already current), cooked and checked 4,566 files, then passed the rendered replay. Unavailable non-Windows SDK diagnostics persisted. Repeated VerifyAtlas with -Windows against 20261219-012225-260 at 1920 × 1080 and 1600 × 900. Both passed 158/158, with 1.146 and 1.375 source pixels per display pixel respectively at Fire Tower, 54 cached entries and zero pending. Matched standalone Valley Store and tower crops showed separate fields, buildings and tree crowns in place of blurred patches. Tools/SetupLocalRide.ps1 -Verify refreshed the managed shortcuts and passed private ignition and landing with recording=1. Did not repeat the entire Full suite or a physical controller ride for this HUD fix.

**Publication.** The director confirmed public visibility and authorized the pending Sprint 21 headlights, Sprint 22 and inset correction. Clarified AGENTS.md. Checked the public destination, remote base 90c01be, historical file lists, content provenance and credentials. Private audio, saves, personal shortcuts and diagnostic captures remain local.

## 2026-12-19 — Sprint 22 · Flint County from Above

**Scope.** Local recovery point 632e131 includes four headlight commits beyond 90c01be. Implemented at a1414b9. Replaced the grid and store directions with an [offline atlas](COUNTY_ATLAS.md), riding inset, postcard previews and deliberate travel to six lots. Removed G, the route tables and gold sign highlights. Home, N, R, the 24 roads, player settings, local recording contract, mechanical model, optics and lighting controls remain. No traffic. Used the supplied concept as art direction. The coordinates and parking geometry come from this build.

**Art and revisions.** Ran Tools/BakeCountyAtlas.ps1 with the installed UE 5.9 and MSVC tools. Compared daylight ortho probes over the trading post, bridge and bend with the constructed geometry. Sparse billboard crowns and uneven overhead water made the raw camera output unsuitable as final art. The offline renderer uses actual height, cover, trees and scene faces with authored relief, field, surface and crown detail. Fixed initial native build errors (function resolution and runtime library mismatch). Moved the survey before apron emission after the first preview missed pavement beneath painted lines. Reviewed the six actual in-game views. Reworked fields, canopy variation, verges and river shading in a second bake. Guarded tiles draw over parents. Reused textures after an earlier pan grew the working set to about 5.4 GiB before garbage collection. An isolated stick pulse did not test sustained panning reliably. The test now injects a held stick each frame and checks travel beyond a screen width.

**Editor.** Focused VerifyAtlas.ps1 -HD and -Travel passed. Then Tools/VerifyRegression.ps1 -Tier Full -Build on a1414b9 with documentation in progress passed 25/25 in 1,408.93 s, manifest 20261219-063752-821-20840. Development Editor Win64 compiled and linked in six actions. County 30/60/120, all 48 tour legs (99,890.9 m), the rendered map, travel, player session, lamp and engineering checks passed. The 60 s Showcase diagnostic returned 80.11 FPS and 17.803 ms p95. Existing warnings include the Fab dependency, nonpreferred MSVC 14.52, unavailable non-Windows SDKs, console-variable diagnostics and startup catch-up caps. The High profile counted two caps by warmup end and no increase during timed climbs.

**Warmed ride.** DX12 RTX 3070, High 1080p, three 120 s climbs after 60 s warmup. Compared with the previous Full manifest 20261219-042057-693-24548. All runs passed PL-09. CPU and GPU mean timings overlap. CSV p95 uses sorted FrameTime at ceil(.95 × count).

| Pass | Previous → new FPS | Previous → new memory MB | Game p95 ms | CSV frames / p95 ms | Game / render / GPU mean ms |
| --- | --- | --- | --- | --- | --- |
| 1 | 88.90 → 88.59 | 4384 → 4391 | 12.525 | 10631 / 12.463 | 3.741 / 11.284 / 10.704 |
| 2 | 88.78 → 88.70 | 4386 → 4393 | 12.483 | 10644 / 12.431 | 3.721 / 11.270 / 10.690 |
| 3 | 88.78 → 88.69 | 4388 → 4395 | 12.479 | 10644 / 12.435 | 3.669 / 11.270 / 10.693 |

**Standalone.** Tools/PackageDemo.ps1 -Verify produced 20261219-010130-162. Editor up to date with zero actions at packaging. Game Win64 Development built in five actions including three compilation units and link. Cook, stage, 4,566-file audit and rendered replay passed. Counted all 1,213 runtime JPEGs plus catalog, 309,221,414 bytes before staging. No private audio, launch shortcut or discovery profile in inventory. Maps load from the pak with no online imagery dependency. Network adapters were left untouched.

**Rendered checks.** Ran Tools/VerifyAtlas.ps1 -Windows against that build with and without -HD. Both passed 156 checks including screen projection, clipping, focus, overlay picks, pointer, keyboard and pad events, remapped buttons, neutral gating, kill in confirmation, disconnect and zero simulation steps during pan. The Fire Tower arrival was on the intended spot (0.0000 m reported error). Inspected 11 captures per size, gallery in Saved/Automation/Standalone22/Saved/Screenshots/Windows/Atlas-review.html. Compared the previous diagram with the new fields, wooded ridge roads, and distinct store and rider icons. Compared label-free frames with the same valley and parking views. Red truss, roof, stalls and lane lines resolve at close zoom. No obvious tile gaps or card overlap in these views. Stationary helmet captures show the new inset. More distant crops and water retain some procedural repetition.

| Resolution | First HUD observation ms | Rapid pan frames / distance | Mean / p95 / max ms | Helmet p95 before / after tower ms |
| --- | --- | --- | --- | --- |
| 1920 × 1080 | 11.210 | 243 / 3355.74 m | 9.495 / 10.316 / 11.377 | 11.668 / 17.753 |
| 1600 × 900 | 10.574 | 237 / 3352.96 m | 9.727 / 11.307 / 12.865 | 11.915 / 16.846 |

**First open cost.** Replayed ExperienceTest at 1080p offscreen with isolated profiles in 20261218-233055-122 and the new package, using -csvCaptureFrames=670 and frame markers at 100/300/500. Both reported 28 checks passed and requested exit status 0. The polling wrapper reported 777003 for both bootstrap processes, so use these for comparative samples only. First 12 FrameTime samples following the first Pause → Map event averaged 9.54 → 15.52 ms, peak 10.88 → 22.52 ms. A later 258.57 ms frame coincided with the automated PNG capture (223.73 ms in ViewportMisc). Working set near 230 ms after opening was 2921.5 → 3047.4 MiB. In the separate 1080p atlas run it grew from 2902 MiB before opening to 2996 in detail and 3004 after travel. First HUD observation starts on Back release with overview requested in Ride. No measurement of cold disk cache, fully sharp convergence or physical display latency. The old map lacked pan.

**Travel.** Initial cooked -Travel attempt hit a StaticMesh assertion before play because NullRHI cannot initialize the required cooked resources. Changed the packaged test to offscreen DX12 at the same fixed 60 Hz. Editor retains NullRHI. Reran both standalone passes successfully with no runtime code change. Observed 13 visits, six powered exits, 20 resets, repeated travel, off/killed/running/stalled cases, held inputs and recovery. Isolated discovery persisted only JD after 25.52 m of actual movement and process restart. Invalid ID, footprint and obstruction tests run in the county checks. No physical pad, USB rig or subjective transition test by the director yet. No motorcycle validation implied.

**Preservation and launch.** Tools/VerifyExperience.ps1 -Windows with -HD passed the normal packaged player and settings reload checks (45 menu, 28 player, 502 on reload). Isolated profile correctly logged recording=0. The packaged VerifyHeadlights.ps1 passed 18 comparison images and the moving mount test (38.53 km/h, 17.96° lean, −1.21° pitch under braking). Tools/SetupLocalRide.ps1 -Verify compared the private recording, refreshed the two managed shortcuts and passed the ignition replay with EngineVoice local recording=1. Started Flint County.lnk directly. Verified the responding Win64 Development window from 20261219-010130-162 and the manual MT-07 title-ready log at 01:10:48 local. Left the title for the director. No user saves or recordings included in source or package. Kept publication local because the sprint instructions require a private destination and the GitHub repository is public.

## 2026-12-18 — Sprint 21 · Headlight refinement

**Diagnosis.** Reproduced the director's report with a capture harness on the previous optics. Both lights already followed Steering. At the displayed 35° lock, rotating around the raked stem yielded about 24° of yaw for the steeply dipped ray versus 32° for the main. In level trim the old −31.8° low ray intersected the ground about 1.5 m ahead. Its circular cone lit the foreground so strongly that the added high light was easy to miss. In the original reduced-light frames the near and middle road bands gained 118.46 and 92.96 display levels. On sunny road the same bands gained 29.54 and 23.36. At left lock the low and added high centroids were 30.67% and 18.86% of image width. These are image measurements, not physical illuminance or steering angles.

**Change.** At 5222b42 both projectors use one origin and identical forward, right and up axes on the displayed fork. The angular light function shapes the two distributions separately. A broad low pattern fades close to the tire and cuts off above the road. The main adds a focused distant lobe. No clock-dependent gain, change to the County sun, exposure presets, road materials, inputs or mechanics. See [optics and settings](RIDE_GUIDE.md#xbox-free-ride) and the [capture procedure](TEST_PLAN.md). Generated the original M_Headlight with CreateCountyArt.py via the Editor Python commandlet with -AllowCommandletRendering -CountyLampOnly, zero errors. Light output is unitless. Dynamic shadows remain off and occluders can leak light.

**Iteration and checks.** Fixed a C2181 in the harness by bracing the logging branch. Rejected the first masked daylight triplet because the sky was still settling, extended warmup, widened and lifted the low contribution and softened the high. Reviewed helmet captures and repeats. The Editor reduced-light lateral spread (standard deviation of positive image differences) grew from 8.11% to 10.04% of frame width. In Tools/VerifyRegression.ps1 -Only Input,Experience -Build the six-action Editor build and Input passed. Experience failed an old assertion that pure roll must move the forward ray. At c20cff4 checked the rotated up vector and invariant forward ray instead. A four-action Editor rebuild and -Only Experience,Input passed in 104.92 s (20261219-052647-142-4288). Muted 1600×900 frame means were 8.855/8.994/9.070 ms with projectors off/low/high.

The first F5 test could dispatch Restore during a pending benchmark after screenshot I/O. At bcb01cb waited for benchmark completion in the test and rebuilt MotorcycleSimulatorEditor Win64 Development (six actions). Tools/VerifyCounty.ps1 -Graphics -Quality Showcase passed, then passed again with -NoTSR -ReloadGraphics, including lighting values, apply, restore and fallback. Tests use isolated profiles. Expect existing Fab ToolsetRegistry, nonpreferred MSVC 14.52 and optional platform SDK warnings. Full suite and physical controller playtest were not repeated for this refinement.

**Win64 Development at bcb01cb.** Tools/PackageDemo.ps1 -Verify checked the up-to-date Editor (zero actions), compiled and linked the Game in five actions, cooked, checked 3,352 files and passed the rendered replay. In archive 20261218-233055-122, Tools/VerifyHeadlights.ps1 -Windows <archive>\Windows passed. Reviewed all six 1080p Showcase triplets from the same helmet pose and exposure within each comparison. Off disables the two projectors. Low is subtle in direct sun, visible under trees and in golden light, with a soft, broad patch ahead in reduced ambient. High retains the foreground and lights farther pavement, lane lines and shoulder. The reduced-light test retains the daylight sky. It does not simulate night.

| Mean change in 8-bit display luma | Low over off, near | Low over off, middle | High over low, near | High over low, far |
| --- | ---: | ---: | ---: | ---: |
| Sun | 2.52 | 4.90 | −0.19 | 25.48 |
| Canopy | 6.15 | 10.47 | −0.30 | 59.99 |
| Golden Hour | 5.50 | 9.87 | −0.10 | 46.93 |
| Reduced ambient | 17.29 | 26.25 | −0.17 | 88.49 |

Stationary displayed fork poses of −35°, 0°, +35° put the low centroid at 26.14%, 49.34%, 76.02% of the image and the added high at 19.41%, 49.51%, 80.08%. The broad wash and narrow distant lobe move to the same side. The projected centroids differ with range, road slope, image cropping and surface response. The test places the displayed assembly directly at the stops. Separately inspected actual keyboard launch and braking images. At front brake 0.52 the bike was at 38.87 km/h with 17.49° lean, −1.18° pitch and 5.77° bar. Both fork frame checks passed through the moving sequence with peak absolute pitch 2.43° and bar 6.34°.

Tools/VerifyExperience.ps1 -Windows <archive>\Windows -HD passed 45 menu checks, 28 ride checks and 496 on reload. Checked held L3, blue indicator, camera and pause transitions, running lamp, brakes and signals. Reviewed exterior and helmet frames. RTX 3070 DX12 at 1920×1080, three rotating 1.25 s windows per state, mean whole-frame wall times 9.642/9.903/9.785 ms off/low/high. Small deltas include timing variation and cannot rank GPU cost. Archive test had recording=0 as intended. Tools/SetupLocalRide.ps1 -Verify refreshed the native links, checked the private WAV against the original and passed a muted replay with recording=1. Captures and personal data stay local.

## 2026-12-18 — Sprint 21 · The riding experience

Protected existing shortcuts and private mixer setup at 9cc83cc on `codex/pre-sprint21`. Integrated the [player session](ARCHITECTURE.md#player-session) and controller, menu and lighting work at 4ea0dba. A unity build then exposed shadowed names in the audio and preference code. Scoped both at c08fd74. No mechanical retuning, horn, traffic, time cycle or new course. The MT-07 and County use the same simulation.

**Player flow.** The normal enhanced manual County launch uses a loading slate and a golden-hour trading post camera. Input starts after a fresh accepted press. Pause and the map suspend simulation progress. K and Back followed by B can still stop the engine. Preferences for the Xbox layout and sound use a separate local file. F2, F4 and F5 retain their respective tuning, calibration and display ownership. The new menu calls the ride and graphics backends.

**Test development.** The first rendered review exposed missing text, inconsistent brake and launch checks, and an ambiguous mouse position during keyboard fallback. Supplied the canvas font alongside the Slate face, refined framing and lighting, added independent lamp diagnostics and used a repeatable 32% trigger command and explicit Escape. A repeat of the rendered flow passed. The expanded checks exercise Slate stop routing, the right stick Y conversion at the Unreal viewport, held buttons on controller connection and fresh title presses across input types. Test input is injected. It cannot establish physical controller behavior.

**Lighting.** The steering mount carries the lens, emissive elements and movable projectors. Low beam stays active on high. Authoring radii of 48 and 110 m limit the cones. They are not measured sight distances. Suppress dynamic headlight shadows, specular response and volumetric scattering for this pass. Check for light through obstacles before introducing nighttime riding. The test temporarily reduces sun and sky intensities to 0.20 and 0.025. It checks matched helmet transforms, a held L3, session and pause boundaries, four views and rear look, 16° steer, −27° lean and 8° pitch, dash lamps, blink cancellation and each brake alone. A three-way rotating order samples three 1.25 s windows per mode after 0.35 s settling. Timings are whole-frame wall means in this scene. GPU-only cost and worst-case performance remain unknown.

**Win64 Development Editor.** `Tools/VerifyRegression.ps1 -Tier Full` at c08fd74 (report 20261219-042057-693-24548) passed 23/23 in 1,316.55 s including a four-action build. Coverage included the independent input and timing fixtures, USB interlock simulations, engine and ride models, three County delivery rates, earlier routes, tour, views, tuning, pitch and rendered rider sessions. The 60 s 1080p Showcase run averaged 80.02 FPS with 17.863 ms p95. Three 120 s High runs averaged 88.90, 88.78 and 88.78 FPS with p95 of 12.517, 12.544 and 12.526 ms. Offscreen results are specific to this PC. The Editor reported the nonpreferred MSVC 14.52 toolset, Fab ToolsetRegistry dependency, startup widget warnings, slow deferred graphics commands and bounded catch-up during capture. The screenshot run dropped 21 startup and 125 warm steps. It is separate from normal frame profiling.

At d38496c recompiled six Editor actions with `Tools/VerifyRegression.ps1 -Only Input,Experience -Build` (20261219-044302-468-3880). Concurrent injected throttle 0.500, front brake 0.250, steer 0.500 and look 0.500 on both axes. Inverted vertical −0.500. Reconnect with controls held caused no additional reset or beam switch. A subsequent press selected high. Passed both cases in 131.73 s including the rebuild. Two rendered 1600 × 900 processes exercised an in-viewport mouse click, 45 menu checks, 28 ride checks, throttle and clutch launch at 9.81 km/h, a stop over both F2 and F5, pause mid-shift and at speed, and release gating. Restored steering 1.05 and master 0.95 across restart. Accepted all 15 fresh title inputs across repeated sessions. Stick clicks, held A, drift and triggers kept the title open. Both processes reported recording=1. Lighting at the trading post averaged 9.022 / 8.961 / 9.032 ms with projection off / low / high. The small signed differences are within run-to-run variation. Reviewed the loading treatment, title, HUD, map, settings, reconnection and matched lamp frames. The loading capture shows the in-game handoff using the same artwork as the pre-map screen.

**Win64 Development standalone.** Ran `Tools/PackageDemo.ps1 -Verify` and `Tools/VerifyExperience.ps1 -Windows <package>/Windows -HD` twice. The first package at d38496c passed but showed vertical seams in title shading at 1080p. Pixel-aligned strips at 812a211 removed the overlap. The final build ran four Editor and three Game actions. UAT reported unavailable optional non-Windows SDKs. Cook, stage, archive inspection (3,350 entries) and the pitch replay passed in `Packaged/20261218-224834-073`. The isolated 1080p run exercised the mouse hit, 45 menu and 28 ride checks including 9.85 km/h under power, pause, engine stop, lamp pose and confirmed exit. Its next process restored both preferences and passed 15 title cycles. Local captures are under `Saved/Automation/Standalone21/Saved/Screenshots/Windows/Ride21*00001.png`. Reviewed the revised title, lamps and exterior angles. At 1080p off / low / high took 9.844 / 9.780 / 9.947 ms. The earlier 1080p pass measured 9.854 / 10.016 / 10.044 ms. Small differences vary with presentation load. Capturing screenshots caused capped frames. No repeat of Full after the targeted controller and presentation revisions.

**Privacy and handoff.** No private audio or Player.json in the archive inventory or loose deliverables. The isolated profile reported recording=0 as expected. `Tools/SetupLocalRide.ps1 -Verify` checked the WAV copy against the original, refreshed both native Windows links and passed the private muted mixer replay with recording=1, 30.046 mph in second and loaded landing. Only source and documentation enter Git. Outstanding [playtest](WINDOWS_DEMO.md#controller-playtest) includes actual cold launch, physical controller timing and disconnect, vibration, focus changes, audio balance and rider comfort. No device or physical accuracy sign-off.

## 2026-12-18 — Sprint 20 follow-up · Private engine audio and Windows launch

The interactive packaged launch used Start-Process on FlintCounty.cmd with a normal window. The batch file kept its command interpreter alive while Windows\MotorcycleSimulator.exe ran the Win64 game with /Game/Maps/FlintBend, manual, wheel, balance, County and Showcase options. The packaged Saved directory lacked the optional WAV. Its log reported EngineVoice local recording=0. The archive intentionally excludes Saved and EngineAudio. The original recording remained in the checkout.

Added [local setup](WINDOWS_DEMO.md#personal-ride-with-recorded-sound) with native Windows shortcuts and a separate private standalone profile. The copy matched the original SHA-256 before and after verification. Neither the loose Windows tree nor the pak inventory contained the recording. Both WAV paths and both shortcuts are ignored. No package, engine, runtime, graphics or simulation changes. No recompilation required.

Win64 Development at 7bd32a3 with launcher work in progress. Ran `.\Tools\VerifyManual.ps1 -Mixer -BalanceRide` on Flint Bend. The Editor loaded recording=1, reached 1,350 RPM after 36 starter steps and passed two cycles with 3,056 samples, none lost and 1,271 mixer callbacks. Ran `powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\SetupLocalRide.ps1 -Verify` against the standalone package from 0f29a0a. Recording=1, second gear at 30.049 mph, loaded landing and CountyTest PASSED. These mixer tests were muted. Listening remains a rider check.

Repeated setup without replacing the recording. Launched the native standalone shortcut interactively with audio enabled. Fresh local profile log confirmed County, live mirrors and EngineVoice local recording=1. One responsive game window. Both shortcuts point directly at GUI executables. The Editor shortcut itself was inspected but not launched.

## 2026-12-18 — Sprint 20 · Engineering consolidation and reliability

**Baseline and scope.** Reviewed 7ffb29781b6198f2985348e550f9567c1be99c59 and the subsequent dry-traction update b3e0c155eb94b483819f7e6b36726fad932c9087. Clean main, protected locally as `codex/pre-sprint20`. Windows x64, UE 5.9 Development. Ran `Build.bat MotorcycleSimulatorEditor Win64 Development -Project=<uproject> -WaitMutex -MaxParallelActions=4` (up to date, zero actions), `.\Tools\VerifyCounty.ps1 -Rate 60 -Quality Performance` and `.\Tools\VerifyCounty.ps1 -Short -Quality Showcase`. Selected baseline checks passed. No full baseline suite. Profile results below. Local MSVC probes reproduced the lost kill and variable clutch timing. See [engineering review](ENGINEERING_REVIEW.md) for the original numbers, findings that held up and predeclared tolerances at a293816.

**Implementation.** Shared bounded simulation time, fixed-step virtual controls, priority engine stop, independent scoring and a launch flag consistency check. Retained direct axes, selection of earlier models and local profile formats. See [architecture](ARCHITECTURE.md) and [physics](PHYSICS_SPEC.md). Archived the prior active page unchanged and established [project status](PROJECT_STATUS.md). No handling retune, new exercise or controller purchase.

**Regression commands.** Run from the checkout root with `powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyRegression.ps1` followed by each selection. The invalid tier Nope and invalid case BadCase both failed as intended. `-Tier Core,Timing -Build` passed 11 selected entries in 232.51 s at 54fa705 with documentation in progress. Six Editor actions included a DLL link. The first release run used `-Tier Full` at clean **10f15e3ef36ce3b967e337b558925e285c151023**. The Editor build was up to date following the cooked foliage rebuild. Reports and game logs are local in `Saved/Automation/Regression`.

**Failure caught.** Initial Full manifest `20261219-022910-083-23668` correctly returned exit 1 with 21 of 22 entries passed. CountyTest logged success but the script rejected missing fresh Preview20. The old phase >= 43 dispatch switched camera stations to the pitch scenario after Preview19. The defect also threatened long terrain sequences. The game binaries remained unchanged for that run. An explicit pitch replay flag now enters only on request or completion of the control exercise. Separate camera and terrain sequences can continue past 43. No thresholds were relaxed. Rebuilt and linked the Development Editor target (four actions) on clean **0f29a0acb195e246bfe7a4ff427dd1688b73b054** and repeated `-Tier Full`.

**Input and exercise.** 24 synthetic calibration cases and 71 buffer and control checks passed. The old buffer lost stop in three of three reproductions. Verified priority over start and shift, delayed delivery through invalidation, flush, reset and 500 ms timeout, engine-off recovery, braking and deliberate rearm. The synthetic USB disconnect left invalid input with speed coasting from 3.661 to 3.635 km/h. The simulated gamepad flush increased delivered kill count from one to two without an extra start. No physical device enumerated. All 26 isolated course checks passed including edge interpolation, reversed and unordered crossings, interrupted stops and collision. A 500 ms hitch advances at most eight of the 60 required stop steps. The practice ride logged two hits and an intentional miss. Both assisted versions passed with 20 resets each.

**Time and dynamics.** Five steady cadences and one irregular pattern completed exactly 1,200 ticks each in ten synthetic seconds. Consecutive 100, 234 and 500 ms deltas requested 100 whole steps, completed 24, discarded 76 (633.33 ms), retained 0.08 of a step and had a longest capped run of three. The first ordinary step after pause ran once. Reset retired the remaining fraction. Six identically timed 1,100-sample traces matched at every tick. Sampled rapid release formerly spanned 83.333–100 ms with 163.109–164.542 mm peak gap. Fixed release completed at 83.333 ms and peak gap was 163.775 mm in every trace. Neutral replay matched all 2,880 steps at 30/60/120 Hz. Manual, wheel, balance and coupled checks passed 16,081, 16,931, 10,407 and 12,864 model steps respectively.

**Live keyboard replays.** Fixed-rate Performance under NullRHI. Each passed 120 junction turns, discovery and reload of 24 roads and six parking turns. All landed with load and zero warm discarded steps. Game time is accelerated here. The 30 Hz control loop samples different RPM, power cutoff and frame of completed release. These runs are not identical command sequences. The original 60 Hz replay reached 149.6 mm.

| Hz | Release mph | RPM | First released frame ms | Peak front gap mm | Max path error m |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 30 | 30.038 | 9809.8 | 100.0 | 157.1 | 1.188 |
| 60 | 30.050 | 9855.4 | 83.3 | 147.8 | 1.208 |
| 120 | 30.050 | 9855.4 | 83.3 | 147.8 | 1.214 |

**Road and rendering.** Earlier chassis modes, bridge stop and Flint Bend lap, balance and Valley laps and the tuning cases ran under their respective verification scripts. The 48-leg tour covered 99,890.9 m in 8,283.98 simulated seconds. Maximum path error reached 0.598 m. The offscreen golden-hour second-gear test showed 149.8 mm peak gap and recontact. Inspected a sample of helmet views. This is automated coverage, with no manual lap, input-latency measurement or display evaluation.

**Frame timing.** Windows 11, Ryzen 7 5700G, RTX 3070, DX12 offscreen at 1920 × 1080. Single daylight Showcase diagnostics are descriptive only. Baseline 3,960 frames in 60.013 s, 65.99 FPS, p95 20.734 ms and worst 37.939 ms, four capped frames reported by the end of the climb. On 10f15e3 the same sample delivered 4,860 frames in 60.003 s, 81.00 FPS, p95 17.775 ms and worst 32.547 ms. Three startup caps cost 97 steps. No further cap during the timed interval. A fourth cap followed during post-test screen capture (40 steps lost). Monotonic pawn maximum 882.578 ms vs maximum supplied game delta 400 ms. The hardware and cache state can affect these numbers. No speedup attributed to the change. High preset performance passed on 10f15e3 at 91.71, 89.85 and 91.75 FPS with 12.086, 12.381 and 12.086 ms p95 and no warm step loss.

**Final run.** Manifest `20261219-024933-104-12696` passed all 22 entries with no skips in 1,211.61 s. This includes the 25 fresh atlas, road and preview captures, with Preview20–23 restored. Inspected the trading post and shoreline captures. The separate 120-heading terrain and 19-site distance sweeps were outside this suite. Final daylight Showcase diagnostic 5,001 frames in 60.013 s, 83.33 FPS, p95 17.294 ms, worst 30.980 ms, 96 startup steps lost and 40 after measurement. Keep screen capture and other interruptions out of performance samples.

**High profile, final run.** Offscreen Editor game, TSR 100%, no ray tracing, dynamic resolution, VSync, frame generation or FPS cap. Warmup 5,662 frames over 60.001 s. PL-09 thresholds passed independently on each timed climb. Separately checked total frame times in the three local Unreal CSV files at sorted rank ceil(0.95 × N). The profiler can append columns as new statistics appear. All frame rows are accounted for. CPU and GPU columns are thread or GPU means in ms and overlap.

| Pass | Frames / seconds | FPS | Wall p95 / max ms | CSV frame p95 ms | Game / render / GPU ms |
| --- | --- | ---: | --- | ---: | --- |
| 1 | 11,046 / 120.010 | 92.04 | 11.963 / 29.736 | 11.927 | 3.609 / 10.860 / 10.299 |
| 2 | 11,068 / 120.007 | 92.23 | 11.847 / 28.143 | 11.792 | 3.512 / 10.838 / 10.281 |
| 3 | 11,068 / 120.007 | 92.23 | 11.840 / 29.439 | 11.784 | 3.503 / 10.838 / 10.280 |

Startup requested 335, completed 240 and lost 95 steps (791.67 ms) in three caps, longest run two, maximum supplied delta 400 ms. Cumulative caps stayed at three through the third climb. At shutdown the warm phase had requested 51,670 and executed 51,669, one more cap after timing (8.33 ms lost, maximum warm delta 71.306 ms). Independent active pawn wall clock 432.994 s with maximum interval 380.732 ms. These results characterize this PC and do not certify the standalone demo display.

**Standalone.** Ran `powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\PackageDemo.ps1 -Verify` using the [Win64 workflow](WINDOWS_DEMO.md). The first cook succeeded but the verifier rejected a handled UVChannelData assertion during game startup. Supplying an approximate cooked UV density removed it. The next replay passed but visual inspection caught opaque gray foliage cards. Matching polygon group and runtime material slot names in FlintScene.cpp restored leaf masks. Added a section check and rejected engine errors and ensures in the regression runner. No engine source changes.

Final local output `Packaged\20261218-210958-111\Windows\FlintCounty.cmd` at 0f29a0a. Editor up to date, Development Game three actions with link, cook 21.65 s. Archive review 3,350 entries including project defaults, maps, runtime art and x64 prerequisite. Launcher copied after inventory. No installer run or package uploaded. The independent 1600 × 900 DX12 launch showed the manual County cockpit, masked vegetation, mirrors, road and HUD. At fixed 60 Hz, first-gear launch, upshift, 30.043 mph rapid release, 149.8 mm lift, load restored, automatic exit 0. Local evidence in the sibling Audit folder. Earlier package attempts are superseded.

An extra mixer probe using benchmark mode failed its audio check because audio was disabled. Repeated with the packaged bootstrap from Windows, separate user directory, muted real-time mixer and no benchmark. Mixer output buffers initialized, EngineVoice local recording=0, simulated release at 30.047 mph and 146.3 mm peak gap with loaded landing, exit 0. Startup lost 40 ticks and this capture run lost 15 warm ticks on one 196.581 ms delta. The replay includes screenshot readback. Audible quality, a human ride, manual exit, cold launch and prerequisites on another PC remain untested.

```powershell
$demo = (Resolve-Path .\Packaged\20261218-210958-111).Path
$proof = Join-Path $demo ('Audit\Audio-' + (Get-Date -Format yyyyMMdd-HHmmss))
New-Item -ItemType Directory -Path $proof | Out-Null
& "$demo\Windows\MotorcycleSimulator.exe" /Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -windowed -ResX=1600 -ResY=900 -dx12 -noraytracing -nosplash -unattended -CountyTest -PitchView -seconds=90 -RenderOffscreen -muteaudio -AudioMixer "-UserDir=$proof" "-abslog=$proof\Replay.log" | Out-Null
```

**Limits.** Existing MSVC 14.52 preference, Fab ToolsetRegistry dependency, unsupported non-Windows SDK, editor widget, TextureGraph, toolset, shader preload, deferred console and catch-up notices remain. H01 requires the actual board and operator, see [commissioning](HARDWARE_COMMISSIONING.md). No hardware or real motorcycle behavior physically validated. Keep handling, grip, loading and rider assistance provisional.

## 2026-12-18 — Sprint 19 follow-up · Dry drive and wheelspin feedback

**Rider report.** Preserve the hill behavior while making a centered lift easier and investigating frequent rear spin. The old 10% warning preceded the progressive tire's 19% peak. A hard clutch release also caused substantial slip in the model. No measurement of a real tire was available.

**Changes.** In the coupled ride, increased the rear dry pavement limit under power by up to 8%, steepened the drive curve and increased transient torso movement under forward acceleration. Steering accounts for the asymmetric force limit. The alert now checks instantaneous and relaxed slip against the applicable peak. The F3 number remains raw slip. No changes to controls, saved settings, engine torque, clutch capacity or the road network. See the [model](PHYSICS_SPEC.md#county-roads) and [regression cases](TEST_PLAN.md#sprint-19-gravity-pitch-and-traction).

**Comparison.** Ran isolated MSVC model probes against 7ffb2978 and the updated code with the same 120 Hz steps, stock settings, centered rider and level ground. An initial comparison compile mixed historical and current headers. Isolating headers resolved it. The new Dynamics19 Unreal checks reproduced the updated values. Each drive interval lasted two seconds. Spin time counts simulation steps with the flag set.

| Dry test | Peak rear slip before → after | Spin steps before → after | Front gap before → after |
| --- | ---: | ---: | ---: |
| 25 mph first gear, matched shafts, full throttle | 11.62% → 6.40% | 116 → 0 | 0 → 0 mm |
| 30 mph second gear, 8,000 rpm, 80 ms release | 61.78% → 48.54% | 95 → 47 | 36.29 → 72.58 mm |

**Build and model.** UE 5.9 `Build.bat MotorcycleSimulatorEditor Win64 Development -Project=<uproject> -WaitMutex -MaxParallelActions=4` succeeded with 11 actions including the DLL link. Existing MSVC preference and Fab ToolsetRegistry warnings remain. Dynamics19 passed 12,864 steps. At 66% grip both new cases retained spin with zero lift. At 9,868 rpm on dry pavement the centered 80 ms case reached 163.8 mm and 59.0% slip, with drive withdrawn above 150 mm. Forward posture gave zero lift and rearward gave 196.5 mm. Free rolling on ±8% grades still reached 2.698 mph in two seconds. The uphill clutch catch reached 7.890 mph. Both brakes stopped the bike from 45 mph in 27.523 m. Steering19 maintained at least 24.17° and 24.31° of lean during the respective front and rear pressure ramps.

**Rendered.** `Tools/VerifyCounty.ps1 -Rate 60 -Quality Showcase -GoldenHour -PitchView` passed at 1920×1080 offscreen on Winchester Pike. At 30.042 mph and 10,016 rpm the scripted keyboard release took 83.3 ms, with 148.4 mm peak lift and restored contact. The inspected F3 frame showed a centered rider, zero front load, 1.93 inches of lift on the way up, +36% rear slip and both warnings.

**Controller and regression.** Ran `Tools/VerifyCounty.ps1 -Quality Performance -Rate <30,60,120>` with NullRHI. Peak front gaps were 145.4, 149.6 and 147.8 mm respectively. The front regained contact each time. At each rate the suite passed control, hill and shift checks, 120 junction turns across all 24 roads, discovery reload and six parking U-turns. Batched tests logged large automation tick deltas. The full tour and earlier handling variants were not rerun for this adjustment. No hardware or independent tire validation. The new thresholds are provisional.

## 2026-12-18 — Sprint 19 · Gravity, pitch and traction

**Changes.** Starting from 21ac3d8, implemented signed coasting, brake hold, coupled suspension and chassis motion, grip recovery, pitch limits, rider posture, control modifiers, helmet and F3 changes in fdd43be. Added both solver and game replays in 449312a. Preserved the previous ride via CountyRoad18.cmd. No preset schema change. See [physics assumptions](PHYSICS_SPEC.md#county-roads) and [checks](TEST_PLAN.md#sprint-19-gravity-pitch-and-traction).

**Build.** UE 5.9 `Build.bat MotorcycleSimulatorEditor Win64 Development -Project=<uproject> -WaitMutex -MaxParallelActions=4` succeeded with incremental action counts 21, 9, 4 and 4, including module links. The last build only expanded tests. Existing warnings about the MSVC 14.52 toolchain preference and Fab ToolsetRegistry dependency remain.

**Development findings.** Local MSVC probes using the previous math adapters showed that a basic coupled system still spun the rear wheel with no front gap on rapid release. Parameter sweeps also found pitch falls under sustained power with high CG or rearward posture. Added finite rider lag, accounted for discarded launch force in pitch, and widened the empirical traction transition. The simulator now responds to clutch timing without a gear, speed or RPM trigger for lift. The thresholds remain sensitive to these choices. An early uphill test stalled at about 2 mph with 35% throttle and a continuous release. The successful case below deliberately pauses the lever in the friction zone and uses more throttle. No anti-stall boost was added.

**Direct model in Unreal.** Dynamics19 checked 11,424 steps with zero failures. A two-second coast from rest on ±8% grades produced ±2.698 mph downhill in the correct direction with neutral or an open clutch. Both brakes independently stopped the motion. Releasing for one second reached 1.350 mph. A first-gear uphill clutch catch at 50% throttle crossed zero to 7.855 mph, 1,649 rpm. The suite also covered flat equilibrium, brake input during control loss, recovery and forced pitch limit latches. A 45 mph neutral stop with both brakes reached rest in 27.523 m. With raised CG, forward rider, 1.30 grip and 10 m/s² front demand the rear lifted 73.15 mm and returned after 266.7 ms. This stress test released the brake early and did not run to a stop.

**Release comparison.** Flat model fixture, second gear at 30 mph and 9,868 rpm, centered rider, full throttle. Cut drive after 150 mm of lift or two seconds, then check recontact. Percentages describe rear tread slip relative to road speed.

| Lever release | Dry front gap | Dry peak slip | 66% grip front gap | 66% grip peak slip |
| --- | ---: | ---: | ---: | ---: |
| 1.2 s | 19.4 mm | 53.1% | 0 mm | 92.6% |
| 80 ms | 153.6 mm | 77.2% | 0 mm | 103.1% |
| Immediate | 87.7 mm | 79.7% | 0 mm | 100.4% |

The dry 80 ms case reached 9.86° pitch and 791.7 ms with a positive front gap. A rearward posture raised the peak gap to 198.6 mm. Forward posture kept the gap zero. Peak clutch torque on the centered dry 80 ms case was 100 N·m. Steering19 brake ramps in a turn from 28.57 mph reached 21.32 mph with front brake or 24.34 mph with rear brake, preserving at least 24.17° and 24.31° lean respectively.

**Controller and road.** Ran `Tools/VerifyCounty.ps1 -Quality Performance -Rate <30,60,120>` with NullRHI. Each checked C, U/J, X priority, Z release, uphill rollback on Hurricane Creek, rear brake catch, launch and shifting on Winchester Pike, plus 120 junction turns, 24 roads visited and reloaded and six parking U-turns. The front tire regained contact in all cases. Actual replay timing includes controller frame sampling. The final test-only build adds static equilibrium, invalid control braking, pitch reset checks and additional metrics to the solver bench.

| Input Hz | Second gear release mph | RPM | Lever duration | Peak front gap | Max junction error |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 30 | 30.032 | 10,002 | 100 ms | 124.1 mm | 1.187 m |
| 60 | 30.042 | 9,931 | 83.3 ms | 137.6 mm | 1.210 m |
| 120 | 30.047 | 9,943 | 83.3 ms | 139.7 mm | 1.214 m |

**Rendered.** `Tools/VerifyCounty.ps1 -Rate 60 -Quality Showcase -GoldenHour -PitchView` passed offscreen at 1920×1080. Release at 30.047 mph, 9,942 rpm, 83.3 ms lever duration, peak front gap 137.8 mm, restored support. The inspected in-game F3 frame showed 1.80 inches of lift on the way up, zero front load, 43% rear slip, +5.4° pitch, live mirrors and both warning panels. The fixed-rate render is a visual and input check. No throughput claim.

**Route and comparison.** `Tools/VerifyCounty.ps1 -Rate 60 -Quality Showcase -GoldenHour -Soak` passed. The NullRHI scripted pawn drove 48 legs over 99,891.0 m in 8,284.37 simulated seconds, with maximum path error 0.592 m, peak altitude 199 m and 105.9 s braking. The script batches motion and Unreal logged large automation tick deltas. The earlier Sprint 18 solver also passed `Tools/VerifyCounty.ps1 -Rate 60 -Quality Performance -Road18` with 120 turns, 24 roads, 1.210 m maximum junction error and six parking U-turns.

**Tuning and limits.** `Tools/VerifyRide.ps1 -Rate 30 -Tuning -ManualRide -WheelRide -BalanceRide -CountyRoad` passed with 49 fields in schema 5, 0.000 cm pause drift at 18.65 km/h and unchanged throttle and steering after repossession. The local ride guide uses a private screenshot and replay values. Its three data selections and capture link were checked with Node using a minimal DOM stand-in. Browser layout was not independently tested. No hardware, rider sign-off or physical reference validation. Reverse steering, tire laws, rider posture, travel limits and deck-based collision are approximations. The earlier Sprint 17 launcher and long rendered performance profile were not rerun in this sprint.

## 2026-12-18 — Sprint 18 rider feedback

At b1960ee the rider reported little change, stationary hill hold and rear spin on a high-RPM clutch release. Reviewed the factory settings and ran a local standalone probe with Visual Studio Community tools using `cl /std:c++20 /EHsc /I. /I..\..\..\Source\MotorcycleSimulator Check.cpp` and Check.exe. Included the existing EngineModel, ManualDrive, WheelDynamics, RoadSuspension and RiderBalance sources with standard math and type adapters. The first pass showed a transient at initialization on the uphill profile. The repeat allowed one second at prescribed speed before measuring two seconds at 120 Hz. Synthetic straight dry road, valid inputs, second gear, zero brakes and steering.

- Clutch pulled, throttle closed, ±8% grade and flat. All stayed stopped from rest. Starting at 30 mph yielded 31.803 downhill, 28.567 flat and 25.336 mph uphill. The stationary assist and forward-only solve remain in effect.
- From 30 mph at 9,868 rpm on level ground with throttle held fully open, linear releases over 1.20 s and 80 ms and an immediate release yielded 69.38%, 100.95% and 99.18% peak rear slip respectively. Minimum front loads were 146.4, 166.2 and 166.3 N. Zero front gap and zero acceleration limit energy in all three. The release was prescribed at fixed steps, bypassing keyboard sampling.

These are isolated model results. No UE replay of this rider input, new Editor build or independent physical validation. No change to gameplay or presets. Recorded D05 and D06 for the next v0.3 work.

## 2026-12-18 — Sprint 18 · Road contact and motorcycle response

**Scope and build.** Started from a904922 and checkpointed the implementation at 584c1db. The existing Flint County manual ride now uses [per-wheel contact and vertical dynamics](PHYSICS_SPEC.md#county-roads). CountyClassicDynamics.cmd selects the Sprint 17 behavior on the same road network. Preserved assistance, input and recovery contracts. No imported assets, hardware components or engine changes. Ran UE 5.9 Build.bat MotorcycleSimulatorEditor Win64 Development with the project path, -WaitMutex and -MaxParallelActions=4. Successful incremental builds ran 22, 5, 5, 6, 4 and 8 actions including the module links. Existing MSVC 14.52 preference and Fab ToolsetRegistry warnings remain.

**Contact.** Ran Tools/VerifyCounty.ps1 -Rate 60 -Quality Showcase during integration. The first network drive passed. The final -Rate 60 -Quality Showcase -GoldenHour -Soak run used NullRHI and the actual pawn. The contact survey sampled 16,438 stations, 48 mouths, six aprons and four bridges. Maximum slope error 0.0000921, join step 0.01430 mm and centerline ripple 0.7471 mm. One wheel across the stripe sampled a gravel coefficient multiplier of 0.66 versus 1.00 on the other. A farther sample reached 0.470 in the verge blend. The existing geometry and terrain checks passed. The scripted rider launched uphill and downhill, reached 5.00 and 6.17 m/s and stopped with the engine running. Passed 120 turns with 1.210 m maximum path error, 24 roads visited and reloaded and six parking U-turns. The 48-leg tour ran 99,891 m over 8,284.45 simulated seconds, 0.598 m maximum path error, peak elevation 199 m and 105.9 s of braking. The test batches motion and does not measure frame pacing.

**Bench.** The final Road18 checks passed 5,729 inspected steps. A 10 mm front bump yielded a 3.067 mm travel difference after six intervals. A synthetic vertical profile varied summed load from 0.634 to 1.389 times static weight. A split-grip rear lock recovered to slip 0.00048 after release. Identical 45 mph neutral stops with both brakes ramped to full over 0.25 s gave the following results. These use constant material factors on a flat fixture. No County grass strip is wide enough to reproduce the full test as a lane.

| Material multiplier | Simulated distance | Peak front compression | Peak rear extension |
| --- | ---: | ---: | ---: |
| Asphalt 1.00 | 26.924 m | 35.38 mm | 25.19 mm |
| Gravel 0.66 | 35.953 m | 27.01 mm | 19.07 mm |
| Turf 0.40 | 54.470 m | 15.56 mm | 10.93 mm |

**Lift and hills.** An initial elevated-CG fixture failed to lift the front under steady power and held the rear at the artificial 250 mm cap under maximum braking. Kept both observations. Changed the stress cases to release after 18 mm separation and put 40% static load on the front for the power case. With 0.85 m CG and 1.5 grip, the front reached 28.09 mm and the rear reached 30.97 mm in separate runs. Each returned after 0.192 s off the surface. These are deliberately extreme setups. A separate bench exposed 0.018947 m/s creep under the rear brake alone on a descent with sin θ = −0.08. Reduced the longitudinal slip denominator floor from 1.5 to 0.10 m/s while retaining explicit brake, grip and free wheel momentum checks. From 6 m/s the rear-only and front-only cases stopped in 13.628 and 8.223 m respectively, both reporting 0.000000 m/s. On sin θ = +0.10 the partial clutch held, the loaded engine stalled, then restarted in first at rest with the clutch pulled.

**Steering.** Steering18 passed 4,446 samples. At 5, 30 and 60 mph a right request produced +3.929°, −1.725° and −0.533° of bar angle after 100 ms. Mirrored responses, release, grip limits, artificial angle input and loss of support passed. In neutral with 72% steering, separate 45% brake ramps and tapers over 1.5 s maintained positive bars. Front pressure took speed from 28.57 to 21.32 mph with minimum 24.20° lean. Rear pressure ended at 24.34 mph with minimum 24.33° lean. The 15 N·m trail limit was reached in pulse tests. These are software regressions with assistance.

**Controls and comparison.** Tools/VerifyManual.ps1 -BalanceRide -Rate 60 passed two loops, 3,110 samples, zero lost, plus the 16,081 manual, 16,931 wheel and 10,407 balance step checks. Tools/VerifyRide.ps1 -Rate 30 -Tuning -ManualRide -WheelRide -BalanceRide passed on the practice lot. Adding -CountyRoad exposed a lot-specific spawn assertion. Split settings and pose checks and compare County recovery to the last safe lane. The next run passed including 49 fields, earlier preset shapes, UI conversions, pause, reset and repossession. Tests used isolated automation storage.

**Coverage.** Tools/VerifyCounty.ps1 -Rate 120 -Quality Performance and -ClassicDynamics -Rate 60 passed 120 scripted turns each with maximum path error of 1.214 m each. Added a separate prescribed 60 mph sweep to check both lanes of each road for unexpected unloading, independent of acceleration and steering. The final -Rate 30 -Quality Performance run passed with 440,282 sweep samples, summed normal load 0.934–1.066 times static weight, maximum travel 2.813 mm and no contact loss. It also passed 120 ridden turns at 1.195 m maximum path error and six parking U-turns.

**Rendered climb.** Tools/VerifyCounty.ps1 -Short -Quality Showcase -GoldenHour on RTX 3070 at 1080p averaged 69.53 fps with a 906.425 ms worst frame when the test requested a screenshot on clutch release. Moved the screenshot after the measured interval and repeated. The second pass ran 4,236 frames in 60.014 seconds, 70.58 fps, p95 20.991 ms, worst 36.287 ms and 0.52 m maximum error. Three cumulative catch-up caps including startup. Inspected F2 Road and the F3 capture at 30 mph on Copper Gap Road showing both wheels on asphalt and 261/324 lbf front/rear. This short diagnostic leaves sustained frame pacing and PL-09 open.

**Limits.** The sprung response and tire curves are provisional. The body sweep still follows the deck, assistance prevents rollback and intentional pitch crashes remain out of scope. No controller, rider acceptance, independent stopping reference or instrumented comparison to the real bike was available for this pass.

## 2026-12-18 — Sprint 17 · Living landscapes and graphics controls

**Scope and build.** Started from 106af53 and checkpointed the implementation at d050fb6. [CountyRide.cmd](../CountyRide.cmd) uses the same Flint County map and manual bike with saved graphics. The road graph, surface, motorcycle model, tuning and discovery format stay intact. Ran UE 5.9 Build.bat MotorcycleSimulatorEditor Win64 Development with the project path, -WaitMutex and -MaxParallelActions=4. Successive incremental passes ran 15, 5, 8 and 4 actions. Existing MSVC version preference and Fab ToolsetRegistry warnings remain. Ran the rendering commandlet with CreateCountyArt.py -CountyDistanceOnly, zero warnings or errors. Rebuilt M_Ground, M_Leaves, M_Twigs and M_CloudShade using existing material sources. No new external art or plugins.

**A and B · Settings and light.** Ran Tools/VerifyCounty.ps1 -Graphics -Quality Showcase then repeated with -NoTSR -ReloadGraphics using the isolated automation file. Win64, DX12, 1920 × 1080. F5 through the controller, Slate key events, input isolation, defaults, cancellation, JSON readback and sky changes passed. The test retained pawn, transform, reset and discovery counts. Inspected before, panel and resumed views. The first harness captured the rear view while paused, so moved the comparison after resume. The benchmark returned CPU 223.7 and GPU 293.4 suggesting Ultra. Switched to the Performance preset with TSR 75%. The next process loaded the saved Golden Hour choice with TSR support masked and verified TAA 100% fallback. These checks exercised Windows settings replacement. Shader capability masking only simulates an unsupported device.

**C and D · Pasture and woodland.** Ran -DistanceViews -Quality Showcase in daylight and again with -GoldenHour. The first pass had sparse grass and angular crowns across Pasture Road. Increased meadow cover from 135,840 to 237,657 patches, including 106,707 with seed heads, and extended branched trees to a roughly 360 m road corridor. Kept their dynamic shadows to retain depth across the fields. Distant crown clusters omit those shadows. The native climb logged 967,944 instances, 33 models, 4,990,014 procedural triangles and 4.434 s scene setup. Reviewed Cotton Bottom, Orchard Lane, Fire Tower and Skyline Drive. The final daylight, Golden Hour and Golden Hour -TSR sets each passed 19 captures at 1080p. Both evening methods resolved Copper Gap, Lookout Dam and High Bluff at the 128 m approach in stills. The ignored local Saved/CountyLandscapes.html compares four pairings. A script exercised the selectors and verified dimensions for all 95 images. Three new angles compare against early Sprint 17 images. The other 16 use Sprint 16 for before views.

**E · Rendering.** Ran -Short -Quality Showcase -GoldenHour with and without -TSR on Windows 11, RTX 3070, DX12 offscreen 1920 × 1080. Manual Copper Gap climb with live mirrors, no Lumen, hardware ray tracing, VSync or frame cap. The thinner first pass averaged 84.96 FPS with a 100.370 ms worst frame and seven cumulative catch-up caps. Final results follow. Both rides reached 799.2 m with 0.52 m maximum path error and three cumulative caps including startup.

| Renderer | Frames | Seconds | FPS | Wall p95 ms | Worst ms | Memory MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| TAA 100% | 4,243 | 60.014 | 70.70 | 20.965 | 32.707 | 4,540 |
| TSR 85% | 4,123 | 60.008 | 68.71 | 21.128 | 29.174 | 4,562 |

Both cleared 60 FPS on average with occasional slower frames. Retained native TAA for Ultra. One run per mode cannot establish a general performance advantage. See [compatibility](COUNTY_ART.md#hardware-compatibility) for the deferred vendor integrations.

**Regression.** Ran -Rate 60 -Quality Showcase -GoldenHour with NullRHI. Passed 358,642 terrain samples, 32,828 lane samples, 838 spawns, four bridges and six lots with zero geometry failures and maximum deck error 0.9829 cm. Passed 120 scripted turns with maximum path error 1.214 m, 24 roads visited and reloaded and six parking U-turns. This run measures gameplay independently of rendering. A separate -TerrainViews -Quality Showcase -GoldenHour pass verified 120 fresh 1600 × 900 captures. Reviewed contact sheets in five directions at one site per road. No gross terrain breaks seen in those samples.

**Limits.** Editor widget and TextureGraph notices, deferred console variables and startup catch-up warnings remain. Formal warmed PL-09, real second GPU, manual mouse and gamepad operation, and rider judgment of shimmer, pop-in and exposure on the demo display are pending. Lighting choices are two fixed skies. Tree shapes remain procedural.

## 2026-12-18 — Sprint 16 · Flint County sight distance

**Scope and build.** Started from 0a0d4bd and checkpointed the changes at c018731. Retained the existing County graph, terrain surface, save format, bike and handling. Added a distance capture mode first. Ran UE 5.9 Build.bat MotorcycleSimulatorEditor Win64 Development with the project path, -WaitMutex and -MaxParallelActions=4. Five actions for the baseline harness and nine for the final incremental build including the module link. Existing MSVC toolchain preference and Fab ToolsetRegistry warnings. Serial rendering commandlets ran CreateCountyArt.py -CountyDistanceOnly and CreateCountySky.py -GoldenHour with zero errors or warnings. Four [materials](COUNTY_ART.md#sight-distance) changed. No new external art.

**Distance.** Ran Tools/VerifyCounty.ps1 -DistanceViews -Quality Showcase with -GoldenHour for 14 baseline images and 16 updated images, then without -GoldenHour for 16 daylight images. Win64 DX12 offscreen at 1920 × 1080. Two additional NJ headings in the final pass have daylight comparisons only. The ignored local comparison page references 46 PNGs. A script exercised its image selection and checked dimensions. The 128 m CJ shot showed broken text before. The new board, 50 m before the junction, shows Copper Gap 3.2, Lookout Dam 3.0 and High Bluff 2.0. Looked across the NJ ridge and SF fields in both profiles. The vertical streaks from the edge of the canopy shade map are gone in the inspected views. Added canopy clusters and field margins are visible. Across the 14 shared Golden Hour views an 8 px sampling grid over the top 360 rows found 57 of 151,200 samples at RGB all ≥250 before and 3 after. This is a bright pixel count across whole scenes, including foliage.

**Coverage.** Ran -TerrainViews -Quality Showcase -GoldenHour. Verified 120 fresh 1600 × 900 helmet views and inspected contact sheets for gross breaks, five directions at one site per road. The rendered world logged 4,990,014 procedural triangles, 730,287 instances in 24 plant models, 148,107 outer stands, 38,874 upland trees and 5,066 field margin plants. Scene setup was 3.879 s on the short ride. Ran -Views -Quality Showcase -GoldenHour, with 25 screenshots. All 30 mirror panes exceeded 20 levels of green channel contrast. The left exceeded 40 at 14 of 15 sites and the right at all 15.

**Motion.** Ran -Short -Quality Showcase -GoldenHour on Windows 11, RTX 3070, offscreen DX12 at 1920 × 1080. The log confirmed TAA preset with requested 112% scale, 16× anisotropic filtering, sharpening 0.42 and dynamic resolution off. No Lumen, hardware ray tracing, VSync or frame cap. Scripted manual Copper Gap climb passed. Measured 5,192 frames in 60.012 s, 86.52 FPS, wall p95 16.711 ms, worst 29.017 ms, 4,511 MiB, max path error 0.52 m, three cumulative catch-up caps. Previous Golden Hour at 100% returned 104.36 FPS and 13.936 ms p95. Both coverage and resolution changed. A dry run of argument generation checked all 15 combinations of rendering mode and quality after preserving 100% for the formal -Profile run. The first in-memory check lacked a script directory. Supplying the project root to the test harness resolved it.

**Regression.** Ran -Rate 60 -Quality Showcase -GoldenHour with NullRHI. Zero invalid terrain samples out of 358,642, 32,828 lane samples, 838 spawns, four bridges and six lots. Maximum deck error 0.9829 cm. Passed 120 scripted turns, 1.214 m maximum path error, 24 roads visited and reloaded, six parking U-turns, hill tests, Home, recovery, stall and restart. This test does not render.

**Remaining checks.** Startup logs include editor widget registration, TextureGraph, plugin notices, deferred command timing and catch-up caps. No warmed PL-09, interactive lap, full moving sign survey or screen-by-screen pop-in check. High and Performance rides were not rerun. Dithered fades, grouped distant crowns and long-range lettering still warrant rider review.

## 2026-12-18 — Sprint 15 · daylight and Golden Hour

**Build and scope.** At cfc9a5f, changed only rendering, scene dressing, launch options and County verification. Kept the helmet free of rider geometry. Used the [art pipeline](COUNTY_ART.md) with CreateCountySky.py -GoldenHour, CreateCountyArt.py -CountyFilmOnly and CreateMirrors.py -RearFillOnly in serial UE 5.9 rendering commandlets. Each reported zero errors and warnings. Verified the new CC0 EXR digest. Built MotorcycleSimulatorEditor Win64 Development with Build.bat, project path, -WaitMutex -MaxParallelActions=4. Ten actions initially, then five, four and four in the rear camera iterations. Final build compiled BikeVisuals.cpp and linked the module. Existing MSVC 14.52 preference and Fab/ToolsetRegistry warnings. Incremental builds only.

**Rendered checks.** Ran Tools/VerifyCounty.ps1 -Views -Quality Showcase, then compared with the same settings plus -GoldenHour. Each final run passed with 25 new 1600 × 900 captures. Matched the helmet views and inspected additional side views for the pump islands, Milltown windows, river and spillway. Showcase logged 4,967,686 procedural triangles, 2,730 chunks, 538,761 instances, 21 plant models, 41,744 understory placements, 706 pavement seals, 9,522 fallen leaves and 8,700 stones. Setup took 3.470 s for Golden Hour and 3.514 s for daylight. The local comparison page in ignored Saved storage has 19 matched stations. A script exercised all three pairings and checked 57 PNG dimensions.

**Rear visibility defect.** Initial captures passed the aggregate contrast test despite blank areas at NC and NJ. Raising sky lighting alone failed. Binding the diffuse fill alone failed because UE skips the post-process material without persistent view state. Enabled that state on the manual 20 Hz feed and checked the rendered rear lane lines in shade. At NJ the golden left pane's sampled green range went from 16 to 90. Enforced a minimum above 20 at every road station in addition to the earlier eight-station threshold. All 60 panes cleared 20. Daylight exceeded 40 at 15/15 on both sides. Golden Hour exceeded 40 at 14/15 left and 15/15 right. This checks contrast only. The brightened shade, shared projection, latency and parallax still need human judgement.

**Coverage.** -TerrainViews -Quality Showcase -GoldenHour passed and validated 120 fresh 1600 × 900 images, five directions at one site on each of 24 roads. Reviewed contact sheets for obvious breaks and obstructions. Bright distant haze, simplified rooflines and repeating trees and bare slopes are visible in places. The rear shader can look brighter than the view ahead. Screen-space water reflections can disappear near the frame edge. These stationary samples cannot establish visual continuity at speed.

**Motion.** Ran Tools/VerifyCounty.ps1 -Short -Quality Showcase once per lighting option with -GoldenHour on the sunset pass. Win64 Editor game, Windows 11, RTX 3070, 1920 × 1080 offscreen DX12, 100% resolution, TAA, directional shadow bias 0 and four rays. No Lumen, hardware ray tracing, dynamic resolution, VSync or cap. The live Copper Gap climb used scripted control inputs and a running manual bike. Compare to Sprint 14 Showcase at 113.89 FPS and 11.172 ms wall p95. These are single diagnostic samples. No warmed multi-pass profile this time.

| Showcase | Frames / seconds | FPS | Wall p95 ms | Worst ms | MiB | Cumulative caps | Max lane error m |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Golden Hour | 6,262 / 60.006 | 104.36 | 13.936 | 29.869 | 4,481 | 3 | 0.52 |
| Daylight | 6,543 / 60.003 | 109.04 | 11.688 | 35.306 | 4,476 | 3 | 0.52 |

Both passed the 60 FPS and p95 goals, with individual frames above 20 ms. Both logs warned of a 0.400 s startup frame hitting the eight-step catch-up limit. The count is cumulative through each climb. No full human ride, presentation-display approval, physical hardware trial, frame-by-frame flicker assessment, calibrated reflections, photographic sign-off, clean rebuild or packaged game test.

**Regression.** Tools/VerifyCounty.ps1 -Rate 60 -Quality Showcase -GoldenHour and -Rate 60 (High) used NullRHI and no audio. Each passed with zero invalid terrain samples in 358,642 checks, 838 spawns, 38,270 geometry probes, four bridges and zero geometry failures. Both completed 120 turns with peak path error 1.214 m, 24 roads visited and reloaded, six parking U-turns, both hill stops and the East Fork stall/restart. No 30/120 Hz, endurance or Performance rerun.

**Publication.** GitHub reported the existing destination as public. Paused publication until the director confirmed changing visibility and continuing public milestones. Updated the two visibility references in AGENTS.md. Same destination and review requirements. Kept personal recordings, settings, comparison page, captures and raw downloads local.

## 2026-12-18 — Sprint 14 · Flint County summer

**Scope.** The director asked for the photographic quality of a driving game. Used original county and motorcycle geometry, existing materials and [CC0 inputs](COUNTY_ART.md). No assets or code from a commercial game. Presentation work only. No changes to solver, input, map graph, tire behavior, saves or physical validation.

**Art and build.** ca40c98 and 176ff2d introduce a sky panorama with aligned directional lighting, branch atlases, terrain shade from actual plant locations, forest and bank planting, pavement wear, fractured limestone, agricultural detail and cockpit finish. Rechecked SHA-256 against the six JPEG sources and 4K EXR. Built the atlas with Windows PowerShell Tools/BuildCountyBotany.ps1. Used UE 5.9 UnrealEditor-Cmd.exe with the project, PythonScriptPlugin and EditorScriptingUtilities, -run=pythonscript -unattended -nop4 -nosound -NoLiveCoding as in [the rebuild instructions](COUNTY_ART.md). Used -nullrhi for ImportCountyBotany.py and -AllowCommandletRendering -RenderOffscreen -noraytracing for CreateCountyArt.py, CreateMirrors.py and CreateCountySky.py. Iterated individual graphs with -CountyLeavesOnly, -CountyRoadOnly and -CountyGroundOnly. Kept the source downloads, captures and comparison viewer in ignored Saved storage.

**Iteration.** Ran UE 5.9 Build.bat MotorcycleSimulatorEditor Win64 Development with the local project, -WaitMutex and -MaxParallelActions=4. Two 21-action builds and incremental four- and five-action builds compiled and linked. Existing MSVC 14.52 preference and Fab/ToolsetRegistry warnings. No clean rebuild. Repeated Tools/VerifyCounty.ps1 -Views -Quality Showcase while reviewing matched sunlit and shaded stations. The first panorama lit shadows too brightly and tinted the pavement blue. Reduced the fill, adjusted exposure and retested the instruments in shade. The earlier 120 views showed sparse banks and regular hill silhouettes. Added wetland growth, overlapping distant crowns and gravel at parking edges. At 176ff2d both mirrors passed contrast at 15/15 stations in the 21-image test. The -TerrainViews run verified five 1600 × 900 captures on each of 24 roads. Reviewed contact sheets and individual views including Mill Bridge, Skyline Drive, South Mountain and the spillway. Observed a vertical line across the sky at the panorama wrap.

**High benchmark at 176ff2d.** Tools/VerifyCounty.ps1 -Profile on RTX 3070, Development Editor game, DX12, 1920 × 1080 offscreen, 100% resolution, TAA, directional virtual shadow bias 0 and four rays. No dynamic resolution, ray tracing, Lumen, VSync or frame cap. Setup took 3.270 s for 4,829,206 terrain and other procedural triangles, 2,378 chunks, 451,537 total instances and 20 plant meshes. Logged 34 limestone cuts, 15 crop plots, three orchards, five hay plots, 6,000 farm plants, 92,983 thicket placements and 19,217 bank plants. The 60.002 s warmup averaged 124.71 FPS. Three capped frames by warmup end, including a 0.400 s startup frame. No additional caps on the three timed Copper Gap climbs. Each reached 1,606.4 m at 62.5 m elevation with peak lane error 0.52 m. All exceeded 60 FPS with p95 below 20 ms. Worst individual frame 33.494 ms. Timings apply to the measured High revision before the final sky sampler and Showcase changes. The art pipeline also ran local file operations during the test.

| Run | Frames / seconds | FPS | Wall p95 ms | CSV frame p95 ms | Game p95 ms | Render p95 ms | GPU p95 ms | Process MiB |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 14,390 / 120.002 | 119.91 | 10.041 | 9.599 | 5.401 | 9.543 | 9.015 | 4,316 |
| 2 | 14,364 / 120.007 | 119.69 | 10.030 | 9.623 | 5.320 | 9.562 | 9.028 | 4,314 |
| 3 | 14,355 / 120.005 | 119.62 | 10.010 | 9.596 | 5.357 | 9.507 | 8.994 | 4,311 |

**Riding and compatibility.** Tools/VerifyCounty.ps1 -Rate 60 (High at 176ff2d) and -Rate 60 -Quality Showcase (faad284) passed in fixed-step NullRHI game runs. Both recorded 358,642 valid terrain samples, four channels, 38,270 deck probes with zero failures and 0.9829 cm maximum error, 838 spawn checks, 120 ridden turns, six parking U-turns, 1.214 m maximum turn path error and 24/24 roads visited and reloaded. At 176ff2d the Performance -Views run passed with 16 plant models and no enhanced shader logs. VerifyValley.ps1 -Rate 60 and VerifyManual.ps1 -Lap -Rate 60 completed the Valley and Flint Bend laps with zero drops and 0.144 m and 0.498 m peak lane errors. VerifyRide.ps1 -Rate 60 passed with 20 resets. These compatibility runs preceded the Showcase-only additions and sky sampler change.

**Showcase at faad284.** The earlier -Short -Quality Showcase diagnostic averaged 116.43 FPS. Added closer leaf sprays with BuildCountyBotany.ps1 -Fine and -CountyFineOnly on ImportCountyBotany.py and CreateCountyArt.py. Added individual guardrail folds and fasteners, forecourt dressing, edge dirt and additional wear. Used mip zero for the sky texture to avoid the false coarse mip across wrapped longitude. Commandlets completed with zero errors or warnings. The first eight-action build stopped at FlintScene.cpp C2181 on an unbraced logging macro. Added braces and successfully compiled and linked the four-action retry. Tightened the County checks for missing layers. -Views -Quality Showcase returned 21 captures at 1600 × 900, including contrast at 15/15 stations in each mirror. Compared helmet views at the same stations as Sprint 13. Checked 30 PNG dimensions and the local comparison script's station wrap and slider extremes in Node with a stub DOM. No interactive browser test.

The final -Short -Quality Showcase at 1080p logged 4,866,726 procedural triangles, 2,446 chunks, 493,280 instances, 20 plant models and 3.251 s construction. Live rear capture at a configured 20 Hz. Measured 6,834 frames in 60.007 s, 113.89 FPS, 11.172 ms wall p95, 32.978 ms worst frame, 4,374 MiB, three cumulative capped frames and 0.52 m peak lane error. This is one diagnostic run. No three-pass Showcase timing, full interactive ride, packaged build, hardware trial, human motion or photorealism sign-off. Buildings, visible foliage planes, water, missing hands and rear projection remain limitations.

**Final terrain sweep.** -TerrainViews -Quality Showcase verified 120 images at 1600 × 900. In the same NJ heading 1 sky region, measured the mean absolute red difference from the average of the two neighbors three pixels either side over rows 24–155. At column 882 the line went from 7.53 to 0.41 levels. The maximum over columns 840–920 after the change was 0.51. Inspected the updated sky and bank captures. These values describe the affected area only.

## 2026-12-18 — Sprint 13 · Flint County graphics

**Delivery.** a6b1bda contains the [CC0 scan register and rebuild procedure](COUNTY_ART.md), 33 imported textures, ten County materials and three cockpit materials. 91bfbba applies them to the full ride. High retains static glass. Showcase adds live rear imagery and increased near vegetation. Performance selects the earlier renderer. Road geometry, contact, solver, controls and discovery schema are unchanged. No paid content or software installation. This is a visual preview.

**Art pipeline.** Verified the [Poly Haven license](https://polyhaven.com/license). Downloaded the 1K JPEG maps into ignored Saved/CountyScans, pinned the hashes and ran Tools/FetchCountyScans.ps1 against that cache. Ran UnrealEditor-Cmd.exe with the project, -run=pythonscript, PythonScriptPlugin and EditorScriptingUtilities enabled for this invocation, -unattended -nop4 -nosound -NoLiveCoding. ImportCountyScans.py used -nullrhi and imported 33 maps. The initial CreateMirrors.py attempt could not recompile materials without a renderer. Ran it again and ran CreateCountyArt.py with -AllowCommandletRendering -RenderOffscreen -noraytracing. The successful commandlets reported zero errors and warnings. The last vegetation build used -CountyVegetationOnly. No generated image captures or raw source files were added to Git.

**Build and iteration.** UE 5.9 Build.bat MotorcycleSimulatorEditor Win64 Development with the resolved project, -WaitMutex and -MaxParallelActions=4. Initial compile and link succeeded in 21 actions. The first High -Views passed but showed coarse tank grain, bright blank backs on the boards and broad leaf shapes. Reduced finish contrast, added metal backing ribs, refined the leaf cutouts, then reduced their repeating pattern and varied pasture tint. Two subsequent four-action incremental builds compiled CountyRoads and BikeVisuals respectively and linked the DLL. No clean build. Existing MSVC 14.52 preference and Fab/ToolsetRegistry dependency warnings remain.

**Rear visibility.** Tools/VerifyCounty.ps1 -Views -Quality Showcase initially logged a live capture but both panes appeared solid white. Testing the saved images gave contrast on 0/15 road stations per side. Replaced the engine emissive material with an explicit linear HDR sampler, added an image regression test and reran. The pass produced 21 captures including the atlas. Each pane passed 15/15 stations. Verified the centerlines and shoulder behind the bike at Valley Store, a different scene on Copper Gap and the rear guardrail at the cut. This establishes changing imagery across locations. The single shared camera is an approximation.

**Scene.** Final High benchmark startup reported 4,780,920 procedural triangles, 2,386 chunks, 249,920 instances, 19 vegetation models and 2.399 s world construction. Showcase reported 275,420 instances and 2.492 s on the image run. This excludes Editor startup. The detail generator placed 18 crop plots and 21 hydrants. First High 60 Hz verification passed the road and terrain checks, 120 movements and six parking U-turns. The first 120 terrain images predated the last vegetation pass.

**High benchmark.** Ran Tools/VerifyCounty.ps1 -Profile on the RTX 3070, Win64 Development Editor game, DX12 SM6 Epic with TAA, directional VSM bias 0 and four directional rays. Offscreen 1920 × 1080 at 100%, no dynamic resolution, VSync, FPS cap, frame generation, ray tracing or Lumen. The 60.009 s warmup averaged 90.09 FPS. All three 120 s Copper Gap climbs passed 60 FPS and 20 ms p95, also within the 75–90 FPS target. Reached 1,606.4–1,606.5 m along the road and 62.5 m elevation. Peak lane error 0.52 m. Three capped frames by warmup end and zero additional caps during timed runs. The slowest frame was 35.785 ms, so the p95 result does not promise every frame below 20 ms.

| Run | Frames / seconds | FPS | Wall p95 ms | CSV frame p95 ms | Game p95 ms | Render p95 ms | GPU p95 ms | Process MiB |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 10,311 / 120.002 | 85.92 | 13.807 | 13.818 | 4.384 | 13.795 | 13.228 | 4,221 |
| 2 | 10,255 / 120.007 | 85.45 | 13.917 | 13.902 | 4.271 | 13.906 | 13.342 | 4,212 |
| 3 | 10,210 / 120.002 | 85.08 | 13.968 | 13.914 | 4.157 | 13.901 | 13.327 | 4,218 |

Wall counts and elapsed seconds come from the ride. Local Unreal CSVs have 10,311, 10,255 and 10,211 rows respectively, including one extra frame in the last capture. Each p95 uses the corresponding sample count and rank ceil(0.95 × count). The mean of the three rates fell by about 24% from Sprint 12's timed build 8b8bd20. That earlier benchmark predates the last limestone pass. The new timing is route and machine specific.

**Showcase diagnostic.** Tools/VerifyCounty.ps1 -Short -Quality Showcase used the same 1080p setup for 4,889 frames over 60.015 s with the live camera and extra vegetation. Measured 81.46 FPS, p95 17.143 ms, maximum frame 29.519 ms and 4,260 MiB resident. Three caps by the end, including startup. About 10% lower throughput than High on the corresponding first minute. This is one sample, not the three-run PL-09 benchmark.

**Route coverage.** Tools/VerifyCounty.ps1 -Rate 60 -Soak ran Win64 Development Editor -game -nullrhi. The landscape survey passed 358,642 clearance tests, 85,601 shared vertex pairs, four open channels and a 0.7838 peak gradient. 38,270 collision probes with 0.9829 cm maximum deck error, zero seam error to printed precision. All 120 junction movements and six parking turns passed, maximum junction path error 1.214 m. Map, recovery, stall and restart checks passed and discovery reloaded 24/24 in the isolated test. The accelerated tour covered 48 legs and 99,890.9 m in 8,284.38 simulated seconds. Peak line error was 0.599 m. Neither the headless tour nor automated timing measures rider comfort.

**Comparisons.** Tools/VerifyCounty.ps1 -Views -Quality Performance passed, with 4,641,720 procedural triangles in 1,652 chunks, 206,829 instances and 16 vegetation models, matching the earlier scene counts. Checked a rendered view at the guardrail. At 60 Hz in null rendering, Tools/VerifyValley.ps1 -Rate 60 completed the Valley circuit in 668.30 s at 0.144 m peak lane error. Tools/VerifyManual.ps1 -Lap -Rate 60 completed Flint Bend in 375.20 s at 0.498 m. Each logged zero dropped steps. Tools/VerifyRide.ps1 -Rate 60 passed the practice lot with 20 resets. All times for these lap runs are simulated.

**Precision correction.** On 91bfbba, Tools/VerifyCounty.ps1 -TerrainViews passed 120 images at 1600 × 900, five angles on each of 24 roads. Reviewed the contact sheets and inspected the near shoulder at NJ heading 1 in detail. A triangle there showed severe striping. Long-range mesh UVs can quantize at half precision, so FlintScene.cpp now subtracts whole material repeats per face for rock and gravel everywhere. This changes UV generation only. The performance, Showcase, fallback, older rides and accelerated tour above precede this last change.

**Final build and checks.** bbd5ddf compiled FlintScene and the unity module, linked and wrote metadata in five successful incremental actions. Repeated -TerrainViews and reviewed 120 new images, including a direct comparison at Skyline Drive heading 1. The gravel streaks were gone. South Mountain rock layers still show pronounced dark seams up close. Repeated -Rate 60 on High, passing geometry, 120 junction movements and six parking turns with the earlier values. The profiler logged a 343 ms deferred settings application during startup, editor registry and TextureGraph diagnostics. No failed material builds reported on the tested runs. The last UV adjustment was not reprofiled. No fresh 30/120 Hz runs, packaged build, user display session, hardware or physical validation. Keep the [art limits](COUNTY_ART.md#representation-limits) and KI-17 in view during the presentation ride.

## 2026-12-18 — Sprint 12 · Flint County landscape

**Reason.** The director reported vertical walls across the valley, abrupt hills beside Cedar Hollow, a fold cutting across Fire Tower and faceted distant ridges. The old generator stacked independent verges, 85 m skirts, 80 m junction walls, a separate upland surface and skyline strips. The county needed one height per point across the map.

**Change.** 8b8bd20 replaces those pieces with the [road-constrained field](ARCHITECTURE.md#landscape-contract). Each vertex has a world position, smooth normal, tangent, ground color and world coordinates, with additional forest and rock masks. Sampled roots, bank clearances, rock faces, field boundaries, a winding channel, the lake and high road overlooks use the same field. Original procedural content and existing materials only. The graph, lane support, braking, steering, recovery and discovery format remain unchanged. No new installations or imported imagery. The [ride guide](FLINT_COUNTY.md) covers the route.

**Build and iteration.** Ran UE 5.9 Build.bat MotorcycleSimulatorEditor Win64 Development with the resolved project, -WaitMutex and -MaxParallelActions=4. Fixed the first compile failure by including Algo/BinarySearch.h. A four-action incremental link succeeded. The first geometry run failed the 0.95 gradient bound at 1.3053. Replaced a rapid reservoir-width transition with overlapping coves measured by radial distance. The next run passed at 0.7838. A 19-action build added border checks, material masks, rounded canopy clusters in place of visible diamonds and a feathered pavement edge. Adding river bends then exposed a 1.6622 gradient at (-80, -5440) m, where the coarse north-south grid meets fine east-west sampling. Corrected the smoothing weights to account for the metre spacing on each axis. A four-action incremental compile and link succeeded with that correction. No clean rebuild. Existing MSVC 14.52 preference, Fab/ToolsetRegistry dependency and unavailable non-Windows platform diagnostics remain.

**Geometry.** Tools/VerifyCounty.ps1 -Rate 60 in Win64 Development Editor -game -nullrhi at 8b8bd20. The entire 1,603 × 1,279 grid had 4,094,712 valid triangles and a peak gradient of 0.7838 at the dam bank. The submitted 85,601 shared pairs agreed on position, normal, color and both UV channels. Plane interpolation error at the sampled border cells rounded to zero at eight decimals in metres. All 358,642 nominal pavement probes had clearance, minimum 0.0824 m and maximum outside the river corridor 0.2028 m. Four open channels under the bridge spans. The separate collision survey passed 38,270 probes with maximum deck error 0.9829 cm and no seam error to printed precision. The rider completed 120 movements and six parking turns at 60 Hz. The terrain gradient is a scenery constraint. Maximum road grade remains 10.901%.

**Rendered inspection.** Tools/VerifyCounty.ps1 -Views generated 21 district and map captures before the river bend and metric smoothing changes. Expanded -TerrainViews from eight sites to all 24 roads. The corrected build passed 120 fresh 1600 × 900 captures, five 90° helmet views spaced 72° apart at each station. Reviewed Fire Tower, Cedar Hollow, Hurricane Creek, the Skyline Drive outlook, crossings and other districts. The old folds and vertical walls were absent in the inspected views. Each capture holds a stationary bike. No exhaustive coverage between stations or in-motion human review is implied. Screenshots, profiling and rider data remain local.

**PL-09 at 8b8bd20.** Tools/VerifyCounty.ps1 -Profile on the RTX 3070 with DX12 SM6, Epic, TAA, County shadow overrides, no Lumen or ray tracing, offscreen 1920 × 1080 at 100%, dynamic resolution and VSync off, no frame generation or FPS cap. Warmup averaged 115.13 FPS for 60.002 s. Three timed climbs met both 60 FPS and 20 ms p95 targets. Each reached 1,606.4 m along Copper Gap at 62.5 m elevation, peak test rider error 0.52 m. Three capped frames by warmup end, no new caps over the three runs. Longest single frame was 28.830 ms. Percentiles use rank ceil(0.95 × frames).

| Run | Frames / seconds | FPS | Wall p95 ms | CSV frame p95 ms | Game p95 ms | Render p95 ms | GPU p95 ms | Process MiB |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 13,514 / 120.004 | 112.61 | 10.697 | 10.604 | 4.500 | 10.605 | 10.029 | 4,007 |
| 2 | 13,421 / 120.003 | 111.84 | 10.721 | 10.666 | 4.381 | 10.664 | 10.082 | 4,006 |
| 3 | 13,373 / 120.005 | 111.44 | 10.769 | 10.716 | 4.385 | 10.713 | 10.129 | 4,013 |

Compared with the prior three runs on the same route, mean FPS fell about 14% and resident process memory rose about 430 MiB. This profile predates the final limestone detail. Results apply only to the scripted climb on this PC.

**Final presentation pass.** South Mountain showed repeated rounded slabs and stretched vertical texture detail. 0125680 varies the fracture dip and heights, adds grounded fragments and maps steep County faces on a vertical plane. Six incremental build actions succeeded, compiling CountyRock, FlintScene and the unity module and linking the editor DLL. Repeated -TerrainViews on this build and inspected the 120 new views in groups plus closer looks at South Mountain. The old terrain walls and folded surfaces were absent in the reviewed images. The rendered build reported 37 rock cuts, 4,641,720 procedural triangles in 1,652 chunks, 206,829 instances, 16 vegetation models and 2.048 s scene setup, excluding editor startup. Limestone still has pronounced seams up close. The current materials, ground cover and water are provisional.

**Final ride tests.** On 0125680, ran VerifyCounty.ps1 -Rate 30, -Rate 60 -Soak and -Rate 120 serially. All three repeated the terrain measurements and passed each of the 120 legal through movements and six parking U-turns. Peak test-line errors were 1.195, 1.214 and 1.219 m respectively. Each checked both directions, hill braking, map controls, restart and recovery, and 24/24 isolated discoveries on reload. The 60 Hz tour covered 48 directed legs in 8,284.38 simulated seconds and 99,890.9 m with peak path error 0.599 m, reaching 199 m elevation. This is accelerated, headless coverage.

**Course regressions.** At 60 Hz, VerifyValley.ps1 completed the Valley lap in 668.30 simulated seconds with 0.144 m peak lane error. VerifyManual.ps1 -Lap completed Flint Bend in 375.20 s with 0.498 m peak error. Both logged zero dropped steps. VerifyRide.ps1 passed the practice lot with 20 resets. These were Win64 Development Editor game runs with null rendering.

**Final motion check and limits.** VerifyCounty.ps1 -Short ran 60.002 s on the same offscreen 1080p setup after the stone revision. It recorded 6,920 frames, 115.33 FPS, 10.553 ms p95, 30.689 ms maximum, 4,039 MiB process memory and three cumulative capped frames. A full three-run benchmark was not repeated after this visual detail change. Neither timing check covers every district. Human review on the actual display, abrupt foliage transitions, flat water, the occasional repetitive stone silhouette, signs-only navigation and extended sessions remain open. Off-road riding, controller hardware and real-world validation are outside Sprint 12.

## 2026-12-17 — Flint County · Sprints 08–11

**Scope and decisions.** The director requested a single playable delivery after enjoying the Valley mountain roads. Built the full county in one graph. Cumulative topology checks use subgraphs of the final layout. The original four separate art and performance gates were combined, so a pass for one location cannot establish all four. The 31.111 plan miles allow longer bends and approaches than the proposed 24.01 miles. This is fictional geography. Existing Valley, Bend and lot launchers remain available.

**Implementation.** 59bfcc1 introduced County.cmd, the graph in County.cpp, movement and recovery in AssistedRide and MotorcyclePawn, the FlintScene deck, terrain, roads, landmarks, vegetation and atlas. 4947016 added shared sign and map directions, closed limestone faces, map spacing, test rides and a separate rendering budget for County. [Launch and controls](RIDE_GUIDE.md#flint-county-free-ride) · [assumptions](PHYSICS_SPEC.md#county-roads) · [routes](FLINT_COUNTY.md#four-rides-through-the-same-county). Uses existing project and engine materials. No additional software, outside assets or map imagery. Captures, CSV timings, settings and discovery stay local.

**Build.** Ran UE 5.9 Build.bat MotorcycleSimulatorEditor Win64 Development with the resolved project, -WaitMutex and -MaxParallelActions=4. Fixed implicit grid coordinate narrowing and a test pointer deduction error. The 13-action incremental integration build compiled County and linked. Later incremental builds included changed test files and relinked. The last wheel change built in six actions. The post-checkpoint repeat reported up to date with zero build actions. No clean rebuild. Existing MSVC 14.52 preference, Fab/ToolsetRegistry and unavailable non-Windows platform diagnostics remain.

**Network.** Ran Tools/VerifyCounty.ps1 per the [test plan](TEST_PLAN.md#flint-county) on the Flint Bend level with County, ManualRide, WheelRide and BalanceRide. The four stage subgraphs measured 9.011, 16.621, 25.456 and 31.111 miles with 2, 4, 9 and 11 independent cycles. All remain connected with any one road removed. The complete network has 14 junctions, 24 roads and four crossings. 32,828 lane samples, 838 recovery samples and 38,270 deck probes recorded no geometry failures. Peak deck error 0.9829 cm, seam error and angle rounded to zero. Highest point 199 m above the river datum, peak absolute grade 10.901%. The stacked-deck check is an artificial 12 m separation in a copy of the geometry. No live overpass is claimed.

**Development findings.** Resolved ambiguity at the far corner of the tower lot by testing its owning apron before nearby arms. Replaced a weak reverse reset check with a held R and a required increment of the pawn reset count. Verified a deliberate clutch stall, I restart inside East Fork, and R back to the earlier lane. The first automated 60 Hz turn test ran wide from Rattlesnake Cut to Overlook Road, 4.76 m error at 17 mph with both contacts. Replaced the test rider's tight quadratic apex with a tangent arc and reduced approach demand from 7.8 to 5.9 m/s. Production steering and grip stayed unchanged.

**Tour.** VerifyCounty.ps1 -Rate 60 -Soak drove the possessed bike through the 48 directed links with a single launch in the tour. The movement component received test rider commands in batches against real scene queries. 99,890.9 m over 8,284.38 simulated seconds, 0.599 m peak path error, 105.9 s applying front pressure and 199 m peak elevation. No unexpected link, crash, fall or sampled contact loss. This accelerated headless run excludes real-time input timing, rendering and audio. The separate short movement tests reset between turns.

**Initial frame budget.** VerifyCounty.ps1 -Profile with the original Valley rendering settings, offscreen DX12 SM6, Epic scalability, TAA, hardware ray tracing available, RTX 3070, 1920 × 1080 at 100%, no VSync, dynamic resolution, frame generation or FPS cap. A 60 s warmup preceded three 120 s first-gear climbs with the live pawn and muted mixer. Frame count divided by elapsed time gave 60.23, 60.07 and 59.54 FPS. Wall-clock p95 was 29.076, 29.185 and 29.265 ms. Failed PL-09. Engine CSV game-thread p95 was 5.06, 4.79 and 5.11 ms and GPU p95 28.04, 28.32 and 28.39 ms. Four capped frames by warmup end, no additional caps over those three samples. The next build limits the range of close tree models, omits grass shadows, lowers the directional virtual shadow resolution and sample count, and disables ray tracing and Lumen lighting for this launcher only.

**Final headless checks.** At 30, 60 and 120 Hz with a 120 Hz model, VerifyCounty.ps1 passed all 120 non-U-turn movements per rate, peak test rider path errors 1.195, 1.214 and 1.219 m respectively. These measure tracking of the chosen test line. They do not certify lane discipline at higher speeds. At each rate, the tests verified M/G, held W inhibited on resume until released, no road credit at 24 jump stations, Home, R in reverse on Copper Gap and the East Fork stall sequence. The simulated rider earned 24/24 road IDs and a new map object read all 24 from the isolated automation file. A separate U-turn in each of the six lots verified the final parking direction. Fixed the atlas using a stale approach heading in lots and made rearm and USB loss prompts override H. Actual USB hardware and live focus changes remain unverified.

**Hill starts and stops.** Brief 25–26% throttle launches stalled uphill, including an attempt that added throttle too late. The revised test releases the clutch over 1.8 s and increases from 25% to 54% while engaging. The initial downhill stop left 0.012 km/h of chassis creep with both wheels stopped. WheelDynamics now tests the remaining brake and tire impulses before accepting rest. The final uphill and downhill checks on Hurricane Creek in first with clutch pulled during braking, 52% front and 30% rear, recorded exactly zero ending speed and a running motor at all three rates. Peak speeds were 4.97–5.00 m/s uphill and 6.13–6.17 m/s downhill.

**Regressions.** Win64 -game -nullrhi at 60 Hz. VerifyValley.ps1 completed one lap in 668.30 simulated seconds with 0.144 m peak lane error and zero dropped steps, including after the hill correction. VerifyManual.ps1 -Lap completed Flint Bend in 375.20 s with 0.498 m peak error and no dropped steps. VerifyRide.ps1 passed the lot with 20 resets. Those flat runs preceded the descent-only correction. VerifyManual.ps1 -BalanceRide subsequently passed with 3,110 checked samples across two loops and zero lost events.

**Presentation.** VerifyCounty.ps1 -Views passed with 21 new 1600 × 900 offscreen captures, comprising the parked atlas, 15 road or landmark samples and five additional approaches. Reviewed the board at Hickory Rise, Copper Gap split, red truss, tower return, East Fork HUD and dam crossing. Adjusted floating-looking limestone faces, legend overlap and the sparse skyline at high junctions. The final rendered scene reported 904,904 procedural triangles, 2,043 chunks, 97,679 instances, 12 vegetation models and 0.898 s of scene assembly in this views run. This excludes Editor startup. Simplified lighting, coarse banks, repeated trees, short sightlines, billboard backs and pop-in still merit review. No direct visual asset imports.

**Timing harness correction.** The first optimized warmup reached 129.98 FPS at 9.472 ms p95. A reset immediately afterward was sampled before the first fixed step populated contacts, causing the verification to fail. The harness now waits out the first fixed interval at the reset, leaving the contact requirements intact. The final four-action incremental build compiled and linked this change.

**Final offscreen PL-09.** Repeated the same 1080p configuration with County rendering settings. The 60.005 s warmup averaged 129.26 FPS. All three measured Copper Gap climbs met the 60 FPS and 20 ms p95 targets. Each ended at road station 1,606.4 m and height 62.5 m. Peak lateral error was 0.52 m. The cap count stayed at three from warmup end to finish. The table uses wall-clock frame intervals and the engine CSV percentiles, sorted at rank ceil(0.95 × frames).

| Run | Frames / seconds | FPS | Wall p95 ms | CSV frame p95 ms | Game p95 ms | Render p95 ms | GPU p95 ms | Process MiB |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 15,813 / 120.006 | 131.77 | 9.526 | 9.214 | 4.990 | 9.172 | 8.516 | 3,577 |
| 2 | 15,491 / 120.004 | 129.09 | 9.603 | 9.323 | 4.837 | 9.302 | 8.675 | 3,582 |
| 3 | 15,445 / 120.001 | 128.71 | 9.626 | 9.374 | 4.696 | 9.345 | 8.765 | 3,584 |

**Open.** Test the actual demo display, busiest junction and widest vista over longer sessions. One short sequence cannot exclude memory leaks. The hour-plus tour was accelerated and preceded the final low-speed hold correction. A real-time hour with repeated restarts and reversals, every reset permutation, human signs-only navigation, the hardware controller and physical validation remain open. No traffic or off-road terrain simulation. See KI-15 and R04.

## 2026-12-17 — Flint County planning

Checked the proposed network as an undirected graph. The final 24 links total 24.01 planned miles including the current loop. All 14 nodes have at least three connections. Removing any one road left every other location reachable at each proposed stage. The example itineraries totaled 5.51, 8.86 and 7.32 miles. This checks the design arithmetic and connectivity only. Road geometry, terrain clearance and in-game navigation remain untested.

The director reported completing a full Valley ride and preferred the mountains and hill climb. Proposed [Flint County](FLINT_COUNTY.md) under R01, bringing junctions ahead of the broader visual overhaul. Reviewed the loop geometry, movement, reset, lap and HUD assumptions. The design keeps the Valley as a comparison and prioritizes Copper Gap. Mileage and locations beyond the existing route are targets. Documentation only. No gameplay, configuration or assets changed. No build, gameplay test or physical validation for this plan.

## 2026-12-17 — Sprint 07 · Flint River Valley preview

**Scope.** The director selected a fictional North Alabama demo over broad network coverage. Checkpoint 27b83a4 keeps the two older courses and adds [Valley.cmd](../Tools/Presets/Valley.cmd), a 9,188.49 m loop across farms, two river spans, limestone cuts and a ridge, with 11 stops. Heights, scenery and gradients are invented. The director's screenshots informed the layout. No map imagery, asset pack, personal recording, hardware profile or capture is included in this change. [Architecture](ARCHITECTURE.md#flint-river-valley) and [provisional grade model](PHYSICS_SPEC.md#valley-grades).

**Build.** UE 5.9 Build.bat MotorcycleSimulatorEditor Win64 Development -Project=<absolute uproject> -WaitMutex -MaxParallelActions=4. Fixed the include order and stopped using primitive collision helpers for the volumetric cloud scene component after the first failure. The next seven-action build succeeded. First render exposed gray trees and a missing instanced usage flag. Ran UnrealEditor-Cmd.exe <project> -run=pythonscript -script=<absolute Tools/CreateValley.py> -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -nop4 -nosplash -nosound -AllowCommandletRendering -RenderOffscreen -NoLiveCoding. Quoted the plugin list after a PowerShell parse failure. Saved M_ValleyLeaves with zero errors and one deprecated usage setter warning. Updated the generator to the recommended setter after generation. The generator skips existing assets and the new setter path was not rerun. Resolved float literal warnings. Successful seven- then eleven-action incremental builds included compilation and linking. Post-commit checks with and without -NoUBTMakefiles reported up to date and ran zero actions. MSVC 14.52 newer than preferred, Fab ToolsetRegistry dependency and non-Windows SDK notices persist.

**Game tests.** Ran [VerifyValley.ps1](../Tools/VerifyValley.ps1) serially with -Rate 30 and -Rate 60 in standalone null RHI. Actual possessed manual bike started, selected first, launched, shifted to second and used automated analog throttle and steering for an ordered lap. Both recorded 668.30 s in the lap phase, peak 13.964 m/s and zero dropped frames. Maximum lane errors 0.134 and 0.144 m, peak rolls 8.145° and 8.130°. Both passed contact, height and fall checks. Maximum height 90.21 m and grades −7.01% to +7.62%. The isolated two-second grade check from 14 m/s ended at 14.413 downhill, 13.327 level and 12.240 m/s uphill. Flint Bend VerifyManual.ps1 -Lap -Rate 60 passed with 375.20 s, peak roll 17.452°, 0.498 m maximum lane error and zero dropped frames. VerifyManual.ps1 -BalanceRide -Rate 60 passed two loops and 3,110 trace samples with zero loss. VerifyRide.ps1 -Rate 60 passed the assisted lot with 20 resets.

**Rendered checks.** -Views on the same map container at 1600 × 900 offscreen with temporal AA and muted mixer. Scene construction reported 4,566 spans, 424,800 procedural triangles excluding instanced meshes, 41,373 instances, 12 vegetation models and 0.463 s setup. The first timing pass counted zero frames because of the previous two-second gate. Fixed the gate. Reviewed 11 local helmet captures including cleared fields, truss, chevrons and High Bluff. Station cycling, hiding/restoring panels, on-grade R and Home passed. -Motion launched from Flint Crossing and ran past the truss. From the second-gear shift, 1,072 frames averaged 12.10 ms, p95 23.51 ms and maximum 34.91 ms. Four early capped frames preceded the test sequence, none added in motion. Audio callbacks checked, no listening test. Optional profiler DLL load notices persist.

**Open.** See KI-14. No 120 Hz Valley run, deliberate rail strike, clean build, packaged test, physical validation, human demo ride or sustained PL-09 test. Roadside drives and the wider free-roam network remain deferred to R01.

## 2026-12-17 — Sprint 06 trail braking follow-up

**KI-13.** The director reported that both brakes seemed to straighten the bars. In an isolated copy of the previous solver run with stand-in Unreal math types at about 30 mph in second, a right turn with an immediate full front or rear step produced −8.02° or −17.79° bars after 0.5 s. The rear lean request fell to zero. A ramp alone still produced reversals. These exploratory probes are local. The following acceptance measurements use the actual UE module.

**Build.** UE 5.9 Build.bat MotorcycleSimulatorEditor Win64 Development -Project=<project path> -WaitMutex -MaxParallelActions=4 succeeded. First incremental build ran 12 actions. After code checkpoint d39b92d, four actions compiled the unity module, linked the library and DLL and wrote target metadata. MSVC 14.52 remains newer than preferred, Fab still warns about ToolsetRegistry and validation notices for other platforms persist. No clean build or other target.

**Implementation.** [Digital pressures](../Source/MotorcycleSimulator/RiderController.cpp) build and ease separately. Shift holds a tunable light target. A trigger or mapped physical axis bypasses digital shaping. [Shared grip](../Source/MotorcycleSimulator/WheelDynamics.cpp) apportions force using prior slip. [Balance control](../Source/MotorcycleSimulator/RiderBalance.cpp) separates requested lean from the instantaneous axle reserve, uses nominal cornering stiffness and eases the rear-slip correction in near saturation. F3 plots four seconds of commands and absolute lean. [Ride guide](RIDE_GUIDE.md#try-trail-braking-in-the-simulator) and [replay instructions](TEST_PLAN.md#countersteering-and-balance).

**Turn comparison.** [BalanceChecks](../Source/MotorcycleSimulator/BalanceChecks.cpp) closed the throttle from the same established turn, applied one brake over the default 0.45 s full stroke, held until 0.5 s and tapered off. Left and right passed, including steering sign, grip limits and recovery. At 0.5 s in the right turn the course change included both heading and sideslip.

| Input | Speed (mph) | Bar angle | Lean | Course change |
| --- | --- | --- | --- | --- |
| Coast | 27.94 | +3.43° | 34.04° | 14.75° |
| Front 25% | 26.72 | +3.77° | 34.08° | 15.10° |
| Front 50% | 25.78 | +3.60° | 34.21° | 14.98° |
| Front 100% | 24.80 | +1.42° | 34.44° | 13.79° |
| Rear 25% | 27.44 | +3.57° | 34.06° | 14.87° |
| Rear 50% | 27.10 | +2.53° | 34.20° | 14.31° |
| Rear 100% | 27.03 | +1.92° | 34.29° | 13.92° |

**Runtime.** VerifyManual.ps1 -BalanceRide passed at 30/60/120 Hz with 3,156/3,110/3,096 rows and no dropped fixed steps. 10,407 balance steps and 16,931 wheel steps passed in each run. Both tires still locked under hard combined braking on grip 0.35. Speed loss over 250 ms was 0.795 m/s versus 1.988 m/s at grip 1.05. On Flint Bend the controller went from 66.7/63.0/61.1% front pressure to 25% while turning, reached 19.74/19.72/19.27° lean at the hold check and released to zero with positive yaw. Shift + S, a simulated trigger step, brake isolation and the history reset passed. The injected right turn on the straight runs onto the shoulder. Use the lap for lane tracking.

**Orchard bend.** VerifyManual.ps1 -Lap at 30 and 60 Hz used continuous automated steering with actual controller brake inputs. Space rose to 51.9%, Shift reduced it to 25% while leaning left up to 6.44°/6.42°, then releasing the brake brought it to zero. Speed dropped from 13.70 to 11.17 m/s. Lateral offset at release was −0.143/−0.149 m. Both runs completed the full loop in 375.20 simulated seconds from handover, maximum lane error 0.491/0.498 m with no dropped steps.

**Presentation and regression.** The first -Views readback delayed one frame 181 ms while the digital ramp advanced at most 66.7 ms. The trail exit check initially failed because it used uncapped frame time. Timed the check against the same capped time as the controller. Repeat passed, 2,982 samples, 1,336 mixer callbacks and 14 capped frames including four startup frames. Inspected ManualTrail and ManualBrake captures for pressure, lean and the four-second graph. VerifyRide.ps1 -Tuning -ManualRide -WheelRide with and without -BalanceRide passed at 30 Hz, covering v5 originals, new saves, prior wheel profiles and partial-profile rejection. At 60 Hz the prior wheel and classic manual cycles passed with 2,204 and 1,848 samples. Assisted course and -Inputs also passed.

**Limits.** The digital ramp, combined-slip split, nominal stiffness and rider corrections are provisional. An abrupt analog application or prolonged high pressure can cause opposite steering, sideslip and falls. The automated turn comparison does not establish a safe braking envelope. No physical lever, rider assessment, real-world validation, standalone no-capture mixer run or graphical crash test in this follow-up. Personal setups, images, traces and temporary probe programs stay local.

## 2026-12-17 — Sprint 06 countersteering, lean and balance

**D02 software checkpoint 9746154.** [Manual.cmd](../Tools/Presets/Manual.cmd) selects the dynamic bike. Use wheels or classic for comparison. [RiderBalance.cpp](../Source/MotorcycleSimulator/RiderBalance.cpp) integrates the bars, slip and lateral forces, side velocity, yaw and roll. The [movement component](../Source/MotorcycleSimulator/AssistedRide.cpp) sweeps the resulting velocity and heading. The fork and helmet follow the completed state. [F3](../Source/MotorcycleSimulator/PracticeGameMode.cpp) shows bar and lean angles, slip, rates and assistance. F2 adds eight handling values in the separate v5 profile. See the [model and limits](PHYSICS_SPEC.md#countersteering-and-balance) and [replay commands](TEST_PLAN.md#countersteering-and-balance).

**Build.** UE 5.9 Build.bat MotorcycleSimulatorEditor Win64 Development -Project=<project path> -WaitMutex -MaxParallelActions=4 succeeded. First build ran 19 actions. After checkpoint, the working set changed and four actions compiled the unity module, linked the library and DLL and wrote target metadata. Incremental builds, no clean rebuild. MSVC 14.52 remains newer than preferred and Fab warns about its ToolsetRegistry dependency. Platform validation notices for other targets remain. Only Win64 exercised.

**Isolated verification.** [BalanceChecks.cpp](../Source/MotorcycleSimulator/BalanceChecks.cpp) passed 7,311 simulated steps alongside 16,931 wheel steps. Static loads at 265 kg with grip 1.05, full right for 0.75 s then release for 3 s. Left mirrored within tolerance. Positive values mean right. Early bar is the extreme in the first 150 ms.

| Simulated speed | Early bar | Lean at release | Yaw at release | Lean after recovery |
| --- | --- | --- | --- | --- |
| 5 mph | +7.092° | +4.712° | +0.484 rad/s | +0.0008° |
| 30 mph | −2.373° | +28.583° | +0.458 rad/s | +0.0001° |
| 60 mph | −0.805° | +27.349° | +0.226 rad/s | +0.0084° |

- At 30 and 60 mph the opposite torque and bar motion appeared on step 1. Lean crossed 1° on steps 19 and 21. Right yaw exceeded 0.02 rad/s on steps 51 and 57. Peak artificial roll support reached 767 N·m at 60 mph. With both aids off at 30 mph a 100 ms right press produced −2.642 N·m, −1.53° bars and +0.055° lean.
- At 5, 30 and 60 mph 100 ms intent reached 38.64%, 33.03% and 28.10%. All three reached at least 99.99% after 3 s. Sustained reversals and invalid-input recovery passed. At 60 mph a 100 ms tap peaked at 4.70° lean. Scripted angle replay bypassed response settings. A parked 6° perturbation recovered to 0.0002° with support and crossed the fall limit at step 130 without. Sustained loss of both contacts latched.
- In 250 ms of combined braking after corner entry the speed losses were 2.004 m/s on grip 1.05 and 0.823 m/s on 0.35. Both tires locked in the latter. The first integrated low-grip trial spun out under engine braking before brake application. Limiting assisted lean by both remaining budgets and correcting rear slip brought the same turn and release back under control.

**Runtime.** Serial unattended Development game on Flint Bend. VerifyManual.ps1 -BalanceRide at 30/60/120 Hz passed with 2,852/2,818/2,807 trace rows, no lost rows or capped frames. Two normal cycles, low-grip steering, braking and a third launch with support disabled. The bike reached 55° at 0.667/0.650/0.642 s after the steering command. Starter inhibition, R and parked recovery passed. VerifyManual.ps1 -Lap completed all eight sectors with continuous automated inputs in second. At 30/60 Hz elapsed simulated time from handover was 375.00/374.98 s, maximum lane error 0.491/0.498 m, peak 13.699 m/s and 17.453° lean, no dropped steps.

**Presentation and comparisons.** The initial fall screenshot coincided with a starter tap and recovery timed out with invalid input. Kept that tap in non-capture runs to avoid a stale edge during readback. Repeat -Views passed with 2,739 rows and 1,227 callbacks. Visually checked the helmet lean, balance panel and bike-down prompt at 1600 × 900. Thirteen capped frames including four at startup. Separate -Mixer passed with 2,806 rows, 1,175 callbacks and four capped frames, all at startup. F2 -Tuning -ManualRide -WheelRide with and without -BalanceRide passed at 30 Hz, including named and session import, malformed input rejection and source preservation. At 60 Hz VerifyManual.ps1 -WheelRide and classic passed with 2,204 and 1,848 rows. VerifyRide.ps1 default and -Inputs passed. Profiles, recordings and captures stay local.

**Open.** No foreground rider test, physical controller run, road comparison, human listening assessment, physical validation or crash contact test. The lap controller uses continuous input. Keyboard feel remains a rider judgment. The roll support, passive steering, lateral tire model, upright box and fall cutoffs are provisional. See KI-11 and KI-12.

## 2026-12-17 — Sprint 05 wheel dynamics and traction

**D01 at 33df8ae.** [Manual.cmd](RIDE_GUIDE.md#try-wheel-dynamics) now selects independent rotating wheels on the manual MT-07. Classic mode keeps the previous rolling constraint. A bounded implicit impulse solve couples the engine to the rear tire, with separate brake demands, per-wheel support, sprung load transfer and limited lateral grip. [Physics assumptions](PHYSICS_SPEC.md#wheel-dynamics) include the artificial steering and balance assists. F3, fork, swingarm and helmet reflect the completed state. F2 gives wheel mode eight extra controls and a separate preset directory. No changes to rider files, engine installation or the local voice recording.

**Isolated checks.** [WheelChecks](../Source/MotorcycleSimulator/WheelChecks.cpp) passed 16,931 fixed steps per run. Half front braking gave 3.2566 m/s² deceleration vs 3.2528 by the ideal rolling estimate. Measured front transfer was 368.79 N vs 369.85 from the steady moment balance. Deflections were +14.77 / −10.55 mm. The original tire plateau gave 43.041 / 90.839 m with both brakes. Added a provisional 15% loss at high slip, a static front brake hold, slide recovery checks, six locked reductions, an overspeed guard test and two parameter-limit sweeps. Final 60 mph stops on level ground in neutral, excluding reaction time, were as follows.

| Peak grip | Front only | Rear only | Both | Lock with both | Peak front compression with both |
| --- | ---: | ---: | ---: | --- | ---: |
| 1.05 | 54.047 m | 97.896 m | 43.832 m | Rear | 38.4 mm |
| 0.35 | 168.915 m | 203.101 m | 104.197 m | Both | 17.8 mm |

Both hard launch trials registered spin. At 1.5 s after starting lever release the dry bike reached 8.752 m/s and the low-grip bike 2.024 m/s. Repeating low grip gave identical speed. At 20 m/s with low grip and a 0.5 rad/s request, assisted yaw was 0.1722 rad/s coasting and dropped to zero during hard braking. Both wheels recovered on release. These compare simulation runs only.

**Runtime.** Tools/VerifyManual.ps1 -WheelRide passed two controller-driven Flint Bend cycles at each -Rate 30, 60 and 120 with 2,224 / 2,200 / 2,195 samples and zero loss. The low-grip turn at 60 Hz measured 11.98 m/s, yaw 0.261 rad/s and 488.0 / 340.9 N lateral forces before braking. -Views passed with 2,153 samples, seven captures and 989 callbacks. -Mixer passed with 2,192 samples and 933 callbacks. Both loaded the rider audio with muted final output. Inspected the instrument panel, dive and the exterior skid at 24 mph with front wheel 0 RPM, rear 204 RPM and front lock alert. Views capped eleven frames including four at startup and the first pull took 199 ms around capture. Mixer capped four at startup. KI-01 remains open.

**Tuning.** Tools/VerifyRide.ps1 -Rate 30 -Tuning -ManualRide -WheelRide on the lot initially failed a Sprint 04 assertion that road speed must always fall on resume. The rear was spinning. Kept the zero clutch torque check and required decreasing translational plus wheel energy and a return to rolling. In the final run road speed rose from 18.105 to 18.552 km/h while rear rotation fell from 58.81 to 16.63 rad/s and combined energy from 4,727.2 to 3,706.3 J. The 39-field check passed including unit conversions, manual import with originals byte-identical, malformed rejection, reset and 2.000 m/s² and 21.600 km/h caps. Inspected the Wheels tab at 1600 × 900.

**Build and regression.** UE 5.9 `Build.bat MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=4` compiled and linked. Corrected the initial matching-header diagnostic and shadow warnings. A four-action unity rebuild after the code checkpoint repeated the 60 Hz pass with 2,200 samples. Existing MSVC preference, Fab and non-Windows SDK notices remain. Tools/VerifyManual.ps1 -Rate 60 passed classic with 1,846 samples. Tools/VerifyRide.ps1 passed classic manual tuning at 30 Hz, assisted, legacy and input checks at 60 Hz. Tools/VerifyEngine.ps1 passed 2,880 steps. Automated inputs used standalone Unreal processes. Interactive riding, hardware, real-world braking and suspension validation, endurance, full course performance and packaging remain open. D02 covers steering and balance. No ABS or crash behavior is claimed.

## 2026-12-17 — Manual ignition and limiter feedback

**M08 and E02 follow-up c722025.** The manual MT-07 now spawns parked in neutral and waits for a starter command. Repositioning preserves the off state, cancels an unfinished crank and retains quick idle recovery after riding or stalling. The HUD distinguishes parked from stalled. The neutral bench and automatic ride keep their prior startup. [Audio changes](ARCHITECTURE.md#manual-drivetrain-and-audio) leave the torque cut and RPM thresholds unchanged.

**Sound.** The preceding mix suppressed the pressure stroke during ignition cuts. Auditioned generated previews before and after the change. With a quieter crank-synchronous pumping stroke, the neutral cut/firing RMS ratio rose from 0.0526/0.2863 (18%) to 0.1503/0.2859 (53%). The quietest 1/60 s window during sustained limiting measured 0.1278. All 25 cuts rendered with 254 skipped firings. In third gear the quietest of 14 cut frames measured 0.1415 before lift at 85.6 mph. At the same test gain, recorded starter RMS rose from 0.0908 to 0.1199 (+2.4 dB) and idle from 0.0955 to 0.1203 (+2.0 dB). The ignition preview peaked at 0.5684 and the fallback at 0.6600. Rider perception and real exhaust matching remain open.

**Verification.** UE 5.9 `Build.bat MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=4` succeeded with 12 actions, then six after adding checks. Existing MSVC preference and Fab dependency warnings remain. Ran Tools/VerifyManual.ps1 at -Rate 30, 60 and 120, -Views and -Mixer. All five Flint Bend runs passed two cycles with 1,872 / 1,846 / 1,841 / 1,792 / 1,837 trace samples and none lost. Each reported one I event and 36 starter steps to 1,350 RPM. Fixed runs verified throttle and R could not start the bike. Live runs started directly from spawn. Inspected the new helmet screenshot at 0 RPM in neutral with the start prompt. The live runs loaded the local audio and reported 835 / 795 mixer callbacks with final output muted. Views capped nine frames including four at startup and the first clutch pull took 203 ms around capture. Mixer capped only four startup frames with 78 / 77 ms pulls.

**Other modes.** Tools/VerifyRide.ps1 passed -Rate 30 -Tuning -ManualRide on PracticeLot with ignition off, starter input and a running launch. The same script passed at 60 Hz separately for -Inputs, the assisted ride and -LegacyRide. Tools/VerifyEngine.ps1 passed 2,880 steps. No physical controller or interactive speaker check. Kept this follow-up local for the next milestone.

## 2026-12-17 — Rider MT-07 ignition audio and blue-violet instruments

**Scope.** E01 and E02 presentation update edf925c. Decoded the phone soundtrack locally at 48 kHz PCM16 and ran `python Tools/PrepareEngineAudio.py <soundtrack.wav>`. The optional [local recording](ARCHITECTURE.md#manual-drivetrain-and-audio) supplies the starter, first firing, idle and deliberate shutdown. Shortened the roughly 0.6 s starter to match the existing 0.3 s sequence. Corrected a discarded loop crossfade. The adjacent-sample difference at the wrap dropped from 0.0650 to 0.0026 of full scale. No drivetrain or input changes. Original media, extracted sound and test captures remain outside Git.

**Audio.** Auditioned the generated 11 s preview. The local mix peaked at 0.5684. Starter, catch, idle and shutdown RMS were 0.0908, 0.1678, 0.0955 and 0.0852. The fallback peaked at 0.6138. Both passed silence, aborted start and resume checks. The neutral preview retained 25 of 25 limiter events. The synthetic coast regression passed. Higher revs and stalls use synthesis. A short idle loop can repeat audibly. Gain, nominal idle pitch and the crossover need rider feedback and matched recordings. No physical or speaker calibration.

**Manual ride.** Ran `Tools/VerifyManual.ps1` separately with -Rate 30, 60 and 120, -Views and -Mixer on Flint Bend. All passed two cycles each with 1,724 / 1,696 / 1,691 / 1,677 / 1,693 trace samples and none lost. Both live runs reported local recording loaded with 785 and 737 callbacks and muted final output. Views capped eight frames including four at startup, with a 417 ms initial clutch pull around capture. Mixer capped four at startup and measured both pulls near 82 ms. Corrected the initial backlight material and inspected 1600 × 900 helmet views at idle, second gear and stall. The final ready view showed 8:25, 0 mph, neutral and five tach segments at 1,335 RPM. The small scale needs rider review. The fuel graphic stays full and session mileage replaces the odometer.

**Build and regression.** UE 5.9 `Build.bat MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=4` compiled and linked, including a four-action unity rebuild after the code checkpoint. Existing MSVC preference, Fab and SDK notices remain. After rebuilding, Tools/VerifyEngine.ps1 passed 2,880 steps. Tools/VerifyRide.ps1 passed at 60 Hz for assisted, -LegacyRide and -Inputs, plus -Rate 30 -Tuning -ManualRide. USB hardware, long trip rollover and rider listening on the live device remain untested.

## 2026-12-17 — Engine braking audio follow-up

**Finding.** The rider reported that the upper note disappeared on closing the throttle and the tone sounded nasal. The generator clamped negative torque out of its power control. Its prior synthetic overrun check still requested 60% throttle. Reproduced the issue using the manual model and original generator, corrected the fixed-speed case and added a [third-gear regression](TEST_PLAN.md#manual-ride-and-audio). Only presentation and checks changed. The [new voice](ARCHITECTURE.md#manual-drivetrain-and-audio) shares firing timing and amplitude across the pressure wave and resonators, uses back-drive torque and softens narrow midrange peaks.

**Comparison.** Rendered the original and revised 12-second fixtures at 48 kHz with identical conditions. Lift at 3.5 s measured 85.6 mph and 9,951 RPM after two limiter entries. RPM fell to 9,043 after one second, 6,190 after five, then 1,351 by the end after pulling the clutch at 8.5 s. From one to two seconds after lift, first-difference RMS went from 0.00476 to 0.01680. Across five seconds, the tracked harmonic accounted for 17–49% of output energy in one-second windows. A first mix held nearly full volume on lift. Reduced its overrun gain and varied the two pressure durations. The final five windows measured 55–79% of pre-limiter RMS. Compared local WAVs by ear and with 16,384-sample Hann windows, 50% overlap. From 0.5–2.5 s, 600–1,500 Hz power relative to total fell from −11.0 to −16.3 dB. Tonal preference and matched-bike accuracy remain open under E02.

**Verification.** UE 5.9 `Build.bat MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=4` compiled EngineVoice.cpp and linked successfully for baseline and revisions. Existing compiler, Fab and non-Windows SDK notices remain. Tools/VerifyManual.ps1 -Rate 30, 60 and 120 passed two Flint Bend cycles each (1,724 / 1,696 / 1,691 samples, none lost). Audio fixture publishes at 60 Hz regardless of game rate. Neutral preview retained all 25 cuts. The deterministic fixture peaked at 0.9169 with zero settled pause and stop RMS. -Mixer passed with 738 callbacks, 1,694 samples, no trace loss and four startup caps. The mixer run was muted. High-speed comparisons used generated PCM from the drivetrain fixture, without a physical controller or rider speaker check.

## 2026-12-17 — MT-07 sound, idle, clutch pull and amber instruments

**Scope.** 58f4831 follows the input fixes at f464e15. The rider found the keyboard friction zone promising but difficult to assess. Kept its release, capacity and USB behavior. Added a progressive digital pull, torque variation near idle, faster limiter recovery and audible cut events. The new amber display uses MPH, gear, RPM and trip distance. See the [model](PHYSICS_SPEC.md#manual-mt-07--mt07-manual-2), [sound design](ARCHITECTURE.md#manual-drivetrain-and-audio) and [test plan](TEST_PLAN.md#manual-ride-and-audio).

**Build.** UE 5.9 `Build.bat MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=4`. Fixed a C4458 shadowed component member in the display lambda. Four actions then succeeded. The subsequent sound, assisted idle and contrast pass compiled and linked in 13 actions. Post-checkpoint build was up to date with zero actions. Existing newer MSVC, Fab dependency and unavailable non-Windows SDK notices remain.

**Mechanics.** Ran Tools/VerifyEngine.ps1 headless and with -Views. Each passed the 2,880-step replay and CSV reconstruction. The first five seconds ranged from 1,310.91 to 1,395.88 RPM with mean 1,353.35. The sweep peaked at 10,062.42 RPM with 32 cut/resume pairs (previous reference sweep 26). W reached 9,000 RPM in 0.817 s. Manual checks passed 16,029 steps including 10.5 cuts/s in neutral and 7.5 in locked first. Recovery thresholds and idle variation are tuning choices.

**Ride.** Tools/VerifyManual.ps1 ran two launch, shift, stall, restart and reset cycles per configuration on Flint Bend. Every trace passed with zero lost samples. Full pulls showed intermediate travel. The first -Views pull overlapped a blocking screenshot and took 408 ms. Compare the two live pulls without capture. Voice counts are mixer callbacks with output muted.

| Mode | Full pull ms | Trace samples | Capped frames (startup included) | Voice callbacks |
| --- | --- | --- | --- | --- |
| -Rate 30 | 100 | 1,724 | 0 | 0 |
| -Rate 60, repeated after checkpoint | 83.3 | 1,696 | 0 | 0 |
| -Rate 120 | 75 | 1,691 | 0 | 0 |
| -Views | 408 / 78 | 1,679 | 8 including 4 startup | 785 |
| -Mixer | 81 / 75 | 1,692 | 4 at startup | 736 |

**Listening and graphics.** Compared the supplied clip and generated PCM using local 16,384-sample Hann windows at 48 kHz. The original synthetic idle emphasized 91 Hz. The revision emphasized 67 Hz with multiple peaks around 146–179 Hz. At 1.15 s in MT07Preview.wav the 900–2,000 Hz band was about −27 dB relative to total power. At 3.4 s on a blip it reached −11 dB. Auditioned the generated preview, which rendered all 25 cut events and suppressed 254 firings. Firing/cut RMS was 0.3063/0.0776. The separate 420,000-sample deterministic fixture peaked at 0.9033 with settled pause and stop RMS zero. No reference media shipped. Inspected 1600 × 900 final captures at 1,330 RPM neutral with green lamp, 27 mph in second at 4,067 RPM and a stopped engine with red lamp. All matched the HUD.

**Regression and limits.** Tools/VerifyRide.ps1 passed at -Rate 60 in assisted, -LegacyRide and -Inputs runs and at -Rate 30 -Tuning -ManualRide. Personal speaker output, physical controls, session trip rollover, real ECU timing and matched-bike physical performance remain unverified.

## 2026-12-17 — View recovery and keyboard clutch feedback

The rider reported getting stuck in wireframe and seeing no effect from tapping X. The session log showed Wireframe and ShaderComplexity. Unreal's F3 lighting shortcut conflicted with telemetry. Removed the inherited F1–F5 view bindings in project input config. F1 now restores Lit. The manual HUD shows a two-second tip on X and an amber pause marker during a hold. Clutch dynamics and USB priority are unchanged.

- UE 5.9 `Build.bat MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=4` succeeded in seven actions including linking. Existing newer MSVC, Fab toolset and non-Windows SDK notices remain.
- `Tools/VerifyManual.ps1 -Views` on Flint Bend forced wireframe. Injected F1 restored Lit and repeated F1 then F5 retained Lit. X held pull at 0.5898 for 0.203 s and release resumed. Inspected ManualReady and ManualBite for the tap hint and hold marker. Two cycles passed with 1,670 samples and none lost. Eight frames hit the catch-up cap, four during startup.
- `Tools/VerifyManual.ps1 -Rate 60` passed two cycles with 1,678 samples, none lost, no capped frames and a 0.5833 hold for 0.200 s. `Tools/VerifyRide.ps1 -Tuning -ManualRide -Rate 30` passed with 31 fields and zero menu drift. `Tools/VerifyRide.ps1 -Inputs -Rate 60` passed with 24 calibration cases and 43 buffer checks. These tests exercised game input events. Physical keyboard delivery and a real USB lever were not tested.

## 2026-12-17 — Sprint 04 manual ride and engine sound

**Scope.** 54da64f implements [Manual.cmd](../Tools/Presets/Manual.cmd) on Flint Bend and the practice lot. M05–M08 add a provisional 120 Hz drivetrain, adjustable clutch, six forward gears, neutral, stalling, starter, simultaneous drive and independent brake torques. The assisted steering, balance, flat support and collision sweep are shared. E02 brings synthetic engine sound forward. See [assumptions](PHYSICS_SPEC.md#manual-mt-07--mt07-manual-2) and [commands and tolerances](TEST_PLAN.md#manual-ride-and-audio).

**Build.** UE 5.9 Build.bat MotorcycleSimulatorEditor Win64 Development -Project=<absolute uproject> -WaitMutex -MaxParallelActions=4. Win64 SDK 10.0.26100.0, MSVC 14.52.37032. The first build compiled the source and failed linking IAudioProxyDataFactory. Adding the bundled AudioExtensions dependency resolved it in two actions. Follow-up builds ran seven and six actions. Final unity build after checkpoint ran four actions including module compile and link, exit 0. Newer-than-preferred compiler, Fab dependency, widget registration and unavailable non-Windows SDK notices persisted.

**Model.** First test caught a downshift from first erroneously selecting neutral. After guarding the lower stop, ManualChecks passed 14,692 steps with no failures. The clutch fixture reached 5.4743 m/s with 2,854.3 J estimated slip work during release and −6.207 N·m on overrun. Stall dwell measured 12 steps. Cranking restored 1,350 RPM in 36 steps. All six reductions locked on the bench with maximum fractional error 0.000000000 to log precision. Five invalid shift requests were rejected. Tested simultaneous throttle and braking, invalid signals, reconnection and starter cancellation.

| Neutral stop from 60 mph | Simulated m | Continuous reference m |
| --- | --- | --- |
| Coast | 876.1475 | 876.2592 |
| Front | 53.5587 | 53.5670 |
| Rear | 96.9582 | 96.9732 |
| Both | 36.2650 | 36.2707 |

**Standalone.** Tools/VerifyManual.ps1 -Rate 30, 60 and 120 in sequence across separate runs with -nullrhi -benchmark. Each completed two C/Q launches on T, one held X release and one continuous release, W acceleration, E to second, F3 telemetry, two-brake stalls, C/I restarts, R resets and a separate K/rearm/restart test. At 60 Hz, second gear measured 4,048.0 and 4,024.4 RPM at 11.953 and 11.884 m/s. Trace checks passed for 1,708 / 1,678 / 1,673 samples respectively with zero lost rows or capped frames. Frame-timed key ramps and event timing vary across runs. These use injected controls.

**Audio and views.** EngineVoice.wav fixture passed replay, 420,000 samples, peak 0.6273, 46 pulses in two idle seconds and 100 in a second at 6,000 RPM. RMS under load 0.2829, overrun 0.2134, stall and pause zero. Live -RenderOffscreen -muteaudio with -Views completed two cycles and four captures, 783 mixer callbacks, 1,666 rows. Inspected the clutch meter, 27 mph second gear, stall cue and F2 page. Eight capped frames included four during startup, first logged at 0.235 s. Separate -Mixer run without screenshots measured 727 callbacks and four capped frames, all by the two-second startup checkpoint. Keep KI-01 open. Output was muted during tests. Assisted and neutral audio are wired but no separate playback tests were run for them.

**Regression.** Tools/VerifyRide.ps1 -Rate 30 -Tuning in manual (-ManualRide), assisted and -LegacyRide configurations passed. Manual run inspected 31 fields, 0 cm pause drift, 48.1% pull after 0.467 s of a 0.9 s release, 2.000 m/s² cap and 21.600 km/h ceiling. Session isolation, resume inhibit and repossession passed. At -Rate 60 assisted and legacy passed 20 resets each. -Inputs passed 24 calibration and 43 buffer checks including synthetic disconnect. VerifyEngine.ps1 checked 2,880 steps. VerifyFlint.ps1 -Rate 60 completed the assisted lap in 381.53 simulated seconds with 0.190 m maximum lane error and no dropped frames. Saved tuning and controller file hashes unchanged.

**Open.** No physical device enumerated. Manual launch by double-click, rider feel, foreground listening, packaged build, tire forces and independent physical comparisons were not tested. The board can verify signal capture before levers exist. Preserve H01 and KI-10 for later measurements.

## 2026-12-16 — Flint Bend road environment

**Scope.** [Flint Bend](RIDE_GUIDE.md#flint-bend) at 7f988b8 brings forward part of R01 for testing. The fictional 5,176.24 m loop follows the visual themes of the director's Winchester Road and Flint River references. No imagery was imported. The separate map, instanced buildings, bridges, groves, surface material, route HUD and recovery controls use the existing assisted MT-07. Ride.cmd still defaults to PracticeLot.

**Build and fixes.** Used UE 5.9 on Win64, MSVC 14.52.37032 and SDK 10.0.26100.0. The first asset run without rendering failed during material generation. Ran UnrealEditor-Cmd.exe with the project, -run=pythonscript -script=<absolute Tools/CreateFlint.py> -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -nop4 -nosplash -nosound -AllowCommandletRendering -RenderOffscreen -NoLiveCoding. Output confirmed assets saved, zero errors and zero warnings. Fixed the UpperBound include and braced a logging branch after C++ compile errors. Repeated Build.bat MotorcycleSimulatorEditor Win64 Development -Project=<absolute uproject> -WaitMutex -MaxParallelActions=4. Successful incremental builds included a 12-action rebuild of the station fix and a final 4-action unity build after commit (compile, two links, metadata, exit 0). Newer-than-preferred compiler, Fab dependency and unavailable non-Windows platform SDK notices persisted.

**Driving.** Ran [VerifyFlint.ps1](../Tools/VerifyFlint.ps1) -Rate 30, 60 and 120 in separate unattended -game -nullrhi -benchmark processes. The first 60 Hz trial failed the station check. A chord projection could put a curved spawn behind its station. The corrected projection follows the interpolated normal and sector selection tolerates 1 mm of roundoff. Repeated with the [road gates](TEST_PLAN.md#flint-bend) including all starts, Home, swept rail impact, R recovery and field stop. Each rail run stopped at zero speed with Y between 3.926 and 3.928 m. The lap uses scripted throttle and steering after the simulated key tests. Results use simulation time and factory settings.

| Frame Hz | W to 60 mph (s / m) | Both brakes to rest (s / m) | Lap (s) | Max lane error (m) | Dropped frames |
| --- | --- | --- | --- | --- | --- |
| 30 | 4.533 / 66.721 | 2.500 / 32.399 | 381.57 | 0.189 | 0 |
| 60 | 4.517 / 66.064 | 2.500 / 32.156 | 381.53 | 0.190 | 0 |
| 120 | 4.517 / 65.956 | 2.483 / 32.112 | 381.53 | 0.191 | 0 |

**Rendering.** VerifyFlint.ps1 -Rate 30 -Views passed with seven fresh 1600 × 900 offscreen captures. Checked pavement, neighborhood, woods, river, both crossings, rider view and navigation across iterations. Reduced sunlight reflections after a washed-out instrument panel and moved the river sign clear of the HUD in the truss view. Excluded distant trees, ridges and broad ground meshes from shadow casting after a virtual shadow map job queue overflow. The warning did not recur in the final capture log. Editor widget registration warnings persisted. Final view setup logged 0.369 s for 1,716 road spans, 4,045 trees, 538,993 procedural triangles, 775 tiles and 6,277 instances in 45 batches. This excludes startup and GPU warm-up.

**Regressions and limits.** VerifyRide.ps1 -Rate 60 passed both by itself and with -LegacyRide, 20 resets per run. With -Inputs it passed 24 calibration and 43 buffer checks, zero physical devices enumerated. Local tuning and controller file hashes matched the original set. No manual foreground lap, launcher double-click, USB rig, traffic, tire behavior, packaging or physical validation tested. See [KI-09](KNOWN_ISSUES.md) for performance and presentation checks.

## 2026-12-16 — Sprint 03 inputs, presets and controller bench

**Scope.** 4ab5c9e addresses M04. 5874504 adds [M03 and the F4 bench](RIDE_GUIDE.md#controller-bench). FRiderBuffer delivers ordered requests at the first fixed step. FRiderRig maps five levels and four switches from the demo or an explicitly selected Windows joystick. SRiderBench and FRiderProfile keep calibration independent of F2. The Win64 adapter uses the existing Windows SDK DirectInput 8 libraries with foreground, nonexclusive access. It avoids a new installation and a dependency on a beta or deprecated UE plugin. Clutch, starter and shifts are requests only. Kill and deliberate rearm control a provisional drive inhibit.

**Build.** UE 5.9 `Build.bat MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=4` per [README](../README.md). The first 22-action build succeeded. A 12-action incremental build linked but UBT also flagged the wrong first include in RiderCommands.cpp. Moved CoreMinimal into its header. The subsequent 18-action build compiled and linked without that diagnostic. Non-preferred MSVC 14.52.37032, Fab ToolsetRegistry warnings and notices for unused SDKs persisted. Win64 SDK 10.0.26100.0 was valid.

**Input runs.** Ran `.\Tools\VerifyRide.ps1 -Inputs -Rate <rate>` with `-Views` for 30 Hz and headless for 60 and 120 Hz. All three standalone runs passed, including 24 profile checks and 43 buffer, calibration response, device and adapter checks each. No attached joysticks were enumerated. A synthetic poll replaced hardware for the last segment. It supplied a knob at 62.5%, both shift taps and a lost connection under held W. Commands were invalid with throttle zero after loss. Explicit keyboard fallback and rearm recovered. Different frame durations give different entry speeds in this frame-indexed script.

| Hz | F4 entry km/h | Paused drift | Synthetic disconnect km/h | Up / down / starter / kill delivered |
| --- | --- | --- | --- | --- |
| 30 | 10.259 | 0.000 cm | 7.320 to 7.268 | 3 / 2 / 1 / 1 |
| 60 | 3.338 | 0.000 cm | 3.661 to 3.635 | 3 / 2 / 1 / 1 |
| 120 | 0.721 | 0.000 cm | 1.831 to 1.818 | 3 / 2 / 1 / 1 |

The rendered run exercised `-ControllerBench`, the F4 pause, a slider midpoint, demo-only drive rejection, button clicks, overwrite confirmation and profile reload. The inverted clutch at 0.720 raw displayed 26.5%. Inspected the 1600 × 900 capture with all controls and first connection instructions visible. Queued presses across zero and eight steps, mixed axis input, kill precedence, stale samples, invalid source, reset and recovery passed. A 50 ms filter stepped to 0.6321 at one time constant in the isolated check.

**Ride and bench regressions.** Ran `.\Tools\VerifyRide.ps1 -Rate <rate>` at 30, 60 and 120 Hz and `-Rate 60 -LegacyRide`. All passed with 20 resets each, explicit recovery after flush and full-lock radii of 4.800 m MT-07 and 6.000 m legacy. Combined MT-07 stops from about 30 mph measured 8.251, 8.322 and 8.290 m. `.\Tools\VerifyEngine.ps1` and `.\Tools\VerifyEngine.ps1 -Views` each verified 2880 steps with a 10035.1 RPM peak, 1261.0 loaded minimum and 1350.0 final RPM.

**Tuning and views.** The same ride script passed with `-Rate 30 -Views` and with `-Rate 30 -Tuning` in default and `-LegacyRide` modes. Both modes restored throttle 9/s and steering 5/s or 10/s after repossession. Legacy named and rolling fixtures were preserved byte for byte. Three expected warnings covered malformed, future and mismatched sessions. Local tuning and controller profile hashes were unchanged across the tests. The twelve final standalone runs completed with zero failures.

**Checkpoint check.** After the source commit, the same Editor command rebuilt the module in unity mode and linked successfully in four actions. Repeated `.\Tools\VerifyRide.ps1 -Inputs -Rate 60 -Views` on that binary. The rendered run passed with all 24 profile cases, 43 buffer and adapter checks, zero drift and the same disconnect result. Checked 178 local links across 15 documents and verified backlog and known issue IDs.

**Limitations.** No real BU0836X, physical switches, OS focus transitions, measured latency, gamepad hardware, hot plug or wiring tests. The adapter sees the time of a successful poll. A sensor stuck at a plausible reading is undetectable from that alone. H01 remains open. The automatic drivetrain has no manually coupled clutch or selectable gear. No physical validation is implied.

## 2026-12-16 — Physical controller planning

Reviewed existing rider commands, bindings, installed Win64 input plugins and supplier specifications. Added a [shopping and bench guide](CONTROLLER_BUILD.md) and proposed M03 checks using synthetic controls before hardware arrives. H01 still requires measured device and mounted rig tests. Documentation only. No purchases, installs, build, runtime tests or hardware validation.

## 2026-12-16 — Steering feedback and future controls

The rider approved centering and preferred a longer turn-in at speed over a reduced maximum command. The 35 mph fade setting still affects both. Recorded P05 and [how to separate keyboard assistance from measured bar input](ARCHITECTURE.md#physical-controller) for D02 and H01. Documentation only. No build or ride tests run and no changes to behavior or rider files.

## 2026-12-16 — MT-07 steering and return to center

**Scope.** 9f53814 on 5d6fa8b. The previous constant-rate ramp stopped abruptly at center. That could explain the reported jerk. [FAssistedSteering](PHYSICS_SPEC.md#mt-07-steering-assist) now eases into and out of turns at 120 Hz. The bars and path use the same filtered input. A normal release eases back while invalid input and reset clear steering immediately. Adopted 5.0/s as the MT-07 default and added independent centering, parking boost and speed sensitivity in [F2 Handling](RIDE_GUIDE.md#adjust-steering-feel).

**Build and correction.** Ran UE 5.9 `Build.bat MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=4` per [README](../README.md). First build compiled and linked in 14 actions. The first 60 Hz ride measured 47.76°/s peak yaw and failed the legacy 47.9–48.1°/s assertion. Speed sensitivity starts before the yaw cap, making the new theoretical peak about 47.83°/s. Updated only the check for the MT-07 to 47.4–47.85°/s and checked the curve at higher speeds. Retained the legacy threshold. Rebuilt and linked in four actions. Both builds exited 0. Existing warnings included non-preferred MSVC 14.52.37032 and Fab ToolsetRegistry. Windows SDK 10.0.26100.0 was used.

**Ride checks.** Ran `.\Tools\VerifyRide.ps1 -Rate <rate>` serially at 30, 60 and 120 Hz. All passed the marked course, steering release, invalid input, collision and 20 resets per run. At 12 km/h full lock measured 4.800 m in all three runs, down from 6.000 m. Peak yaw measured 47.70, 47.76 and 47.81°/s respectively. The isolated steering checks agreed across runs and covered both directions, taps, reversals and return without overshoot.

| Fixed speed | Full input bar travel | Radius | Time to 95% of available travel | Time back to 5% |
| --- | --- | --- | --- | --- |
| 5 mph | 100% | 4.800 m | 0.167 s | 0.250 s |
| 30 mph | 45.41% | 35.256 m | 0.242 s | 0.250 s |
| 60 mph | 21.05% | 152.109 m | 0.308 s | 0.250 s |

**Compatibility.** The same script passed with `-Rate 60 -LegacyRide` at 6.000 m and 48.00°/s. Both `-Rate 30 -Tuning` and `-Rate 30 -LegacyRide -Tuning` passed with 25 and 21 fields respectively. A synthetic 22-field MT-07 preset and session retained previous settings and gained the three defaults. Inspected the rendered Handling panel. Hashes of local tuning files matched before and after. No manual ride, physical controller, OS focus test or neutral bench rerun in this change. These are provisional steering assists. The rider's perception of the return and real motorcycle dynamics remain unverified.

## 2026-12-16 — 2019 MT-07 assisted ride and visual model

**Scope.** 7db732a on cbb302b. Ride.cmd now runs the [assisted MT-07 preview](PHYSICS_SPEC.md#assisted-mt-07-ride). FMT07Drive uses the reference curve, six gear reductions, rider load and estimated resistance. The single movement component still sweeps the upright box. BikeVisuals builds original Ice Fluo style bodywork using the bundled ProceduralMeshComponent and instanced primitives. V cycles helmet and three exterior views. The [real handlebar controller](ARCHITECTURE.md#physical-controller) is a product requirement for H01.

**Build.** UE 5.9 MotorcycleSimulatorEditor Win64 Development using the [README command](../README.md) with `-MaxParallelActions=4`, MSVC 14.52.37032 and SDK 10.0.26100.0. Initial 21 actions and incremental builds of six and five actions each compiled and linked successfully. Existing MSVC preference and Fab dependency warnings persisted.

**Failures and corrections.** The initial 60 Hz script pressed W, flushed and never released the key before trying to launch. Added a release and verified rearm. The rendered pass showed cropped wheels and mirror housing overlap. Widened exterior FOV and corrected housing orientation. At 30, 60 and 120 Hz the straight test then caught a brief first-gear relaunch under held throttle after hitting the wall. A sweep leaves a small gap. Latched the impact stop until reset and added a check for zero speed, idle and first gear throughout the remaining hold.

**Final ride checks.** Ran `.\Tools\VerifyRide.ps1 -Rate <rate>` in serial at the rates below. Each standalone run loaded PracticeLot with one possessed MotorcyclePawn and passed the [ride criteria](TEST_PLAN.md#mt-07-ride-preview). No rest drift, two hits and a deliberate miss, 6.000 m full-lock radius, 48.00°/s peak yaw, 20 resets and no lost frames in each. Timings include the input adapter.

| Hz | 0–60 mph | Peak before wall | Highest gear | Combined stop from about 30 mph |
| --- | --- | --- | --- | --- |
| 30 | 4.533 s | 117.637 km/h | 3 | 8.251 m |
| 60 | 4.517 s | 117.756 km/h | 3 | 8.322 m |
| 120 | 4.517 s | 117.699 km/h | 3 | 8.290 m |

At 60 Hz, from 14.667 km/h, front only stopped in 1.258 m, rear only in 2.351 m, combined in 0.837 m. The separate 120 Hz straight-line calculation reached all six gears with maximum fractional ratio error 0.00000039. It reached 121.80 mph in the 60 s full-throttle simulation, then downshifted to first and stopped with both brakes overriding throttle. These are synthetic results. The short lot cannot measure terminal speed.

**Compatibility.** `-Rate 60 -LegacyRide` passed including the 12.646 m fast stop. Ran `-Rate 30 -Tuning` with and without `-LegacyRide`. Both passed with 0.000 cm pause drift, 2.000 m/s² tuned acceleration and 80° field of view. Legacy v1 retained 21 fields and reached 21.585 km/h. MT-07 v2 used 22 fields and reached 21.600 km/h. Both rejected foreign profiles and sessions. Automated tuning used isolated directories.

**Rendered checks.** `.\Tools\VerifyRide.ps1 -Rate 30 -Views` passed. Reviewed the corrected moving and profile captures and front and rear views. At 44 mph in second the speed and gear readouts agreed and the HUD displayed 8239 RPM against 8238.8 logged. The full bike fit in the exterior views. `.\Tools\VerifyEngine.ps1 -Views` passed with 2,880 matching steps across frame groups, 0.8167 s to 9,000 RPM on W, neutral indicated at 0 mph and no wheel torque. Rider file hashes were unchanged.

**Limits.** Existing non-Windows SDK notices and TextureGraph, ModelContextProtocol and EditorDataStorageUI warnings remain. Test evidence is under Saved/Logs, Saved/Automation and Saved/Screenshots/WindowsEditor. No interactive device, packaged build, manual drivetrain, performance profiling or physical validation run. The geometry is approximate, mirrors are decorative and glare can obscure the panel from the rear inspection angle.

## 2026-12-16 — Sprint 02 follow-up · 2019 US MT-07

**Request and change.** The director reported slow revs and selected a stock full-power US manual. Checkpoint 4067a97 on ce8ac14 changes the neutral model, HUD and verification. See the [reference and evidence limits](MT07_REFERENCE.md) and [equations](PHYSICS_SPEC.md). The old curve specified gross torque before losses. The new map targets net crank torque. Reduced estimated inertia from 0.080 to 0.055 kg·m². Preserved the input adapter, preset format and assisted ride.

**Build.** Ran the [README build](../README.md) with `-MaxParallelActions=4`. MotorcycleSimulatorEditor Win64 Development, Unreal 5.9, MSVC 14.52.37032, SDK 10.0.26100.0. Ten actions including EngineModel, EngineBenchHUD and EngineVerification compilation and DLL link succeeded. Existing compiler preference and Fab dependency warnings persisted.

**Neutral runs.** Ran `.\Tools\VerifyEngine.ps1` and then `.\Tools\VerifyEngine.ps1 -Views`. Both exited 0. PracticeLot loaded with PracticeGameMode and the possessed motorcycle stayed at spawn. Compared the archived neutral-v1 sweep to mt07-us-2019-v1 under Saved/Automation/EngineBench. All 2,880 step indices, times, throttle and load values matched. The two runs start at their respective warm idle targets.

| Check | Measured result |
| --- | --- |
| Two-second roll-on starting at 5 s | From throttle onset to 6,000 RPM fell from 2.3333 to 1.5583 s. To 9,000 RPM fell from 3.2917 to 1.8833 s, 43% less time. |
| Injected W at 60 Hz | From press to 6,000 RPM took 0.5500 s and to 9,000 took 0.8167 s. Held W peaked at 10,034.584 RPM. R restored idle while held, release rearmed input and S pulled idle down to 1,260.965 RPM. Inspected EngineBench00002.png at 6,182 RPM against 6,182.222 logged, 100% throttle, 0 mph and zero lost steps. |
| Reference and sweep | Net map maxima 68.000 N·m at 6,500 and 55.000 kW at 9,000 RPM. Full-throttle loss accounting passed. Peak 10,035.087 RPM, 26 cut/resume pairs. Load took 1,350.005 to 1,260.965 RPM, recovered to 1,350.000. Zero wheel torque and no clamps. |
| Repeatability | Exact across 30, 60 and 120 Hz grouping. Detected mutation at step 720. All CSV rows reconstructed within 0.0001. Analytical torque, input guards and hitch checks passed. |

**Regression.** Ran `.\Tools\VerifyRide.ps1 -Rate <rate>` at 30, 60 and 120 Hz, then `-Rate 30 -Views` and `-Rate 30 -Tuning`. All five exited 0. Full lock measured 6.000 m and 48.00°/s at each rate with 20 resets per run. Fast stop distances in rate order were 12.653, 12.646 and 12.634 m. Tuning pause drift 0.000 cm. All rider file hashes under Saved/Tuning matched before and after.

**Limits.** Existing SDK notices and engine warnings remain in Saved/Logs. No manual keyboard or controller session, packaged build, road acceleration or physical validation run. The timing checks measure simulated seconds. KI-08 tracks the missing transient data. M03/M04 precede coupling the engine to the wheel.

## 2026-12-16 — Sprint 02 · Neutral engine

**Implemented.** Local d6bdfe4 on ef7b61f. M01/M02 deliver FEngineModel, an opt-in stationary [bench](RIDE_GUIDE.md#try-the-engine-in-neutral), a step-indexed replay and an independent CSV check. The [physics specification](PHYSICS_SPEC.md) records the provisional torque curve, controller and limiter. The assisted speed model, course and v1 preset format are unchanged.

**Compiled.** Ran the [README build](../README.md) with `-MaxParallelActions=4` for MotorcycleSimulatorEditor Win64 Development, UE 5.9.0, MSVC 14.52.37032, SDK 10.0.26100.0. First build ran 13 actions including engine, display and test compilation and DLL link. Tightening the verification checks ran four actions including EngineVerification.cpp and relink. Both exited 0. Existing compiler preference and Fab dependency warnings persisted.

**Failure and recovery.** The first `.\Tools\VerifyEngine.ps1` failed despite passing C++ assertions. PowerShell expanded a single string into separate letters for `-nullrhi`. Unreal tried to load a map named n, reported a load error and fell back to PracticeLot with rendering active. Changed the options to a string array. Confirmed the intact headless switch and a clean rerun. Strengthened the checks for the throttle ramp, numeric guards and exact limiter timing.

**Engine results.** Ran `.\Tools\VerifyEngine.ps1` and `.\Tools\VerifyEngine.ps1 -Views` serially. Both passed at 60 Hz game time with the [same test protocol](TEST_PLAN.md#mechanical-simulation). The isolated model used 120 Hz steps independent of the game's input adapter.

| Test | Observation |
| --- | --- |
| Analytical and bounds | 100 → 110.000000000 → 100.000000000 rad/s under ±10 N·m. Invalid inertia, limiter order, nonfinite inputs, input limits and both shaft guards passed. |
| Replay | All 2880 steps matched exactly with 30, 60 and 120 Hz frame grouping. The changed throttle command was first detected at step 720. A synthetic 234 ms frame executed eight of 28 due steps, dropped 20 and retained 0.08 of a step. |
| Sweep | Peak 9020.123 RPM with six cuts and six resumptions. The 2 N·m pulse took speed from 1501.536 to 1415.588 RPM. Recovered to 1500.000 RPM. Zero wheel torque and no clamps. PowerShell reconstructed torque, angular speed, RPM and time within 0.0001 for every exported row. |
| Standalone input | Injected W reached 9017.567 RPM. Reset while holding W returned to idle and required release. S reached 1415.480 RPM after rearming. Pose and score stayed at spawn throughout, 0 mph. EngineBench00001.png showed 6008 RPM for 6007.633 logged, 100% throttle and 0 mph. |

**Ride regression.** Ran `.\Tools\VerifyRide.ps1 -Rate <rate>` at 30, 60 and 120 Hz, then `-Rate 30 -Views` and `-Rate 30 -Tuning`. All five exited 0. Acceleration, peak speed, brake distances, full-lock radius, peak yaw, two hits, one miss and 20 resets per rate matched the audit at recorded precision. Inspected HelmetMoving00007.png showing 24 mph and TuningMenu00006.png showing 5 mph. F2/F3 checks passed, paused drift was 0.000 cm and rider file hashes were unchanged.

**Evidence and gaps.** See Saved/Logs/EngineTest.log, EngineViews.log, RideTest-*.log, RideViews-30.log, TuningTest-30.log, Saved/Automation/EngineBench/Sweep.csv and Saved/Screenshots/WindowsEditor. Existing non-Windows SDK messages and engine warnings from TextureGraph, ModelContextProtocol and EditorDataStorageUI remain. No interactive keyboard, launcher double-click, gamepad, packaged build, performance, endurance or physical validation run. Coupling, stall, gearbox and sound remain future work. Next address M03 input validity and event delivery.

## 2026-12-16 — Private GitHub milestone workflow

Created the private [MotorcycleSimulator repository](https://github.com/tyler-dot-clark/MotorcycleSimulator) and linked it as origin. The director authorized publishing major iterations there. The first milestone is `v0.1-playable`, based on the audited ride at e93fdd6. Full v0.1 acceptance remains open. See the [publishing rules](../AGENTS.md#github-milestones).

Reviewed tracked paths across the nine existing commits. The credential pattern scan found no matches. Rider presets, generated binaries, backups and captures stay local. Git integrity checks passed. Default Git authentication initially failed. Selecting the repository owner's username in this checkout resolved access and the dry run succeeded. No gameplay changes or new build required.

## 2026-12-16 — v0.1 audit and v0.2 selection

Reviewed the playable revision 0f31990, its targets, settings, code, earlier builds and local logs. Three independent reviews covered mechanics, input and tuning, and test coverage. The [audit](PROTOTYPE_AUDIT.md) records retention decisions and PL-01 to PL-09 coverage. Updated [roadmap](ROADMAP.md), [backlog](BACKLOG.md), [issues](KNOWN_ISSUES.md), [Sprint 02](CURRENT_SPRINT.md), specifications, test plan and working instructions. No gameplay, configuration or assets changed. The proposed engine and drivetrain are unimplemented.

**Build check.** Ran the [README build](../README.md) with `-MaxParallelActions=4` for MotorcycleSimulatorEditor Win64 Development, UE 5.9.0, MSVC 14.52.37032 and SDK 10.0.26100.0. Exit 0. Three actions linked the library and DLL and wrote metadata. No C++ compilation action ran. The preceding US units entry records the source compilation. Existing compiler preference and Fab dependency warnings persisted.

**Fresh factory tests.** Ran `.\Tools\VerifyRide.ps1 -Rate <rate>` serially at 30, 60 and 120 Hz. Each headless run exited 0 with one motorcycle on PracticeLot, zero failures, zero dropped-step frames, zero rest and straight-line drift, 50.398 km/h peak, perimeter stop, two box hits, one deliberate miss and 20 resets. Each measured 6.000 m full-lock radius and 48.00°/s peak yaw. Low-speed stops repeated three times per combination per rate.

| Fixed game rate | To 15 km/h | Brake entry km/h | Front m | Rear m | Both m | Fast entry km/h | Both to zero m |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 30 Hz | 1.200 s | 15.034 | 1.919 | 3.093 | 1.177 | 49.04 | 12.653 |
| 60 Hz | 1.217 s | 15.152 | 1.949 | 3.140 | 1.194 | 49.03 | 12.646 |
| 120 Hz | 1.217 s | 15.101 | 1.935 | 3.120 | 1.186 | 49.00 | 12.634 |

**Rendered checks.** Ran `.\Tools\VerifyRide.ps1 -Rate 30 -Views` and `.\Tools\VerifyRide.ps1 -Rate 30 -Tuning`. Both offscreen runs exited 0 with zero failures. Inspected HelmetMoving00006.png at 1440 × 810 and TuningMenu00005.png at 1600 × 900. Both displays read 24 mph at 38.36 km/h and 5 mph at 8.12 km/h. The panel held 0.000 cm drift. Measured 2.000 m/s², 21.585 km/h and 80° FOV on the isolated tune. Rider file hashes matched before and after these checks. See Saved/Logs/RideTest-*.log, RideViews-30.log and TuningTest-30.log and Saved/Screenshots/WindowsEditor. Existing TextureGraph, ModelContextProtocol and EditorDataStorageUI warnings and non-Windows SDK messages remained.

**Limits and decision.** The prior interactive MotorcycleSimulator.log showed PracticeLot loading and a 0.234 s frame at startup exceeding the eight-step cap (KI-01). The run exited normally. The audit did not rerun interactive device checks, endurance, rendered performance, packaging or physical validation. Keep v0.1 as the assisted reference with acceptance open. Start v0.2 with an isolated neutral engine test, then address command validity and preset compatibility before coupling.

## 2026-12-16 — US units for the rider

RideUnits and UAssistedRide supply mph to the cockpit and HUD. FRideTuning and SRideTuning convert numeric fields, sliders, tooltips and summaries to mph, ft/s², feet and inches. The simulation and version 1 preset format retain their units. The rider's preset and session matched on all 21 settings. Their SHA-256 hashes were unchanged after verification.

**Build.** Ran the [README build](../README.md) with `-MaxParallelActions=4` for UE 5.9 MotorcycleSimulatorEditor Win64 Development. The first 13 actions and four after the test fix each compiled and linked successfully. Existing MSVC 14.52.37032 preference and Fab dependency warnings remained.

**Tuning.** Ran `.\Tools\VerifyRide.ps1 -Rate 30 -Tuning` twice offscreen. The first check read the cached slider value in the click frame. The saved value was already correct. Moved the read to a later frame and verified the slider at 13.3 ft/s² and stored acceleration at 4.05384 m/s². The rerun passed all checks including US edits, exact preset reload, the speed ceiling and session restoration. Measured 0.000 cm drift while paused and 21.585 km/h against a 21.6 km/h test setting. Inspected the Drive panel, both brake values and summary. Both displays read 5 mph at 8.12 km/h.

**Ride.** `.\Tools\VerifyRide.ps1 -Rate 30 -Views` passed. HelmetMoving00005.png showed 24 mph on both displays at 38.36 km/h. `.\Tools\VerifyRide.ps1 -Rate 60` passed on PracticeLot with one pawn, 20 resets, 50.398 km/h factory peak, 6.000 m turning radius and a 1.194 m combined stop from 15.152 km/h. Logs in Saved/Logs. Existing non-Windows SDK messages and TextureGraph, ModelContextProtocol and EditorDataStorageUI warnings remained. Tests used isolated files. No manual keyboard entry, live rider session, packaged build or physical validation was run.

## 2026-12-16 — In-game tuning and local presets

Implemented at b8c9476 on top of 2f32bc3. F2 opens SRideTuning. ARiderController manages possession, focus, neutral recovery and F3 telemetry. AMotorcyclePawn suspends motion and scoring during edits. FRideTuning binds 21 bounded values on the input adapter, camera, visual controls and UAssistedRide. FTuningStore saves versioned named presets, session notes and a rolling Saved/Tuning/LastSession.json with the full working setup and changes from factory. No existing rider files were created or changed by testing. The [rider guide](../README.md) explains how to save and reload.

**Compiled.** Ran the [README build](../README.md) with `-MaxParallelActions=4` for MotorcycleSimulatorEditor Win64 Development on UE 5.9.0, MSVC 14.52.37032 and SDK 10.0.26100.0. First build ran 17 actions. Panel and widget test revisions ran 11 actions. Final telemetry and restore test additions ran four actions. Each compiled C++ and linked the Editor DLL, exit 0. Existing newer compiler and Fab dependency warnings persisted.

**Runtime checks.** Ran `.\Tools\VerifyRide.ps1 -Rate 30 -Tuning` three times while iterating. Each 1600 × 900 offscreen game passed. Final run in Saved/Logs/TuningTest-30.log used simulated controller events and Slate controls. The bike froze at 8.12 km/h with 0.000 cm drift and no reset or drive leakage. Exercised F2, F3, slider movement, tab buttons, name and notes fields, save, explicit overwrite, loading, revert, factory defaults and rejection of invalid names, broken JSON and out-of-range settings. Last-session readback and reconstruction of the tuning model restored all three changed values and notes. R preserved the tune. Requested 2 m/s², 21.6 km/h and 80° FOV. Measured 2.000 m/s², 21.585 km/h and 80°. Inspected rendered controls and the test JSON under Saved/Automation/Tuning. Final capture is Saved/Screenshots/WindowsEditor/TuningMenu00002.png.

**Regression and limitations.** Ran `.\Tools\VerifyRide.ps1 -Rate <rate>` at 60, 30 and 120 Hz. All factory runs exited 0 with 20 resets each, 50.398 km/h peak and no dropped-step frames. Braking, full-lock steering, gates and scoring passed. Logs in Saved/Logs/RideTest-*.log. The same three engine warning categories and non-Windows SDK messages as the handling revision appeared. No runtime errors or ensures. Manual mouse and keyboard focus, actual quit and relaunch with rider data, gamepad, packaging, endurance, performance and physical validation were not run. Test files and future rider presets are ignored by Git.

## 2026-12-16 — Handling revision after first ride

The director reported sluggish acceleration, wide turns, weak braking and a low top speed on the first playable. Starting from eb9b535, revised UAssistedRide and ARiderController defaults and updated PL-04 through PL-06 for the new tuning. Selected 50.4 km/h as a provisional target for the existing lot. Full low-speed steering now follows a 6 m radius. A 48°/s yaw limit widens faster turns. Lean follows the limited yaw rate. Keyboard and gamepad bindings, 12 m painted curves, collision and reset logic are unchanged.

Built MotorcycleSimulatorEditor Win64 Development with the [README command](../README.md) plus `-MaxParallelActions=4` on UE 5.9.0, MSVC 14.52.37032 and SDK 10.0.26100.0. Exit 0, nine actions including six compiles and DLL link. Same compiler preference and Fab dependency warnings.

Updated RideVerification.cpp for the faster launch, tighter brake targets and steering taps through the original course. Ran `.\Tools\VerifyRide.ps1 -Rate <rate>` once each at 60, 30 and 120 Hz. All standalone headless keyboard replays passed with one possessed motorcycle, zero dropped-step frames, zero idle drift, zero lateral drift on the straight, peak 50.398 km/h and successful wall collision. Logs under Saved/Logs/RideTest-*.log.

| Fixed rate | Time to 15 km/h | Brake entry km/h | Front m | Rear m | Both m | Fast entry km/h | Both to zero m |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 30 Hz | 1.200 s | 15.034 | 1.919 | 3.093 | 1.177 | 49.04 | 12.653 |
| 60 Hz | 1.217 s | 15.152 | 1.949 | 3.140 | 1.194 | 49.03 | 12.646 |
| 120 Hz | 1.217 s | 15.101 | 1.935 | 3.120 | 1.186 | 49.00 | 12.634 |

Each low-speed brake combination repeated three times per rate using the [stop protocol](TEST_PLAN.md). All distances and time to 15 km/h stayed within 1.6% of the 60 Hz run. Each rate measured a 6.000 m radius from displacement and heading change at about 12 km/h, then 48.00°/s peak while accelerating through 40 km/h. Each rate passed two gate runs with box hits, a deliberate miss, 20 resets and key flushing.

The rendered `.\Tools\VerifyRide.ps1 -Rate 30 -Views` run passed. Both HUD and cockpit displayed 38 for logged speed 38.36 km/h in Saved/Screenshots/WindowsEditor/HelmetMoving00004.png. All four runs exited 0. Only the previous TextureGraph, ModelContextProtocol and EditorDataStorageUI warnings appeared in the runtime logs. SDK enumeration validated Win64 and reported missing non-Windows platforms. No interactive ride, physical gamepad, endurance, performance or real-world validation for this revision. The new gains are provisional.

## 2026-12-16 — First playable, Phase B

**Rideable demonstrator.** Local baseline a5a8fa7, integrated map and gameplay cc91dd5, final runtime and regression tools ba671bc. The director authorized movement beyond the stationary Assignment 002. Three independent contributors owned lot, bike and input files in the same workspace. Integration, builds and standalone tests ran serially. No external pushes, purchases, installations, engine edits or global configuration changes.

### Build and launch record

- Used the [README command](../README.md) with `-MaxParallelActions=4` for MotorcycleSimulatorEditor Win64 Development. UE 5.9.0 CL 61469031, MSVC 14.52.37032 and SDK 10.0.26100.0. First integration succeeded with 12 actions including C++ compiles and DLL link. Verification build succeeded with six actions. Presentation and screenshot revision succeeded with nine actions including a fresh link. Final check after the code checkpoint succeeded with zero actions. All returned 0. Neither clean rebuild nor packaged game attempted.
- One PowerShell invocation failed to parse the unquoted plugin list before Unreal started. Quoting it resolved the error. Generated the tracked level once with `UnrealEditor-Cmd.exe <project> -run=pythonscript -script=<absolute path to Tools/CreatePracticeMap.py> "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" -unattended -nop4 -nosplash -nosound -nullrhi -NoLiveCoding -log=CreatePracticeMap.log`. Reported zero errors and warnings. No permanent scripting dependency. Token remained blank after commandlet and game launches.
- Initial smoke test with `-game -unattended -NoLiveCoding -nop4 -nosound -nosplash -nullrhi -benchmark -seconds=3 -fps=60` and absolute log Saved/Logs/FirstStart.log loaded /Game/Maps/PracticeLot and PracticeGameMode. First rendered test exposed solid rectangles instead of instrument digits. Restored UTextRenderComponent's default material, adjusted the HUD font and lot colors, enabled project FXAA and repeated the tests below.
- Diagnostics included the existing MSVC preference and Fab dependency warnings. Standalone logs contained engine warnings from TextureGraph serialization, ModelContextProtocol licensing and EditorDataStorageUI widget registration. Platform enumeration validated Win64 and reported unavailable non-Windows SDKs. No game errors or ensures in the final automated logs. Git indicated LF to CRLF normalization and the baseline diff check flagged inherited template whitespace. Later changes passed the whitespace check.

### Measured gameplay

Used [VerifyRide.ps1](../Tools/VerifyRide.ps1) as in the [test plan](TEST_PLAN.md) with default tuning, UE Editor standalone game, local player and injected keyboard transitions through InputKey and Enhanced Input. The three headless runs at fixed game deltas each returned 0, reported zero failures and had no dropped-step frames. Logs are under Saved/Logs/RideTest-{30,60,120}.log. These rates describe simulated time. Render throughput is unknown.

| Fixed rate | Time to 15 km/h | Peak | Brake entry | Front stop | Rear stop | Both stop |
| --- | --- | --- | --- | --- | --- | --- |
| 30 Hz | 2.900 s | 21.960 km/h | 15.072 km/h | 4.357 m | 7.272 m | 2.719 m |
| 60 Hz | 2.900 s | 21.960 km/h | 15.030 km/h | 4.333 m | 7.230 m | 2.702 m |
| 120 Hz | 2.900 s | 21.960 km/h | 15.008 km/h | 4.319 m | 7.208 m | 2.693 m |

Each brake result repeated three times per rate to the shown precision. Straight-line displacement measured from the brake request boundary to the first sample below 0.2 m/s sustained for 0.5 s. Inactive channels stayed at zero, minimum speed was zero. Largest distance change versus 60 Hz was 0.63%, below the 5% investigation threshold.

| Area | Source and runtime evidence |
| --- | --- |
| PL-01 spawn and camera | PracticeLot.umap, PracticeGameMode, MotorcyclePawn and BikeVisuals compiled and loaded. Three consecutive `-Rate 30 -Views` runs at 1440 × 810 offscreen DX12 each found one lot and one possessed bike at (-5000, -1200, 96) cm with active helmet view. Center and ±65° yaw reference images showed the lane, cockpit or edge grip as expected without apparent camera intersection. Compared all nine repeat images with reviewed references using 14,400 sampled pixels per image. Mean absolute RGB channel differences ≤0.113 on a 0–255 scale. Pitch extremes unreviewed. |
| Presentation and speed | Saved/Screenshots/WindowsEditor contains HelmetCenter, HelmetLeft, HelmetRight (00001 reference and 00002–00004 repeats), HelmetMoving and BikeProfile PNGs. Both displays showed 0 at rest and 16 at 15.61 km/h. Exterior capture confirmed the red standard bike silhouette. RideViews-30 logs and rotated copies contain the results. |
| PL-02 input | RiderController, RiderCommands and AssistedRide compiled. W reached full command. Space and S produced separate 1/0, 0/1 and 1/1 requests. D then A produced both lean signs and ordered turns. R reset the same pawn. Arrow left/right reached look limits. Explicit FlushPressedKeys cleared drive. Physical keyboard, OS focus recovery, controller travel and reconnect remain untested. |
| PL-03/04 rest and drive | Following 2 s settle, each 30 s idle interval measured zero displacement, speed and collision roll. One straight run per rate gave zero lateral displacement and met acceleration and speed limits. At 22 s sustained W the 101 cm front half-extent stopped at the x=6000 cm wall with pawn x=5899 cm and speed zero. |
| PL-05/06 brakes and turns | Stops met the proposed limits above. Three routes per rate crossed right and left gates without blocking hits. Recorded turn minimum ≥10.98 km/h, route peak ≤13.70 km/h, visual lean up to ±6.82°. No dynamic fall model. |
| PL-07/08 box and reset | Two consecutive hits and one deliberate miss per rate. At 60 Hz hit centers were (43.668, 11.812) m and the miss (38.652, 11.813) m. All 18 resets per rate, including five rolling, passed pose, neutral, stage, speed and single-pawn checks at 0.3 s. Not the full alternating protocol. Exact score latency unmeasured. |
| Remaining acceptance | Physical gamepad, interactive rider feel, continuous 10-minute mixed session, PL-09 performance and packaged target not run. Launcher paths were checked. Interactive Ride.cmd launch remains a manual check. The automated test uses UnrealEditor-Cmd.exe with unattended focus handling. |

All behavior above is provisional and has no independent physical validation. The assisted solver keeps the collision box upright, sweeps through Chaos and uses cosmetic lean. See the [physics specification](PHYSICS_SPEC.md). Next check is an interactive keyboard ride followed by device recovery and rendered performance testing.

## 2026-12-16 — First playable, Phase A

Reviewed Assignment 001, sources, targets, configuration and all 21 candidate files. No prior commits, remotes, active Editor or Live Coding. Disabled the unused Android File Server and network setting. Kept an explicit empty SecurityToken because the installed plugin writes a new GUID for its default auto value. No nonempty credential assignments found in the candidate scan. Excluded local config overrides, crypto files, signing stores and environment files. Checked generated output, backup, IDE and plugin paths against representative authored paths with git check-ignore.

README Editor command with `-MaxParallelActions=4` on the same UE 5.9 installation succeeded (exit 0, zero actions after config invalidation). Same newer MSVC and Fab warnings. Assignment 001 remains the explicit template source compile. No gameplay tests at this checkpoint. No Git identity was configured, so local commits use a per-command Codex identity.

## 2026-12-16 — Assignment 001

**Result** — inspected the existing project before changes, initialized local Git, added ignore rules and planning documents, and compiled the original C++ translation unit for the Win64 Editor target. No motorcycle functionality was added.

### Initial state

- The project root contained the descriptor, Source, Config, empty Content subdirectories, .vsconfig, generated project and automation solutions, .vs, Backup, Binaries, DerivedDataCache, Intermediate and Saved. No parent or local Git repository was found. Existing Editor DLL, PDB and target receipt were already present.
- The descriptor associates with 5.9. Source has two target files, one module rules file, a header and a module registration file. No project plugins directory, authored maps, input assets or motorcycle classes were present. See [architecture](ARCHITECTURE.md) for module dependencies.
- GameDefaultMap points to the engine OpenWorld template. DefaultEngine.ini selects Desktop / Scalable, DX12 and SM6. Ray tracing, Lumen hardware ray tracing, Nanite and virtual shadow maps are enabled in configuration. Actual cost and runtime activation were not measured. DefaultGraphicsRHI appears twice with the same value. No config changes were made.
- Unreal Editor and Live Coding were not running during preflight. No application was closed. No software installation or global setting change was made.

### Local tool inventory

| Item | Observed evidence |
| --- | --- |
| Unreal Engine | Installed release 5.9.0, CL 61469031, from `%USERPROFILE%\Epic Games\UE_5.9\Engine\Build\Build.version` and the existing Editor log |
| Visual Studio | Community 2026 18.13.2, installation 18.13.12514.329 via vswhere. MSBuild.exe file version 18.13.2.60702 |
| C++ | One UBT x64 toolchain, MSVC 14.52.37032 in VC\Tools\MSVC\14.52.37025. cl.exe file version 19.52.37032.0 |
| Windows SDK | Includes, libraries and UBT detection for 10.0.26100.0 and 10.0.28000.0. Build selected 10.0.26100.0 |
| Other tools | UBT used its bundled .NET 10.0 win-x64 SDK and reported Intel ISPC 1.24.0. VS LLVM tools included clang-format and clang-tidy. No clang-cl was found in the inspected VS tools or on PATH. |
| Git | 2.52.0.windows.1 from Program Files\Git\cmd |

The existing `.vsconfig` requests 14.50 components and Clang. It does not establish which tools are installed.

### Baseline build evidence

Commands are reproduced in the [README](../README.md) and [test plan](TEST_PLAN.md). All attempts used `MotorcycleSimulatorEditor Win64 Development`, the absolute project path and `-WaitMutex`.

| Attempt | Result |
| --- | --- |
| Initial sandboxed Build.bat | Exit 999 at the batch directory check. Engine\Source and the batch script existed. UBT did not start. |
| Same command with normal user access | Exit 0, Result Succeeded. UBT invalidated its makefile because of the pre-existing DefaultEngine.ini change, then reported the target up to date, zero actions. |
| Additional `-SingleFile` argument targeting `Source\MotorcycleSimulator\MotorcycleSimulator.cpp` | Exit 0, Result Succeeded. UBA ran one action, `Compile [x64] MotorcycleSimulator.cpp`, with 3.63 s reported executor time. |
| Normal target after source compile | Exit 0, Result Succeeded. Up to date, zero actions. No clean rebuild or fresh link was observed. |

UBT writes a rotating log at `%LOCALAPPDATA%\UnrealBuildTool\Log.txt`. The table preserves results across invocations.

**Open diagnostics**

- UBT reports MSVC 14.52.37032 is newer than its preferred 14.50.35717. The baseline compiled. Revisit if compiler problems arise. Ask before installing another toolset.
- The Fab plugin reports that FabToolset depends on ToolsetRegistry without a corresponding plugin dependency. No engine or plugin files were edited.
- An Android File Server token is present in `Config/DefaultEngine.ini`. Review how to handle it before the first commit or external sharing. Its value is intentionally omitted here.

### Repository and integrity

Initialized `main`. Initial sandbox ownership caused Git to reject the working tree under the developer account. Windows denied an owner change. Verified the new repository had no index, refs, objects or remotes, preserved its metadata under ignored `Backup/Assignment001-empty-git/` and initialized the active repository as the developer. Normal Git status then worked. No global Git exceptions, remote, staging, commits or pushes.

The ignore check passed for 13 generated or backup paths and 13 paths intended for version control, including representative maps, assets, source plugins and a Build resource. The first stdin probe included stray carriage returns. The repeated check passed with paths supplied as arguments. SHA-256 values for all five source files, four defaults, descriptor and .vsconfig matched the pre-build inventory.

### Handoff

| Area | Implemented | Compiled | Runtime-tested here | Physically validated |
| --- | --- | --- | --- | --- |
| Existing template module | Yes, pre-existing | Yes, single source action and incremental target check | No | Not applicable |
| Parking lot, controls and dynamics | No | No | No | No |
| Training, traffic, crash and scoring features | No | No | No | No |

No play session, performance capture, game target build, packaging or real-world validation was attempted. PL-01 through PL-09 remain unrun. The next proposed work is [Assignment 002](SPRINT_01.md), a stationary first-person spawn and placeholder lot.
