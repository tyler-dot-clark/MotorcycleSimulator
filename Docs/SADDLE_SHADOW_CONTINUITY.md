# Saddle Gap R07 · Shadow continuity

Local comparison for Tyler on `codex/saddle-gap-rendering`. The ride at `8e1e799` had the same runtime code as [the reviewed f30afb8 build](SADDLE_RENDERING.md). I preserved the module, symbols and module manifest under `Saved/SaddleGap01/Continuity/Reference-f30afb8` (DLL SHA-256 prefix `6FCC54EB3800`). No launcher edits. All replay folders, comparison media and profiles are local.

## Trigger

At fixed 18:00, the sun is only 9.4° above the horizon. A hillside can shade the road well before the bike is within 84 m of its box. The old window polled at 8 m planar displacement or a cell change. A single update could add an entire 160 m terrain sector and a bank at once. A 114 m retirement distance reduced repeated switches but did not account for the shadow's reach.

At the same poses, 1920×1080, recorded before and after a residency update, the largest coherent changes were as follows. A tile is a 12×12 pixel box mean in a fixed road and roadside mask. The detector reports the largest four-connected area with a consistent change of at least 8 on a 0–255 luminance scale. These are image differences, not physical light measurements.

| Station m | Heading | Update frame | Change in terrain | Connected tiles | Mean change |
|---|---|---:|---|---:|---:|
| 3125.2 | increasing | 117 | 80.30 m | 72 | −52.79 |
| 3133.6 | increasing | 135 | 77.09 m | 11 | −30.36 |
| 4551.0 | increasing | 1131 | 77.44 and 81.44 m | 240 | −48.18 |
| 4358.0 | decreasing | 1809 | 78.37 and 82.37 m, one retirement | 56 | −19.27 |

In the first case no forest group changed on that frame. At 4358 m one 125 m undergrowth block retired 260 m away. The same two sunward sectors near X=2158 m were responsible on the stacked legs. The rail and gravel at 4551 m go from clearly streaked to shaded between motion samples 19 and 20 (4550.88 → 4551.21 m, frame 272 in SGBefore). Exact positions depend on approach, previous membership and which frame crosses the update distance. The logs cannot reconstruct the exact frame of the original human ride.

### Isolation

* `SGInitial` used a copy of the personal profile and the original decision rule. It held the bike still for both captures at 165 locations. The warm samples moved the window into place first. Paired samples held the preceding membership through the first exposure, then released it at exactly the same camera pose. The clock was fixed. Foliage animation, temporal settling and occlusion noise remain possible. Small changes can occur without a caster event.
* With `-SaddleOmit=Cache` alone, the foliage used normal invalidation and the jump remained (72 and 264 tiles in the short diagnostic). `-SaddleOmit=Window` alone re-enabled all terrain **and road** casting. It removed the jumps but logged a marking overflow on frame 64. This broad override does not isolate the road. The `SGPin` control held only relief casters within 212 m of station 4455 constant and kept the road as a receiver. All 11 fixed pairs at the stacked legs stayed below threshold with no warning. No tree removals or foliage cache changes were necessary.
* `SGProjected` used coarse bounds, 620 m rays and 180 m of road. It resolved the original exposures but triggered a startup marking overflow. `SGSimple` tested a pure 172/202 m radius, and `SGTight` used the final projected rule. Both passed the short 17-pair probe including turning around. Neither had a marking or pool warning. The two short profiled runs averaged 128.46 vs 127.50 dynamic invalidations, 2.38 vs 3.46 static invalidations and 3.30 vs 3.39 ms shadow depth respectively after the first 80 profiler frames. The instrumentation includes camera staging and capture stalls. Use the separate timed tests for performance. Diagnostic log lines matter even when the CSV flags miss startup.

## Decision

Only the R07 rendering window changes in normal play. `SaddleScene.inl` retains the old close-range coverage, then tests the local sun against both sides of a bend. Sample the authored axis every 16 m. For receivers within 144 m of the rider, intersect a 380 m ray toward the actual directional light with each possible hillside, then with 24 m bins of its real triangle bounds. All three triangle corners contribute to each bin. These are lookup bounds only. The scene uses the original triangles. An 18 m horizontal and 5 m vertical margin includes shoulders and banks. Retain active sectors out to 176 m with 27/8 m margins. The set is independent of camera heading. Reevaluate when the sun vector changes by about 0.18° even with no motion. Night without direct sun uses the close window. A solar update alone cannot move the collision window.

This is a bounded approximation. At very low angles, more distant ridges can still cast beyond the local search. It is designed for this isolated corridor. The full county should query a spatially indexed local road subset instead of scanning all road samples. The forest, wind, shadow cache behavior, shadow queue, page pool, exposure and global settings were left alone. No change to controller, bike, tire, road, crash, audio, mirror cadence or cockpit occlusion settings.

## Build and live checks

UE 5.9 MotorcycleSimulatorEditor Win64 Development, DX12 SM6, RTX 3070. `Tools/VerifyFireTowerM5.ps1 -Stage Build` linked the e8dd411 runtime in four incremental actions (DLL SHA-256 prefix `CB7F75E879CB`, build folder ending 234047-40344). An initial test harness compile failed due to a shadowed member name, corrected before any replay. Existing newer MSVC and Fab dependency warnings remain. Tests ran serially in independent user directories.

* `SGValidation` Check and Check4-22 passed 43,846 checks each, including 929 rays with a worst 0.0167 mm discrepancy. Traverse4-18 passed 535,091 checks with two directions, 31 bends per direction, plus two departures and rejoins. No new marking or pool warning.
* `SGPersonal` ran 80.68 s fullscreen on a copy of the local audio and profile at fixed 18:00. V2 recorded layer active. All 36,175 checks passed, including pause/resume and six recoveries. 2,271 shared mirror captures, no duplicates and no missing reset captures. Trace rate 28.86 Hz including the three-second pause. Enabled setting remained 30 Hz. No marking or pool warning before, during or after pause. Zero additional dropped steps. On 4,326 moving frames the measured 77.85 FPS, 12.84 ms mean, 16.83 p95 and 24.22 p99 compare to the earlier 77.69, 12.87, 17.81 and 32.48. The new p95 misses 16.67 by 0.16 ms. The harness drives the manual simulation and simulates Start. Human ride approval is separate.

| Crossing | Forward / reverse m/s | Peak within ±2 moving frames, forward / reverse ms |
|---|---:|---:|
| 3130.810 | 7.323 / 7.776 | 16.78 / 13.85 |
| 4354.737 | 7.166 / 7.879 | 12.78 / 16.26 |
| 4553.659 | 7.072 / 7.901 | 13.41 / 16.80 |

## Frame pacing

Local series 50004, uninstrumented 1080p DX12, uncapped, offscreen, no sound, layer 4, TAA at 100%, graphics level 2 and 30 Hz mirrors. All 12 launches were checked for station, direction, sky, clock, 14 s duration, display and one crossing. Times in ms. Δ is the change in median p95 relative to f30afb8. Each condition is a median of three independent starts except the worst five-frame crossing window and peak total device memory. The latter includes other applications. The 6.4 and 22 paths use the moving clock and reverse heading. The other two are forward at fixed sky.

|Path|FPS|Mean|p95|Δ p95|p99|GPU|Game|Worst crossing|Device MiB|
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
|18-4543|79.69|12.55|15.48|+0.44|17.03|11.48|4.91|17.86|5211.0|
|12-3120|75.16|13.3|16.99|+0.56|18.41|12.4|4.65|16.66|5202.0|
|6.4-4367-Down|78.07|12.81|17.53|+0.48|19.8|11.9|4.67|15.55|4860.0|
|22-3142-Down|107.68|9.29|12.26|-0.02|13.61|8.26|4.38|11.74|4351.0|

|Start|Path|FPS|p95|p99|GPU|Game|Crossing|Init|Settle|Warm lost|Mark / pool|
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
|234554|18-4543|79.69|15.48|17.03|11.48|4.96|17.86|61|0|0|0 / 0|
|234631|12-3120|76.7|16.38|17.83|12.12|4.69|15.71|61|0|0|0 / 0|
|234707|6.4-4367-Down|78.07|17.72|19.8|11.93|4.54|15.55|57|0|0|0 / 0|
|234743|22-3142-Down|107.68|12.3|14.01|8.26|4.59|10.77|57|0|0|0 / 0|
|234818|18-4543|86.04|15.05|15.79|10.86|4.26|13.27|58|0|0|0 / 0|
|234854|12-3120|75.16|16.99|18.41|12.4|4.65|14.91|59|0|0|0 / 0|
|234929|6.4-4367-Down|77.96|17.53|19.98|11.81|4.67|14.01|59|0|0|0 / 0|
|235005|22-3142-Down|105.29|12.26|13.61|8.49|4.38|11.04|57|0|0|0 / 0|
|235040|18-4543|78.43|16.09|17.46|11.74|4.91|16.34|64|0|0|0 / 0|
|235116|12-3120|74.57|17.2|18.92|12.56|4.43|16.66|60|0|0|0 / 0|
|235152|6.4-4367-Down|78.19|17.0|19.45|11.9|4.78|14.0|70|0|0|0 / 0|
|235228|22-3142-Down|108.63|11.57|12.51|8.24|4.24|11.74|61|0|0|0 / 0|

Init is the initial discard counter and may overlap the two-second settling interval. All settling and warm deltas were zero. No marking or page pool warning was logged. Relative to 16.67 ms, noon missed by 0.32 ms and dawn by 0.86 ms. Relative to the reviewed build all three daytime p95 values increased by 0.44–0.56 ms. These are observations with run-to-run variation. The data cannot attribute the entire difference to caster selection. The cost did not undo the large improvement over the original 24.61 ms golden-hour and 22.36 ms noon measurements.

### Independent hitch trace

In SGPersonal, frame 4577 at 4533.530 m measured 40.040 ms wall, 40.703 game, 10.969 render and 16.288 GPU. In a separate `SGCPU` replay with CPU/frame/bookmark tracing the maximum was 39.285 ms at 4533.292 m with 40.502 game and 9.661 GPU. At 79.775592 s Unreal Insights showed a 40.189 ms engine tick with 35.940 ms inside ConditionalCollectGarbage including 26.494 ms in PyUtil::CollectGarbage. This accounts for the traced hitch. The earlier 50.10 ms event was not traced, so attribution for that original event is uncertain. No collection, plugin or global engine changes. Next performance check for Tyler — compare the same elapsed-time route in a cooked build without the editor scripting plugin and vary the start delay to separate time from location. Trace again if the event exceeds 25 ms.

## Motion review

Use the local synchronized viewer folders `Saved/SaddleGap01/Continuity/Approach` and `Return`. Open each index.html with its JPEGs in place. Use the selector and slider or let a course loop. Approach 1 and 3 cover the two strongest increasing-station events. Approach 5 and 6 cover them slowly. Return 1 and 2 show the decreasing-station event at about 4358 m. The remaining passes include opposite headings, 6621 m and a long straight near 4750 m. The last frame loops to the start. The reset is a playback cut.

Both sides used identical recorded pose lists, verified by equality of the full pose logs. There are 304 paired frames on eight courses plus 120 on four. Samples advance 0.33 or 0.05 m per frame. Playback at 24 Hz corresponds to 7.92 or 1.2 m/s. These controlled helmet paths use authored centerline spawns and a parked rig, separate from the live powered ride. Readbacks slow the renderer. Frame rate and wind phase during capture are not comparable to live gameplay.

In the central gravel region (12 px tile columns 60–97, rows 28–42), maximum absolute changes of consecutive mean brightness at the two uphill events went from 6.3 and 27.6 to 0.6 and 0.6 levels respectively. At a crawl the changes fell from 9.8 and 32.6 to 0.1 each. Return 1 and 2 fell from 2.7 and 2.5 to 0.8 and 0.1. I inspected consecutive rendered frames around the transitions. The old shafts of light were visible up to the switch, then disappeared in one frame. The corrected hillside matched the all-active reference before and after the old switch.

The extended 86-pair search explains why a simple distance adjustment was rejected. With a 172 m entry radius the transition moved to 3037.5 m (74 connected tiles, mean −40.41). The selected method preserved the sun patch under the trees while shading the rise through both frames. The largest detected difference in that extended sample was nine tiles at +9.56 near the lower left. Small differences remain around vegetation, the horizon and mirror area. They did not match the large gravel transitions.

In SGFull, the 165-pair repeat, peak absolute changes in the central tile region at all four tabulated stations were three levels or less. The largest remaining off-center change (28 connected tiles averaging −12.57) was visible high in the distant tree line near 6684.4 m. On the approach from 6550 m the patch stayed active. After staging at 6625.6 m, the same distant sector switched at 6684.63 m at speed and 6684.10 m at a crawl. The central road region had no tiles changing by more than 20 levels over either frame, and mean changes were under 0.05. There is still a small distant shade change through foliage. I did not widen the entire corridor to remove that last background difference given the overflow risk. A follow-up could measure a continuously blended far silhouette if it distracts during Tyler's ride.

I inspected sequences at 06:24, fixed noon and the moving cycle near golden hour, including a stationary hold while the live sun direction changed. SGNoon and SGDawn captured 72 frames each. SGCycle captured 182, progressing from 17.9700 to 17.9901 hours with a stationary sun refresh at frame 380. This is a short sample of the cycle. SGCockpit captured eight stationary and eight moving steering frames with clean grip and mirror edges and visible reflections. The reversal test changed direction on the road using the spawn transform. A rider turning their head through every angle was not tested.

All 28 final-policy sessions including diagnostics and timed runs passed with no marking or pool messages. The rejected simple-radius control and earlier investigative runs are excluded. A log absence is not proof for every possible camera, clock or GPU. The untraced personal test had 74 initialization discards reported separately from the zero additional ride losses. The final timed CSV is in `Saved/SaddleGap01/Continuity/SGPace.csv`. The full private trace, timer exports, reference module and synchronized motion are under the same local folder. Raw captures and run logs are under `Saved/SaddleGap01/Runs`.

## Reproduction

Run one Unreal process at a time. These are PowerShell examples from the project root on a machine with the local R07 data. Keep the copied profile, logs and recordings private. Use a new path for every generated set. The Python comparison helper uses NumPy and Pillow, available here with QGIS. Set $python to that interpreter or wrapper. The saved file format is course number, sample index, station in metres, direction (+1 or −1), and mode. Modes 0, 1, 2 and 3 place the rig, capture a held and released pair, capture motion and capture motion with the clock ticking respectively. Nondiagnostic game sessions never read these files.

```powershell
$verify = './Tools/SaddleGap/verify.ps1'
$run = 'Saved/SaddleGap01/Runs'
$path = 'Saved/SaddleGap01/ShadowPaths-' + (Get-Date -Format yyyyMMdd-HHmmss)
& $python -B Tools/SaddleGap/shadow_paths.py $path
$path = (Resolve-Path $path).Path
$film = "-SaddleContinuity -SaddlePath=$path"
& $verify -Runs Film4-18 -Personal -Extra "$film/survey.txt -SaddleLegacy" -Label OldSurvey
& $verify -Runs Film4-18 -Personal -Extra "$film/motion.txt -SaddleLegacy" -Label OldMotion
& $verify -Runs Film4-18 -Personal -Extra "$film/motion.txt" -Label Motion
# Repeat with reverse.txt for the decreasing direction and extended.txt with and without -SaddleSimple.
& $verify -Runs Film4-18 -Extra "$film/probe.txt" -CsvFrames 416 -Label Probe
& $verify -Runs Film4-18 -Extra "$film/pin.txt -SaddlePin=4455" -Label Pinned
& $verify -Runs Film4-12,Film4-6.4 -Extra "$film/sky.txt"
& $verify -Runs Film4-17.97 -Extra "$film/cycle.txt"
& $verify -Runs Film4-12-3120
& $verify -Runs Check,Check4-22,Traverse4-18
& $verify -Runs Check4-18 -Personal -Extra '-SaddleFast -SaddleMirrorTrace' -Label Personal
$repeat = 'Pace4-18-4543','Pace4-12-3120','Pace4-6.4-4367-Down','Pace4-22-3142-Down'
& $verify -Runs ($repeat * 3) -Seconds 14 -Label Timing
& $python -B Tools/SaddleGap/report.py $run '*-Timing'
& $python -B Tools/SaddleGap/ride_report.py '*-Personal'
& $python -B Tools/SaddleGap/shadows.py '*-Probe'
function Get-ShadowRun($label) {
    (Get-ChildItem "$run/*-$label" -Directory | Sort-Object Name | Select-Object -Last 1).FullName
}
& $python -B Tools/SaddleGap/continuity.py scan (Get-ShadowRun OldSurvey)
& $python -B Tools/SaddleGap/continuity.py compare (Get-ShadowRun OldMotion) (Get-ShadowRun Motion) "$path/Compare" --fps 24 --width 1120
```

Repeat the personal run separately with `-trace=cpu,frame,bookmark -tracefile=<absolute-private-path>.utrace` to investigate hitches. Use Unreal Insights game-thread timing events. Keep tracing out of timing runs. On this installation the profiler warned about the GPU category during CSV startup. The explicit GPU stats switch still populated shadow depth and other GPU columns. Log warnings and VSM overflow flags were checked separately.

### Tyler's review

Use the existing project shortcut **Ultimate Flint County - Saddle Gap.lnk**. At fixed golden hour, ride the uphill return under the trees, then turn back on the stacked legs and look ahead toward the guardrail. Try a slow pass, a faster pass and a turn at the edge of the shade. Natural moving light and small variations in the canopy are expected. Report a sudden darkening across the road or any yellow marking message. No release build, project-wide regression suite or physical validation is claimed.
