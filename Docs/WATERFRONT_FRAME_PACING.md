# Waterfront frame pacing

## Design decision check

Tyler Clark reviews this Phase 4.1 maintenance investigation. Both private references were available. Follow [world direction](WORLD_DIRECTION.md).

- Design Philosophy, rider feedback and practice. Compare the same Motor Works round trip at normal speed and count discarded simulation steps. Preserve steering, clutch, engine, suspension, helmet and mirror response.
- World Bible, Canoe Landing and sound and light. Test the hand launch separately. Preserve east-bank access, timber deck and creek bed, separate channels, sightlines, woodland and personal audio.
- [Roadmap](FLINT_COUNTY_ROADMAP.md), Where we are and Phase 4. Keep [the accepted ride](CANOE_LANDING_WATERFRONT.md) intact. Limit changes to repeatable diagnosis and demonstrated causes. No construction, new assets, geographic changes, phase advancement or shared planning edits.
- Use the same b288613 binary on corrected Land09 and Land10. Require completed outward and return legs, unchanged tracking and visual settings, 120 Hz with eight steps maximum, honest discarded time, zero lost steps, no frames over 100 ms and p99 below 16.67 ms on warm validation. Compare contact, recovery, audio, shadow and approach checks. Evidence informs Tyler's decision about 4.2 only.

## Protocol

- Started with a clean `codex/flint-county-waterfront` at `b288613d82c4a1ee85037a324fe06f6a0a748e90`. Branch `codex/waterfront-frame-pacing`. The control and review use the same Development Editor Win64 5.9 project DLL (SHA-256 `ac9cc654d2f8f6110f462f3b87fb4e0a1450bc108311d4ab893c231a67b33e23`). This includes the two-step stationary warmup. No source build between conditions. About 169 GiB free initially. One Unreal session at a time.
- Ryzen 7 5700G, RTX 3070 8 GB, 32 GB RAM, DX12, fullscreen 1920 × 1080. Copied personal profile for each launch. Daylight at noon, TAA 100%, grass 2, trees 2, shadows 2, mirrors 3 (live 576 × 176 at 30 Hz), recorded MT-07 V2 and stereo water enabled. No quality, frame limit or warning changes. Unattended powered inputs are scripted. The original profile, plug-ins, playtest and launchers stay in place.
- A is `Saved/Land09/Review` (28 files, SHA-256 `adf88f3267790a42da37b5d8fe0b7d3a6417c148979a3536089b4f2d8b870bb3`). B is `Saved/Land10/ReviewBanks` (30 files, SHA-256 `926bfd8fe560621f6041549c5bf9101c1b426fc719f29f16b9618021c447a018`). Hash the concatenation of UTF-8 file name, space, lowercase file SHA-256 and LF for each direct file in case-sensitive name order.
- FPA00 and FPB00 are the first launches of each condition in this session. No cache flush or reboot. FPA00 also started Zen. The next six rides used warm caches, separate processes and fresh profile copies, in AB, BA, AB order. Same clock, speed, contact checks and existing timing recorder throughout. No screenshots, shadow capture or extra tracing on those eight rides. The first ten rides used the same unmodified executable.

### Reproduce from the repository root

Use a fresh label prefix when repeating. The runner creates a timestamped folder for each run in `Saved/SaddleGap01/Runs`. Preserve the exact revision and data for a control. Use the [existing runner](../Tools/SaddleGap/verify.ps1) and its [acceptance checks](../Tools/SaddleGap/check_render.ps1).

```powershell
$A='Saved/Land09/Review'
$B='Saved/Land10/ReviewBanks'
$drive='-MapCDrive -MapCRoute=3 -MapCReal'
$runner='./Tools/SaddleGap/verify.ps1'
foreach ($tag in 'A00','B00','A01','B01','B02','A02','A03','B03') {
  $data=if ($tag.StartsWith('A')) {$A} else {$B}
  & $runner -Personal -Data $data -Runs Check4-12-Down -Extra $drive -Label "FP$tag"
}
& $runner -Personal -Data $B -Runs Check4-12-Down -Extra $drive -Label FPNP -NoDevicePoll
```

Use [frame_pacing.py](../Tools/SaddleGap/frame_pacing.py) with standard Python 3. It rejects incomplete loops and checks the lifetime clock against both Timing20 phases. No log, plot, profile, audio, trace, screenshot or private input is required in version control.

```powershell
python -B Tools/SaddleGap/test_frame_pacing.py
$dirs=(Get-ChildItem Saved/SaddleGap01/Runs -Directory -Filter '*-FP*').FullName
python -B Tools/SaddleGap/frame_pacing.py --detail Saved/FramePacing @dirs
```

Follow [KI-01](KNOWN_ISSUES.md) and [the simulation clock contract](PHYSICS_SPEC.md). A CSV row ends one wall interval and records the previous advance's cumulative drops. Difference adjacent counters, include both boundaries, and inspect nearby work. Do not attribute a drop to whichever forest message happens to be nearest. The first advance has no preceding measured interval. The CSV has one fewer row than the route has updates. The wall column sums those raw intervals. The game column is delivered delta, which can diverge from wall time. Executed time on the original binary is estimated as delivered seconds less lost ticks at 120 Hz, accurate to one fractional step plus log rounding. The diagnostic build also checks the exact before and after ledger including both fractional residues. The lifetime report includes pre-route startup, with the first 240 executed steps in its init phase. The pawn's ordinary active timer stops when the route takes over.

### Diagnostic and validation commands

FPNP and FPCSV were also on b288613. Use the current runner's explicit blocking override below to reproduce FPCSV's original default. The no-poll switch and analysis tools need no DLL rebuild. From FPTrace onward the simulation and rendering code stayed the same, with new automation instrumentation at `a3be976`. Development Editor build succeeded (five actions, SHA-256 `f0c0ee102bfd9cd1796738db92a3e71d6d650d10af9193ad268485b6a6e6a5ea`). MSVC preference and Fab ToolsetRegistry warnings remain. The following uses the variables above. Only the first line belongs before rebuilding.

```powershell
& $runner -Personal -Data $B -Runs Check4-12-Down -Extra $drive -Label FPCSV -CsvFrames 5500 -Commands 'csv.BlockOnCaptureEnd 1'
./Tools/VerifyFireTowerM5.ps1 -Stage Build
$trace=' -MapCPacingTrace -trace=cpu,frame,bookmark,gpu,task,file,loadtime,log -tracetailmb=64 -LogCmds="LogGarbage Verbose"'
$review="$drive -DisablePython"
$profile=@{Personal=$true; Data=$B; Runs='Check4-12-Down'; CsvFrames=5500}
$block='csv.BlockOnCaptureEnd 1'
& $runner @profile -Extra ($drive+$trace) -Label FPTrace -Commands $block
& $runner @profile -Extra ($drive+$trace) -Label FPShift -Commands "$block,gc.TimeBetweenPurgingPendingKillObjects 31.7"
& $runner @profile -Extra ($review+$trace) -Label FPNoPy -Commands $block
& $runner @profile -Extra ($review+$trace) -Label FPNoDump -Commands "$block,TrackAsyncLoadRequests.DumpAfterCsvProfiling 0"
& $runner @profile -Extra ($review+$trace) -Label FPAsync -Commands 'csv.BlockOnCaptureEnd 0'
foreach ($tag in 'A01','B01','B02','A02','A03','B03') {
  $data=if ($tag.StartsWith('A')) {$A} else {$B}
  & $runner -Personal -Data $data -Runs Check4-12-Down -Extra $review -Label "FPV$tag"
}
& $runner @profile -Extra $drive -Label FPTool
```

The initial tests used the blocking default without an explicit override. The runner now sets asynchronous finalization only for real-time shadow CSV laps. FPTool checks that default with Python enabled. All FPV rides have normal polling, no CSV profiler, no snapshots, no extra log verbosity and the default collection cadence. Here “no CSV profiler” still includes every route timing row.

The [route harness](../Source/MotorcycleSimulator/MapCDrive.inl) records exact step accounting on real-time laps. The opt-in trace uses a 64 MiB tail. It triggers on a wall interval of at least 65 ms or one smaller spike of at least 24 ms after 55 s, waits 12 more updates, writes at most four snapshots with a 10 s cooldown and logs focus changes. Snapshot overhead stays in the audit. For example, the 51.136 ms write at FPTrace row 7319 appears in the 54.819 ms interval at 7320. Never use those runs for acceptance.

Open the resulting `Saved/Pacing-*.utrace` in Unreal Insights. Align to `FlintPacingTrigger` and the logged route row and engine frame, including the preceding engine tick. For the detailed export, substitute the paths of the local snapshot and output file, using paths without spaces for the CSV.

```powershell
$insights=Join-Path $env:UE59_ROOT 'Engine/Binaries/Win64/UnrealInsights.exe'
$cmd="TimingInsights.ExportTimingEvents $out.csv -columns=ThreadId,ThreadName,TimerId,TimerName,StartTime,EndTime,Duration,Depth -threads=GameThread,RenderThread*,RHIThread*,GPU*,Audio*,AsyncLoading*"
& $insights "-OpenTraceFile=$snapshot" "-ABSLOG=$out.log" -AutoQuit -NoUI -NoSplash -unattended "-ExecOnAnalysisCompleteCmd=$cmd"
```

## Three separate findings

### Intermittent long freeze remains unexplained

The original comparison mixed builds. WRideA used the earlier control, WRideB used the waterfront and WRepeat2 repeated the waterfront without the profiler. The new warm comparison reproduced a serious incident in **Land09 on the same b288613 executable as Land10**. There is no repeatable waterfront dependency. These data do not isolate a code regression that would justify attributing the problem to a change since 277ba5f. No new 277ba5f binary comparison was run.

| Run and location | Measured intervals and recovery | Matched smooth passage, max wall ms within ±25 m |
| --- | --- | --- |
| WRideB, FC-0062, cell 1905, 2245.07 m | At 345.93 s, row 43064 took 657.54 ms. Next intervals 22.51 and 10.82 ms. Lost 40 then 13 ticks, then 2 more around the 92.00 ms frame at 2247.32 m. The other lost tick belongs to the profiler. | FPB02 13.64, FPVB01 14.68 |
| WRepeat2, FC-0020, cell 1905, 736.29 m | At 96.96 s, rows 12394–5 took 367.34 and 374.86 ms. Counter increments 35, 0, 31. Wall intervals returned to 7.80 and 9.95 ms. | FPB02 14.38, FPVB01 14.11 |
| FPA01, FC-0020, cell 1906, 440.17 m | At 63.75 s, rows 8393–4 took 351.97 and 351.94 ms. Increments 34, 15, 13. Next 10.15, 23.85 and 5.46 ms. A 67.53 ms follow-up at 444.17 m lost zero ticks. | FPA02 13.82, FPVA01 14.47 |

The first bad row in each showed a long render counter (356.71, 332.03, 330.87 ms respectively). The subsequent game counter reached 658.82, 367.97 and 353.80 ms. GPU counters on the first rows were 10.66, 12.34 and 6.11 ms. Counters overlap, can lag or be stale and cannot identify who blocked whom. FPA01 had no forest or cell event within one second. A release followed about 1.75 s after onset, with the cell change later at 453.67 m. The older FC-0062 forest addition was about 0.78 s before onset. The two FC-0020 incidents happened on opposite sides of the cell boundary.

No synchronous save, contact, water, audio or load operation was established as the cause. No matching Windows System, Application, Defender or Task Scheduler event was found around the FPA01 interval (±4 s). That does not exclude preemption or I/O. Occasional focus/audio messages also appeared in smooth runs. Gaps in the older external GPU samples could be another symptom of a stall. FPNP skipped the once-per-second device poll and ran clean, as did most polled runs. One negative sample is insufficient to blame the poll. Neither that runner nor its timing writer runs on the ordinary shortcut.

No spontaneous severe freeze occurred inside the bounded trace series. The per-run JSON files retain the adjacent rows, counter changes, clock, recovery and nearby events. There is no call stack for those historical freezes. Keep the original eight-step cap, zero whole-step debt and honest loss counters.

### Recurring game-thread spike has a reproducible cause

In FPTrace, row 7307 (Unreal frame 7366, focus 1) measured 33.617 ms. In the synchronized export, the preceding engine tick occupied 33.892 ms including 32.182 ms of world tick. The lap update took 0.743 ms including 0.460 ms for the powered advance and contact. Collection took **30.245 ms**, including 23.353 ms in the pre-collection broadcast, of which **22.793 ms** was `PyUtil::CollectGarbage`. Unreal reachability took 5.597 ms. Render WorldTick took 21.335 ms, RHI WaitForTasks 18.397 ms and GPU graphics SceneRender 11.936 ms. Audio mix blocks in this window were below 0.3 ms. These are overlapping timelines. The Python call is on the game-thread critical path. The RHI wait is not evidence that RHI caused it.

`FPythonScriptPlugin::OnPreGarbageCollect` runs Python collection even in this editor's game mode. Moving the purge interval moved the spikes. Restoring the interval and excluding the unused editor scripting runtime removed most of the cost. The trace channels include task, file and load events. No disk or streaming stall is needed to account for this particular spike. Peak game times below use the maximum game counter within −22 to +26 ms of each logged collection, aligned by accumulated wall intervals from lap start.

| Diagnostic | Single change from comparator | Collections | Median spacing s | Median peak game ms | Range ms |
| --- | --- | ---: | ---: | ---: | ---: |
| FPTrace | Original settings with tracing | 7 | 61.103 | 32.18 | 31.22–34.12 |
| FPShift | FPTrace with temporary 31.7 s period | 15 | 31.704 | 32.97 | 30.52–39.48 |
| FPNoPy | FPTrace with `-DisablePython` | 7 | 61.103 | 13.70 | 10.65–15.91 |
| FPNoDump | FPNoPy without CSV load dump | 7 | 61.103 | 12.90 | 11.73–15.26 |
| FPAsync | FPNoPy with asynchronous CSV end | 7 | 61.104 | 12.81 | 11.27–16.87 |

The [opt-in comparison launcher](../Tools/MapC/RideWaterfront.ps1) adds `-DisablePython` to separate Development Editor `-game` processes. It preserves normal editor scripting, importer tools, commandlets, collection settings, user shortcuts and profiles. No claim of a gain in cooked games. No gameplay change, rendering change or GC interval adjustment ships with this experiment.

### The shadow profiler can stall its own ride

Row 5441 consistently coincides with the end of the 5,500-frame capture because the recorder starts before the lap. Original WRideA took 263.75 ms there (23 lost), WRideB 69.21 (1 lost), and WRepeat2 without capture 7.30 (0 lost). FPCSV on the original executable reproduced 250.39 ms (22 lost). Its log shows 234 ms between stop request and capture ending, then about 12 ms to finalize. The default `FCsvProfiler::TryEndCaptureInternal` path waits on `FileWriteBlockingEvent`.

Under tracing, the same row took 50.27 / 34.49 / 39.94 / 55.73 / 20.95 ms in table order. Removing the load report alone did not help. Letting the writer finish asynchronously with the load report restored let frames advance through finalization. The matched FPNoPy to FPAsync comparison retained all 5,500 samples and lost zero steps in both. This change belongs to the profiling runner. Ordinary shortcuts have no CSV profiler to stop.

## Matched results

The session collected 22 real-time round trips (176.79 minutes in motion and at route stops). Only the twelve matched warm runs below enter the before/after comparison. The remaining ten comprise first launches and instrumentation checks. Three older logs provide historical context. All 22 new logs confirm the same day, TAA, resolution scale, foliage, shadow and mirror settings, local V2 engine and stereo river. Both data hashes still matched after validation.

All six warm validation rides met the three targets. Across 349,947 wall intervals over 48.21 minutes (19.52 km), the worst was **30.09 ms**, p99 ranged from **12.31 to 12.85 ms**, and **zero** steps were discarded during driving. Half the runs, 24.11 minutes, were on the waterfront. The preceding six warm controls covered 348,421 intervals in 48.22 minutes. All twelve rode the same 11 legs, turned on the apron, finished at 3,252.81 m and peaked at 9.248 m/s. Errors rounded to 0.409–0.411 m. Forest update counts were 126–131 before and 128–130 after. No shadow overflow warning occurred on those rides. The first launches, historical evidence, diagnostic captures, parked checks and accelerated drives are excluded from the comparison.

| Six warm rides per group | Original total | Review total | Per ride before → after | Per minute before → after |
| --- | ---: | ---: | ---: | ---: |
| Frames over 16.67 ms | 92 | 25 | 15.33 → 4.17 | 1.908 → 0.519 |
| Over 33.33 ms | 15 | 0 | 2.50 → 0 | 0.311 → 0 |
| Over 50 ms | 3 | 0 | 0.50 → 0 | 0.062 → 0 |
| Over 100 ms and also over 250 ms | 2 | 0 | 0.33 → 0 | 0.041 → 0 |
| Contiguous incidents above 100 ms | 1 | 0 | 0.17 → 0 | 0.021 → 0 |
| Lost steps | 62 | 0 | 10.33 → 0 | 1.286 → 0 |

Typical speed stayed close. Mean of run medians 7.970 → 7.925 ms, p95 11.335 → 11.301, p99 12.512 → 12.514 and p99.9 14.294 → 14.025. Mean process peaks on A were 3684 → 3491 MiB, B 3798 → 3645 MiB. Sampled whole-device peaks averaged 3649 → 3560 MiB and 3670 → 3664 MiB respectively. Other processes affect the latter. There was only one severe incident in the baseline and none in the validation sample. This is insufficient evidence to attribute its absence to either change. In particular **the baseline waterfront alone already recorded zero dropped ticks** across its three unprofiled warm drives.

The final untraced FPTool check, with Python enabled, recorded 17.84 ms at row 5441. The profiler logged stop at engine counter 499, ending at 505 and completion at 507. This confirms that ticks continued while the writer finished. Each of the nine 5,500-frame profiles in this report had exactly 5,500 VSM samples, all flags zero. The existing CSV warning about an unavailable GPU category remains visible. GPU timing here uses the runtime counters.

## Run ledger

Historical rows start with W. The 00 rows are first launches. FPA/B01–03 are the warm controls and FPVA/B01–03 are the warm validation. All other rows isolate diagnostics on B. Each frame count is measured wall intervals, followed by the total lap updates including the initial advance. Percentiles use nearest rank. Counts use strict thresholds. Longest burst sums consecutive intervals above 16.67 ms.

| Run | Frames / updates | Median / p95 / p99 / p99.9 / max ms | Above 16.67 / 33.33 / 50 / 100 / 250 ms | Longest ms × frames, starting row | Lost steps |
| --- | --- | --- | --- | --- | ---: |
| WRideA | 57661 / 57662 | 7.71 / 12.18 / 13.63 / 15.57 / 263.75 | 21 / 6 / 1 / 1 / 1 | 263.75 × 1 at 5441 | 23 |
| WRideB | 59442 / 59443 | 7.67 / 11.31 / 12.62 / 15.52 / 657.54 | 41 / 7 / 3 / 1 / 1 | 680.05 × 2 at 43064 | 56 |
| WRepeat2 | 60016 / 60017 | 7.78 / 10.69 / 11.92 / 13.93 / 374.86 | 18 / 3 / 2 / 2 / 2 | 742.20 × 2 at 12394 | 66 |
| FPA00 | 60371 / 60372 | 7.61 / 10.85 / 12.11 / 14.02 / 37.37 | 12 / 2 / 0 / 0 / 0 | 37.37 × 1 at 29879 | 0 |
| FPB00 | 60713 / 60714 | 7.60 / 10.96 / 12.05 / 13.50 / 34.16 | 7 / 1 / 0 / 0 / 0 | 34.16 × 1 at 23031 | 0 |
| FPA01 | 59482 / 59483 | 7.76 / 11.04 / 12.29 / 14.70 / 351.97 | 26 / 5 / 3 / 2 / 2 | 703.91 × 2 at 8393 | 62 |
| FPB01 | 55763 / 55764 | 8.41 / 11.69 / 12.90 / 14.55 / 38.11 | 16 / 5 / 0 / 0 / 0 | 38.11 × 1 at 49082 | 0 |
| FPB02 | 58801 / 58802 | 7.79 / 11.40 / 12.54 / 13.89 / 36.57 | 7 / 3 / 0 / 0 / 0 | 36.57 × 1 at 7516 | 0 |
| FPA02 | 58162 / 58163 | 7.96 / 11.29 / 12.58 / 15.04 / 38.29 | 27 / 1 / 0 / 0 / 0 | 99.57 × 4 at 48090 | 0 |
| FPA03 | 58029 / 58030 | 7.94 / 11.39 / 12.50 / 13.93 / 33.22 | 8 / 0 / 0 / 0 / 0 | 33.22 × 1 at 21990 | 0 |
| FPB03 | 58184 / 58185 | 7.96 / 11.21 / 12.26 / 13.65 / 36.43 | 8 / 1 / 0 / 0 / 0 | 36.43 × 1 at 18016 | 0 |
| FPNP | 58760 / 58761 | 7.99 / 10.86 / 11.95 / 13.49 / 36.30 | 9 / 1 / 0 / 0 / 0 | 36.30 × 1 at 22370 | 0 |
| FPCSV | 58502 / 58503 | 7.89 / 11.23 / 12.36 / 13.91 / 250.39 | 8 / 5 / 1 / 1 / 1 | 250.39 × 1 at 5441 | 22 |
| FPTrace | 57985 / 57986 | 7.89 / 11.48 / 12.63 / 14.00 / 54.82 | 10 / 3 / 2 / 0 / 0 | 54.82 × 1 at 7320 | 0 |
| FPShift | 58021 / 58022 | 7.95 / 11.30 / 12.42 / 14.14 / 49.41 | 18 / 8 / 0 / 0 / 0 | 49.41 × 1 at 7627 | 0 |
| FPNoPy | 57645 / 57646 | 7.85 / 11.75 / 12.80 / 14.22 / 51.58 | 4 / 2 / 1 / 0 / 0 | 51.58 × 1 at 19738 | 0 |
| FPNoDump | 58470 / 58471 | 7.78 / 11.57 / 12.72 / 14.27 / 55.73 | 6 / 1 / 1 / 0 / 0 | 55.73 × 1 at 5441 | 0 |
| FPAsync | 57471 / 57472 | 7.90 / 11.72 / 12.87 / 14.19 / 45.64 | 5 / 1 / 0 / 0 / 0 | 45.64 × 1 at 2769 | 0 |
| FPVA01 | 58923 / 58924 | 7.83 / 11.18 / 12.44 / 13.99 / 22.46 | 3 / 0 / 0 / 0 / 0 | 22.46 × 1 at 9271 | 0 |
| FPVB01 | 57995 / 57996 | 7.92 / 11.47 / 12.59 / 13.89 / 18.61 | 1 / 0 / 0 / 0 / 0 | 18.61 × 1 at 22112 | 0 |
| FPVB02 | 58844 / 58845 | 7.90 / 11.04 / 12.31 / 14.03 / 22.21 | 5 / 0 / 0 / 0 / 0 | 22.21 × 1 at 1662 | 0 |
| FPVA02 | 58400 / 58401 | 7.92 / 11.30 / 12.51 / 14.21 / 18.77 | 11 / 0 / 0 / 0 / 0 | 18.77 × 1 at 3529 | 0 |
| FPVA03 | 58511 / 58512 | 7.93 / 11.20 / 12.39 / 13.82 / 27.79 | 2 / 0 / 0 / 0 / 0 | 27.79 × 1 at 28769 | 0 |
| FPVB03 | 57274 / 57275 | 8.05 / 11.61 / 12.85 / 14.21 / 30.09 | 3 / 0 / 0 / 0 / 0 | 30.09 × 1 at 3574 | 0 |
| FPTool | 57815 / 57816 | 7.91 / 11.67 / 13.12 / 15.50 / 32.87 | 18 / 0 / 0 / 0 / 0 | 32.87 × 1 at 50586 | 0 |

All route-relative counters began at zero. First, last and final are the first CSV row, last CSV row and logged completion. Init / warm are discard totals from the two lifetime phases. Init includes pre-route start-up. No startup loss was charged to or hidden in the measured route. For earlier runs ~ indicates inferred executed seconds and the initial lifetime counter is inferred from non-route loss. For instrumented runs the ledger gives exact executed ticks and lifetime counters at both boundaries. All times are seconds. Memory is peak process / sampled whole-device MiB. A dash indicates polling disabled.

| Run | Wall / game / executed s | Executed ticks | Route first / last / final | Init / warm | Lifetime start → end | Peak MiB |
| --- | --- | ---: | --- | --- | --- | --- |
| WRideA | 482.3167 / 482.324 / ~482.1323 | – | 0 / 23 / 23 | 64 / 23 | 64 → 87 | 3613.6 / 3586 |
| WRideB | 482.6766 / 482.590 / ~482.1233 | – | 0 / 56 / 56 | 46 / 56 | 46 → 102 | 3803.3 / 3629 |
| WRepeat2 | 482.6561 / 482.662 / ~482.1120 | – | 0 / 66 / 66 | 45 / 66 | 45 → 111 | 3819.7 / 3663 |
| FPA00 | 482.1090 / 482.115 / ~482.1150 | – | 0 / 0 / 0 | 52 / 0 | 52 → 52 | 3586.6 / 3593 |
| FPB00 | 482.1141 / 482.121 / ~482.1210 | – | 0 / 0 / 0 | 52 / 0 | 52 → 52 | 3754.0 / 3496 |
| FPA01 | 482.6232 / 482.631 / ~482.1143 | – | 0 / 62 / 62 | 39 / 62 | 39 → 101 | 3670.7 / 3567 |
| FPB01 | 482.1140 / 482.120 / ~482.1200 | – | 0 / 0 / 0 | 45 / 0 | 45 → 45 | 3748.7 / 3630 |
| FPB02 | 482.1202 / 482.126 / ~482.1260 | – | 0 / 0 / 0 | 48 / 0 | 48 → 48 | 3834.5 / 3683 |
| FPA02 | 482.1139 / 482.122 / ~482.1220 | – | 0 / 0 / 0 | 52 / 0 | 52 → 52 | 3686.7 / 3689 |
| FPA03 | 482.1172 / 482.123 / ~482.1230 | – | 0 / 0 / 0 | 48 / 0 | 48 → 48 | 3695.8 / 3691 |
| FPB03 | 482.1171 / 482.123 / ~482.1230 | – | 0 / 0 / 0 | 51 / 0 | 51 → 51 | 3810.1 / 3698 |
| FPNP | 482.1150 / 482.124 / ~482.1240 | – | 0 / 0 / 0 | 51 / 0 | 51 → 51 | 3808.0 / – |
| FPCSV | 482.2916 / 482.299 / ~482.1157 | – | 0 / 22 / 22 | 51 / 22 | 51 → 73 | 3849.0 / 3700 |
| FPTrace | 482.1085 / 482.116 / 482.1167 | 57854 | 0 / 0 / 0 | 58 / 0 | 58 → 58 | 3839.0 / 3732 |
| FPShift | 482.1274 / 482.134 / 482.1333 | 57856 | 0 / 0 / 0 | 49 / 0 | 49 → 49 | 3859.2 / 3700 |
| FPNoPy | 482.1137 / 482.121 / 482.1167 | 57854 | 0 / 0 / 0 | 36 / 0 | 36 → 36 | 3703.9 / 3708 |
| FPNoDump | 482.1187 / 482.126 / 482.1250 | 57855 | 0 / 0 / 0 | 50 / 0 | 50 → 50 | 3658.8 / 3680 |
| FPAsync | 482.1093 / 482.116 / 482.1167 | 57854 | 0 / 0 / 0 | 43 / 0 | 43 → 43 | 3667.9 / 3747 |
| FPVA01 | 482.1159 / 482.122 / 482.1250 | 57855 | 0 / 0 / 0 | 37 / 0 | 37 → 37 | 3485.2 / 3641 |
| FPVB01 | 482.1025 / 482.108 / 482.1083 | 57853 | 0 / 0 / 0 | 33 / 0 | 33 → 33 | 3632.6 / 3667 |
| FPVB02 | 482.1151 / 482.125 / 482.1250 | 57855 | 0 / 0 / 0 | 38 / 0 | 38 → 38 | 3659.2 / 3656 |
| FPVA02 | 482.1197 / 482.127 / 482.1250 | 57855 | 0 / 0 / 0 | 31 / 0 | 31 → 31 | 3471.4 / 3498 |
| FPVA03 | 482.1135 / 482.125 / 482.1250 | 57855 | 0 / 0 / 0 | 30 / 0 | 30 → 30 | 3515.0 / 3540 |
| FPVB03 | 482.1211 / 482.128 / 482.1333 | 57856 | 0 / 0 / 0 | 36 / 0 | 36 → 36 | 3643.5 / 3669 |
| FPTool | 482.1105 / 482.121 / 482.1167 | 57854 | 0 / 0 / 0 | 65 / 0 | 65 → 65 | 3802.8 / 3744 |

## Regression evidence

Same Development Editor module at `a3be976`, with the launcher and runner changes checkpointed as `426350e`. The Python audit's five fixtures passed, including first and last boundaries, bad clocks and invalid timing rows. No changes to simulation, time cap, physics tuning, visual settings, assets, audio, input or camera code. Reproduce from the root with a prepared personal checkout and the same runner variables.

```powershell
$ErrorActionPreference='Stop'
$B='Saved/Land10/ReviewBanks'
$runner='./Tools/SaddleGap/verify.ps1'
& $runner -Personal -Data $B -Runs Check4-12-Down -Extra '-DisablePython -MapCCheck -CarryCheck -WaterCheck' -Label WQWater
& $runner -Personal -Data $B -Runs Check4-12-Down -Extra '-DisablePython -MapCDrive -MapCRoute=4' -Label WQFarm
& $runner -Personal -Data $B -Runs Check4-18-Down -Extra '-DisablePython -MapCDrive -MapCRoute=5' -Label WQReturn
& $runner -Personal -Data $B -Runs Views4-12-Down -Extra '-DisablePython -WaterViews -LandPace' -Label WQShore -CsvFrames 750
& $runner -Personal -Data $B -Runs Views4-12-Down -Extra '-DisablePython -RiverViews -LandPace' -Label WQWoods -CsvFrames 750
& $runner -Personal -Data $B -Runs Film4-22-Down -Extra '-DisablePython -SaddleNight' -Label WQLighting
& $runner -Personal -Data $B -Runs Film4-22-Down -Extra '-DisablePython -SaddleNight -FarmNightReturn' -Label WQBack
./Tools/VerifyRegression.ps1 -Tier Timing
./Tools/SaddleGap/verify.ps1 -Personal -Data Saved/Land10/ReviewBanks -Runs Check4-12-Down -Extra '-DisablePython -MapCDrive -MapCRoute=4 -MapCShots -RiverPass' -Label WQMotion
./Tools/MapC/RideWaterfront.ps1 -CheckOnly
./Tools/MapC/RideWaterfront.ps1 -FramePacing
./Tools/MapC/RideWaterfront.ps1 -FramePacing -CheckOnly
./Tools/VerifyRegression.ps1 -Only Input,Experience
./Saved/Land10/test_water_audio.exe LocalBuilds/Waterfront0/Saved/FlintEnvironment/River.wav
foreach ($tag in 'WQLighting','WQBack') {
  $dir=(Get-ChildItem Saved/SaddleGap01/Runs -Directory -Filter "*-$tag" | Sort-Object Name | Select-Object -Last 1).FullName
  python -B Tools/SaddleGap/night_metric.py "$B/Surface.bin" $dir "Saved/FramePacing/$tag.csv" --poses 6
  if ($tag -eq 'WQLighting') {
    python -B Tools/SaddleGap/night_metric.py "$B/Surface.bin" $dir Saved/FramePacing/dense.csv --poses 6 --stations 4596.1009 --full-grid
  }
}
```

- The existing Timing tier passed County60, County30 and County120 in 120.17 s. Each retained 25 editor warnings (23 widget registrations, one model context protocol notice and one TextureGraph warning). These are separate from the visual tests.
- WQWater passed 30,033 checks. Two crossings, four recoveries and three cell releases. Both directions on the deck recorded 173 two-wheel samples each. Worst ray discrepancy across the three carry profiles was 0.0095 mm. Deck 194.15710 m, channel 192.18431 m, bed 191.91510 m, river separation 46.53 m. Both powered passes underneath reached the other side at peak speeds of 3.24 / 3.25 m/s. This is support and query coverage, not certification of rider clearance.
- WQFarm passed 48,263 checks at noon over 3,005.43 m. WQReturn passed 73,521 at 18:00 over 4,332.95 m. Both peaked at 9.312 m/s, with 0.413 / 0.529 m maximum error, 115 / 186 forest updates and no dropped ticks. These accelerated drives match the prior surface tests and do not measure real-time frame pacing.
- WQShore and WQWoods passed 21 and 14 checks. Both 750-frame VSM profiles had zero marking and page-pool flags. For the 400 parked samples each, median / p95 / p99 / max were 8.66 / 11.79 / 12.65 / 15.03 ms and 7.46 / 9.62 / 11.26 / 19.97 ms. The woods had an isolated over-budget frame. Parked p99 values were previously 11.67 and 10.63 ms. These single captures do not establish a throughput gain.
- Inspected contact sheets of all 14 views per site including the hand launch, timber, creek, canopy, apron and helmet mirrors. Matched 1080p RGB absolute differences from WBanks averaged 1.13/255 across views, largest frame mean 3.25 at water view 9. WBFarm averaged 0.12, largest 0.24. Water reflections and frame-dependent motion preclude a bitwise image test. No obvious missing scenery or loss of mirror detail.
- WQLighting and WQBack passed 43 harness checks each. Inspected representative high, low and unlit triplets. Forward sparse metric **17/18**. As before, the far band at 4596.1009 m had 78 of the required 80 sample points. Kept that no-coverage result. The separate full-grid check passed 3/3 there with 274 far samples, off / low / high mean luminance 5.67 / 22.15 / 54.66. Return 18/18. No reduction to the threshold.
- The existing local water mixer test passed at 44.1, 48 and 96 kHz. Maximum overlap at 200% was 0.166, 0.150 and 0.160 respectively. At 48 kHz the river, creek and apron measured −41.7, −38.6 and −64.5 dBFS. The personal run logs confirmed local V2 and stereo water. Private audio, recordings and screenshots remain outside Git.

WQMotion passed 53,921 checks with the same 2,359 moving helmet frames as BBFilm across three capture windows, matching route length, speed, tracking and zero losses. This scripted run is for comparing appearance only. Matched the 1080p JPEG names in order and averaged 8 × 8 pixel blocks before differencing RGB values. Mean absolute difference 0.402/255, largest frame mean 1.665 at index 1914. Within each window, measured absolute change between successive reduced frames and pooled the frame means. Temporal p99 was 16.108 before and 16.108 after. Largest increase in frame-to-frame change was 0.223 at index 1666. Inspected sampled moving images, the adjacent frames there and full-resolution mirror and tree crops. No conspicuous new ghost trail, missing mirror or foliage jump appeared. Downsampling and selected images can miss localized or brief artifacts.

### Ordinary launch and review route

The five original shortcuts passed read-only verification. Created five comparison shortcuts in `Saved/FramePacing/Rides`, with separate `LocalBuilds/WaterfrontPacing0`, `WaterfrontPacing1` and `WaterfrontPacing3` profiles seeded from their corresponding personal waterfront profiles. Opened each comparison shortcut in order, waited for the ready and audio logs, checked window responsiveness and closed normally before the next. All five exited 0. All confirmed the manual MT-07 helmet view, Python disabled, personal V2 and stereo river audio enabled, and 30 Hz mirrors. Presets were noon, noon, noon, 18:00 and 22:00. The shore and creek preview starts retained the safe road recovery pose. Startup discarded 46 / 41 / 35 / 57 / 45 ticks respectively, and all five warm counters were zero. The longer stationary shore check executed 8,869 of 8,869 requested warm ticks in 73.9 s. These sanity checks were ordinary launches, without the automated lap or CSV profiler.

1. Close any other Unreal session. Double-click **1 Motor Works to Canoe Landing** in the review folder. Take Workshop Drive, Landing Road west, then Canoe Approach to the gravel apron. Return the same way. Ride past the first minute, turn the bars and modulate the clutch under the trees. Check mirror edges, shadow continuity and immediate control response.
2. Separately use **3 Timber creek crossing**. Proceed slowly along the existing carry over the timber to the canoe and hand launch. Check both directions, stop the engine and listen for the water change. Use recovery to confirm the safe road return. Shortcut 2 starts at the shore, 4 and 5 repeat it at golden hour and night.
3. If there is a freeze, note approximate time, direction, landmark and any window switch. Compare against the same numbered original under `Saved/Land10`. Exit before switching. No need to adjust graphics.

## Additional checks and decision

Input and Experience passed at `426350e` (111.24 s). Input covered 24 calibration cases, 71 buffer checks, synthetic disconnect and simulated gamepad flush. Experience covered 156 menu checks, lighting, moving ride and settings reload. The runner recorded 25 and 33 warnings. Experience also logged a 420 ms launch command batch and capped catch-up. Its separate 1600 × 900 screenshot-heavy functional test discarded 24 init and 147 warm ticks (233.59 ms maximum warm delta). Three prior logs show 142 / 204 / 131 warm discards. The reload had 58 init and zero warm discards. These functional tests do not pass as a smooth-ride benchmark and are not included in the six 1080p validation runs. No warning or sample was suppressed.

**Recommendation to Tyler:** accept the isolated fixes for riding review. Hold 4.2 until a controller ride confirms control response and you decide whether to carry the remaining rare-stall risk. No 4.2 work began. The runtime evidence supports the existing scenery and handling. It cannot measure physical input-to-display latency, certify every moving transition, validate real-world motorcycle behavior or replace a personal listening and controller test. No cooked package, full release suite or second PC was tested.

For a follow-up within 4.1, repeat foreground laps alternating with and without device polling. On a machine with Windows performance tracing available, correlate the same bounded Unreal trigger with a short circular scheduler, GPU queue, hard fault and disk trace. Compare the affected and smooth passages at the same station. Determine whether the game and render threads are ready but descheduled, waiting on a GPU fence, or blocked on a specific file, driver or task. Check focus, saves, loads, audio and forest updates at that timestamp. Require a reproduced wait and a reversible one-variable comparison before changing any runtime system. A snapshot written after a trigger is itself a separate event. Keep raw results local.
