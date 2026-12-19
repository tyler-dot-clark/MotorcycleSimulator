# Development log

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

**Implementation.** 59bfcc1 introduced County.cmd, the graph in County.cpp, movement and recovery in AssistedRide and MotorcyclePawn, the FlintScene deck, terrain, roads, landmarks, vegetation and atlas. 4947016 added shared sign and map directions, closed limestone faces, map spacing, test rides and a separate rendering budget for County. [Launch and controls](../README.md#flint-county-free-ride) · [assumptions](PHYSICS_SPEC.md#county-roads) · [routes](FLINT_COUNTY.md#four-rides-through-the-same-county). Uses existing project and engine materials. No additional software, outside assets or map imagery. Captures, CSV timings, settings and discovery stay local.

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

**Scope.** The director selected a fictional North Alabama demo over broad network coverage. Checkpoint 27b83a4 keeps the two older courses and adds [Valley.cmd](../Valley.cmd), a 9,188.49 m loop across farms, two river spans, limestone cuts and a ridge, with 11 stops. Heights, scenery and gradients are invented. The director's screenshots informed the layout. No map imagery, asset pack, personal recording, hardware profile or capture is included in this change. [Architecture](ARCHITECTURE.md#flint-river-valley) and [provisional grade model](PHYSICS_SPEC.md#valley-grades).

**Build.** UE 5.9 Build.bat MotorcycleSimulatorEditor Win64 Development -Project=<absolute uproject> -WaitMutex -MaxParallelActions=4. Fixed the include order and stopped using primitive collision helpers for the volumetric cloud scene component after the first failure. The next seven-action build succeeded. First render exposed gray trees and a missing instanced usage flag. Ran UnrealEditor-Cmd.exe <project> -run=pythonscript -script=<absolute Tools/CreateValley.py> -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -nop4 -nosplash -nosound -AllowCommandletRendering -RenderOffscreen -NoLiveCoding. Quoted the plugin list after a PowerShell parse failure. Saved M_ValleyLeaves with zero errors and one deprecated usage setter warning. Updated the generator to the recommended setter after generation. The generator skips existing assets and the new setter path was not rerun. Resolved float literal warnings. Successful seven- then eleven-action incremental builds included compilation and linking. Post-commit checks with and without -NoUBTMakefiles reported up to date and ran zero actions. MSVC 14.52 newer than preferred, Fab ToolsetRegistry dependency and non-Windows SDK notices persist.

**Game tests.** Ran [VerifyValley.ps1](../Tools/VerifyValley.ps1) serially with -Rate 30 and -Rate 60 in standalone null RHI. Actual possessed manual bike started, selected first, launched, shifted to second and used automated analog throttle and steering for an ordered lap. Both recorded 668.30 s in the lap phase, peak 13.964 m/s and zero dropped frames. Maximum lane errors 0.134 and 0.144 m, peak rolls 8.145° and 8.130°. Both passed contact, height and fall checks. Maximum height 90.21 m and grades −7.01% to +7.62%. The isolated two-second grade check from 14 m/s ended at 14.413 downhill, 13.327 level and 12.240 m/s uphill. Flint Bend VerifyManual.ps1 -Lap -Rate 60 passed with 375.20 s, peak roll 17.452°, 0.498 m maximum lane error and zero dropped frames. VerifyManual.ps1 -BalanceRide -Rate 60 passed two loops and 3,110 trace samples with zero loss. VerifyRide.ps1 -Rate 60 passed the assisted lot with 20 resets.

**Rendered checks.** -Views on the same map container at 1600 × 900 offscreen with temporal AA and muted mixer. Scene construction reported 4,566 spans, 424,800 procedural triangles excluding instanced meshes, 41,373 instances, 12 vegetation models and 0.463 s setup. The first timing pass counted zero frames because of the previous two-second gate. Fixed the gate. Reviewed 11 local helmet captures including cleared fields, truss, chevrons and High Bluff. Station cycling, hiding/restoring panels, on-grade R and Home passed. -Motion launched from Flint Crossing and ran past the truss. From the second-gear shift, 1,072 frames averaged 12.10 ms, p95 23.51 ms and maximum 34.91 ms. Four early capped frames preceded the test sequence, none added in motion. Audio callbacks checked, no listening test. Optional profiler DLL load notices persist.

**Open.** See KI-14. No 120 Hz Valley run, deliberate rail strike, clean build, packaged test, physical validation, human demo ride or sustained PL-09 test. Roadside drives and the wider free-roam network remain deferred to R01.

## 2026-12-17 — Sprint 06 trail braking follow-up

**KI-13.** The director reported that both brakes seemed to straighten the bars. In an isolated copy of the previous solver run with stand-in Unreal math types at about 30 mph in second, a right turn with an immediate full front or rear step produced −8.02° or −17.79° bars after 0.5 s. The rear lean request fell to zero. A ramp alone still produced reversals. These exploratory probes are local. The following acceptance measurements use the actual UE module.

**Build.** UE 5.9 Build.bat MotorcycleSimulatorEditor Win64 Development -Project=<project path> -WaitMutex -MaxParallelActions=4 succeeded. First incremental build ran 12 actions. After code checkpoint d39b92d, four actions compiled the unity module, linked the library and DLL and wrote target metadata. MSVC 14.52 remains newer than preferred, Fab still warns about ToolsetRegistry and validation notices for other platforms persist. No clean build or other target.

**Implementation.** [Digital pressures](../Source/MotorcycleSimulator/RiderController.cpp) build and ease separately. Shift holds a tunable light target. A trigger or mapped physical axis bypasses digital shaping. [Shared grip](../Source/MotorcycleSimulator/WheelDynamics.cpp) apportions force using prior slip. [Balance control](../Source/MotorcycleSimulator/RiderBalance.cpp) separates requested lean from the instantaneous axle reserve, uses nominal cornering stiffness and eases the rear-slip correction in near saturation. F3 plots four seconds of commands and absolute lean. [Ride guide](../README.md#try-trail-braking-in-the-simulator) and [replay instructions](TEST_PLAN.md#countersteering-and-balance).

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

**D02 software checkpoint 9746154.** [Manual.cmd](../Manual.cmd) selects the dynamic bike. Use wheels or classic for comparison. [RiderBalance.cpp](../Source/MotorcycleSimulator/RiderBalance.cpp) integrates the bars, slip and lateral forces, side velocity, yaw and roll. The [movement component](../Source/MotorcycleSimulator/AssistedRide.cpp) sweeps the resulting velocity and heading. The fork and helmet follow the completed state. [F3](../Source/MotorcycleSimulator/PracticeGameMode.cpp) shows bar and lean angles, slip, rates and assistance. F2 adds eight handling values in the separate v5 profile. See the [model and limits](PHYSICS_SPEC.md#countersteering-and-balance) and [replay commands](TEST_PLAN.md#countersteering-and-balance).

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

**D01 at 33df8ae.** [Manual.cmd](../README.md#try-wheel-dynamics) now selects independent rotating wheels on the manual MT-07. Classic mode keeps the previous rolling constraint. A bounded implicit impulse solve couples the engine to the rear tire, with separate brake demands, per-wheel support, sprung load transfer and limited lateral grip. [Physics assumptions](PHYSICS_SPEC.md#wheel-dynamics) include the artificial steering and balance assists. F3, fork, swingarm and helmet reflect the completed state. F2 gives wheel mode eight extra controls and a separate preset directory. No changes to rider files, engine installation or the local voice recording.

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

**Scope.** 54da64f implements [Manual.cmd](../Manual.cmd) on Flint Bend and the practice lot. M05–M08 add a provisional 120 Hz drivetrain, adjustable clutch, six forward gears, neutral, stalling, starter, simultaneous drive and independent brake torques. The assisted steering, balance, flat support and collision sweep are shared. E02 brings synthetic engine sound forward. See [assumptions](PHYSICS_SPEC.md#manual-mt-07--mt07-manual-2) and [commands and tolerances](TEST_PLAN.md#manual-ride-and-audio).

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

**Scope.** [Flint Bend](../README.md#flint-bend) at 7f988b8 brings forward part of R01 for testing. The fictional 5,176.24 m loop follows the visual themes of the director's Winchester Road and Flint River references. No imagery was imported. The separate map, instanced buildings, bridges, groves, surface material, route HUD and recovery controls use the existing assisted MT-07. Ride.cmd still defaults to PracticeLot.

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

**Scope.** 4ab5c9e addresses M04. 5874504 adds [M03 and the F4 bench](../README.md#controller-bench). FRiderBuffer delivers ordered requests at the first fixed step. FRiderRig maps five levels and four switches from the demo or an explicitly selected Windows joystick. SRiderBench and FRiderProfile keep calibration independent of F2. The Win64 adapter uses the existing Windows SDK DirectInput 8 libraries with foreground, nonexclusive access. It avoids a new installation and a dependency on a beta or deprecated UE plugin. Clutch, starter and shifts are requests only. Kill and deliberate rearm control a provisional drive inhibit.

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

**Scope.** 9f53814 on 5d6fa8b. The previous constant-rate ramp stopped abruptly at center. That could explain the reported jerk. [FAssistedSteering](PHYSICS_SPEC.md#mt-07-steering-assist) now eases into and out of turns at 120 Hz. The bars and path use the same filtered input. A normal release eases back while invalid input and reset clear steering immediately. Adopted 5.0/s as the MT-07 default and added independent centering, parking boost and speed sensitivity in [F2 Handling](../README.md#adjust-steering-feel).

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

**Implemented.** Local d6bdfe4 on ef7b61f. M01/M02 deliver FEngineModel, an opt-in stationary [bench](../README.md#try-the-engine-in-neutral), a step-indexed replay and an independent CSV check. The [physics specification](PHYSICS_SPEC.md) records the provisional torque curve, controller and limiter. The assisted speed model, course and v1 preset format are unchanged.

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
