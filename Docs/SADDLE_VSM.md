# Saddle Gap R07 • Shadow queue investigation

Local review by Tyler on `codex/saddle-gap-rendering`. The approved reference is `182962d`, which documents [the tree transitions](SADDLE_TREE_TRANSITIONS.md) in `7b4affe`. This is an R07 rendering defect. The main county, collision, bike, audio, presets and shortcut remain unchanged.

## What triggered the investigation

Before starting Unreal I read the shortcut, copied all four logs and preserved the reference DLL, symbols, module descriptor and hashes locally in `Saved/SaddleGap01/VSM-20261223-013031`. UE 5.9 Win64 Development Editor in game mode, DX12, RTX 3070. The shortcut points to R07 and a separate local profile. Reference module SHA-256 `B0B1829BC6D7FC0B2F117D822AEEB412C59E17820366EA6A566BEE0B434C5018`. Surface.bin SHA-256 `C1D42093EE5F7EDBEF59F549AAC738A96E4DB74417B834C908E21DA0C0FB70FA`.

From startup through exit, the logs show two gameplay marking messages, no page pool messages and neither warning at startup or shutdown. Times below are UTC on Dec 23 2026. The bracketed engine counters wrap.

* Latest ride ready 07:11:14.750, warning 07:13:30.904 [94], exit about 07:21:18. Terrain cell 1913 persisted through the warning. Forest deltas +42474, +40, −2909, −2825, +14, −55, −96, −5771. That last removal left 30,872 active at 07:13:28.345 [846]. A roll/slip crash transfer 13 ms before the message [93] reported speed 7.560 m/s, lateral 0.339 m/s, vertical −0.420 m/s, roll 0.963 and pitch −0.007 rad, wheel speeds 25.656/23.742 rad/s. No contemporaneous logged recovery.
* Backup ending 03.57.47 had a marking warning at 03:50:19.948 [718], 10.705 s after a 5.781 m/s impact. Different forest layout, 99 patches and a release of 6,474 leaving 17,691. Backups ending 05.12.29 and 06.16.57 were clean.
* Original camera, exact station, mirror cadence and precise reset history at the event are unknown. UE's VirtualShadowMapCacheManager reads back GPU status asynchronously and latches warnings. A message count is a lower bound. Its screen age gives no caster identity.

## Reproduction

I reproduced the release sequence with a sub-metre station sweep on the reference DLL. The first matching release was around 2,592.6 m, followed by a different add near 2,748.8 m. The rider log recorded the next +165 at 07:13:59.853 [123]. `VOriginal` and `VOrigProbe` did not reproduce the warning on upright passes. The initial synthetic fall (`VFall`) recovered at the wrong place and is excluded. The replay now establishes contact before tracking the safe pose.

With the approved rendering code and the added replay harness, decelerate from 20 m/s into the first tight bend, lean progressively in the last 16 m toward a fall at 2,623 m. Advance one 10 ms trajectory sample per rendered frame from 2,400 m. Keep the helmet camera, mirrors and world updates live. Hand over to real crash and recovery after staging the recorded transfer values. This reconstructs a credible trigger, without claiming to reconstruct Tyler's exact controller path.

* `VIAll` unprofiled reported marking at frame 1570 near 2,619.14 m. `VLean` reported it at 1571 near 2,619.22 m, 47.49° lean, camera pitch/yaw/roll −9.21/−177.60/16.62°. Release of 5,771 at 1365 near 2,592.96 m. Cell 1913, 10 visible chunks, 17 relief casters, 16 resident forest blocks. No forest change at warning time. The warning preceded transfer at 1616. A crash or reset is unnecessary to hit this threshold.
* Single omissions on the matched approach, labels prefixed `VI` (`VID` for Bank, Ground and Trees). Still warned with Timber, Inner, Frame, Fill, Rails, Hardware or Bank omitted. Cleared with Terrain, Outer, Brush, Ground or Trees omitted. These are threshold probes. No unique culprit can be assigned.
* `VLean` had zero flagged rows in 1,780 VSM samples despite the raw warning. Around CSV indices 1560–75 the peak requests, dynamic invalidations, drawn non-Nanite instances and shadow depths were 214, 191, 1,998 and 2.76 ms. Whole-run overlap diagnostics included far loblolly 117, far oak 115, far pine 109 and rails 42. No hardware entry. The indices are approximate because CPU and GPU samples are buffered.
* The engine's VirtualShadowMapBuildPerPageDrawCommands shader queues large per-instance page rectangles within a workgroup. Adjacent trees can project over several clip levels in a narrow view. The short queue can overflow even with available physical pages. Peak single bounds and total page counts alone cannot predict this.

## Intervention

I tried changing brush grouping, interleaving, ground grouping and several smaller patch sizes. These still warned, in some cases at startup. All were reverted. The retained change groups streamed tree crowns over 1,000 m instead of 500 m in SaddleWoods.inl. This spreads the existing deterministic permutation over more space. Grass and brush remain on 125 m patches. Crown load/unload thresholds stay at 450/499 m. No draw range, coverage, density, light, hill selector, rail, pool, queue or warning setting was changed.

In an offline contiguous 64-transform proxy at the bend, the maximum nearby outer oak/gum/pine counts within 145 m fell from 28/29/30 to 23/24/23. This is an ordering heuristic. The GPU's exact job occupancy was unavailable. The cost is coarser residency. Across matched frames 1500–1599, active streamed transforms rose from 30,872 to 34,236 (+3,364), in 14 instead of 16 blocks. Station, position, camera, FOV, sun, speed and lean matched across these frames. Mirrors updated 29–30 times. Three unprofiled repeats `VBlock`, `VBlock2`, `VBlock3` and targeted `VBlockP` recovered at 2,622.99 m with no marking or pool message.

The same instrumented window peaked at 215 requests, 188 dynamic invalidations, 1,555 drawn and 3.65 ms. The largest reported far loblolly overlap increased to 147. Whole warm profile means from shadows.py changed from 103.42 to 105.14 requested, 971.19 to 989.39 drawn and 2.009 to 2.156 ms shadow depths. This points toward avoiding an unlucky concentration of work. It does not show a reduction in total rendering cost.

## Verification on 45af478

Win64 Development Editor incremental build `Build-20261223-021826-34684`, four actions, MSVC 14.52 newer than preferred. Project DLL SHA-256 `DDDD699BD8284EFEBA194154A1CAF9A75FAAF9C300322DE92898648502A736A4`. The three short repeats and profile above preceded the turnaround correction. Only the verification translation unit recompiled after them. Same R07 renderer. Initialization still reports editor registration and capped catch-up warnings. No swept images were read back during timings.

**Continuous coverage** — Personal `VRoute`, 526.10 s, 40,673 test frames. Passed all ordered 5 m checkpoints in both directions (2 m tolerance). Largest observed step 1.01 m. Turned at 7,300 m and recovered at 2,400.002 m. One reset. Cell sequence 1913 → 1914 → 1913 → 1914 → 1915 → 1815 → 1816 and back in reverse. Six to 17 visible chunks, 25,563–59,878 streamed plants, 3,711 MiB peak sampled device use including other applications. No synchronous screenshots or VSM profiler.

| Moving ≥2 m/s | Frames | Mean FPS | p95 ms | p99 ms | Worst ms | >25 ms | Mirrors Hz |
|---|---:|---:|---:|---:|---:|---:|---:|
| Increasing | 19,980 | 77.53 | 19.71 | 25.85 | 47.89 | 271 | 30.00 |
| Decreasing | 19,558 | 75.80 | 20.89 | 28.41 | 45.65 | 464 | 29.96 |
| Combined | 39,538 | 76.67 | 20.23 | 26.91 | 47.89 | 735 | 29.98 |

No frame exceeded 50 ms after settling. Worst at 3,014.29 m, with a mirror update and no forest delta. Downhill peak at 3,038.86 m. Largest moving load +12,815 at 6,118 m took 13.96 ms in that sample, largest removal −12,915 at 6,178 m took 10.59 ms. GPU work may land later. There is no comparable pre-change continuous trace. The staged path yielded no additional dropped steps after 70 at initialization, but only powered tests exercise sustained live physics.

**Regression** — `VTest` day and night each passed 43,846 checks, six courses and six recoveries. 929 survey rays, worst 0.0167 mm. Golden Hour Traverse passed 535,091 checks with both directions, 31 bends per direction, off-road and rejoin cases. No changes to handling. I compared moving cockpit renders `C2Cockpit` and `VCockpit` at frames 26/29/33. Both mirrors retained visible rear scenery. No new duplicated bar, cluster or mirror edges were apparent in the sampled poses.

**Golden Hour crest** — `VCheck` matched 23 sparse poses. `VFilm` then repeated the full `C2Final` sequence with 232 matching rendered cameras at 0.5 m spacing. With C2Mask as the no-tree-shadow control, the 5,390 m gravel sample stayed 100% shaded at 100, 80, 60, 40, 20 and 10 m. Mean luma 97.59, 96.43, 94.02, 92.29, 88.46, 83.07, within 0.03 of C2Final. Top 320 rows, RGB >205 in all channels as a sky proxy. Across 231 steps the mean number of pixels changing sky classification was 659.5 → 657.3 and maximum 1,291 → 1,289. Mean disagreement between builds at the same pose was 107 pixels. I inspected paired crops at 5,290, 5,310, 5,330 and 5,350 m. The tree tunnel and shaded gravel remained intact.

**Gate** — 25/25 clean raw logs, zero marking and zero page pool messages. Four short runs before the turnaround correction, then 21 on the final DLL including a fresh short replay `VConfirm`, round trip, two crest films, three regression runs, cockpit, Personal and twelve Pace runs. No failed diagnostic or incomplete route counted toward acceptance. The original 174,220 scene instances, including forest counts 3,594 near, 11,366 middle, 93,845 distant and 13,262 solid trunks, are preserved. Streaming patches 111 → 104. The reference road hash matched after testing.

### Powered timing

Matched to the previous report. `C2Perf` → `VPerf`, three 14 s runs per path per version. Offscreen DX12, 1080p, TAA, mirrors 30 Hz, uncapped, no sound, no VSM profiler or synchronous screenshots. Exclude first two seconds. Per-column median except worst warm and crossing maxima across all repeats. Time columns in milliseconds.

| Hour / start / direction | FPS | p95 | p99 | Worst | Worst crossing |
|---|---:|---:|---:|---:|---:|
| 18 / 4543 ↑ | 93.12 → 90.85 | 13.15 → 13.88 | 13.94 → 14.55 | 15.26 → 24.38 | 13.42 → 14.04 |
| 12 / 3120 ↑ | 87.72 → 86.04 | 14.53 → 15.03 | 15.25 → 15.89 | 17.90 → 17.42 | 15.06 → 14.80 |
| 6.4 / 4367 ↓ | 92.75 → 92.69 | 13.02 → 13.13 | 13.84 → 14.08 | 23.76 → 21.82 | 13.17 → 14.14 |
| 22 / 3142 ↓ | 123.28 → 120.27 | 10.42 → 11.47 | 11.20 → 12.30 | 12.90 → 13.64 | 10.32 → 10.84 |

Every pass crossed one cell boundary. Zero settle or warm step losses. Startup discarded 48–69 → 42–57 steps. Peak process memory 3,762.64 → 3,753.70 MiB and total sampled GPU memory 3,715 → 3,753 MiB. Session conditions vary. The higher p95s are a modest observed cost, most pronounced on the night return. No evidence of a general speedup or of identical performance.

Fullscreen `C2Personal` → `VPersonal`, six powered crossings, three-second pause and recovery checks. 79.32 → 79.47 s. Moving ≥2 m/s, 90.58 → 87.09 FPS, mean 11.04 → 11.48 ms, p95 14.74 → 15.03, p99 16.43 → 16.79, worst 32.21 → 32.73 near 4,535 m, 3 → 2 frames above 25 ms. Startup discarded 63 → 68 steps. No additional losses. Station held at 4,313.76 m through pause. 2,236 captures, 28.86 Hz including pause versus 28.89 Hz previously. No duplicates or misses over seven mirror resets.

## Reproduction commands

From the project root on the R07 machine, one Unreal process at a time. The personal comparison copies saved settings, controller preferences and local sound into an ignored run folder. It uses the same fullscreen manual MT-07, R07 geometry, DX12, no ray tracing, 16× anisotropy, 0.35 sharpening, Lumen indirect and reflections off, Audio V2 and impact audition. It adds automated CountyTest, LiveTest, CountyReloadGraphics, unattended, explicit 1920×1080 and scenario flags with private user/log paths. Effective fixed Golden Hour 18:00, sun (0.933, −0.321, 0.163), TAA 100%, grass/trees/shadows 2, 30 Hz mirrors. Offscreen runs instead use a clean profile, explicit sky, unmuted warnings, no sound, no VSync or FPS cap.

```powershell
& .\Tools\VerifyFireTowerM5.ps1 -Stage Build
& .\Tools\SaddleGap\test_render.ps1
$test='.\Tools\SaddleGap\verify.ps1'
$fall='-SaddleSweep -SaddleFall=2623'
$bounds='r.Shadow.Virtual.NonNanite.NumPageAreaDiagSlots 12,r.Shadow.Virtual.NonNanite.LargeInstancePageAreaThreshold 8'
& $test -Personal -Runs ( @('Pace4-18-2400') * 3 ) -Seconds 90 -Extra $fall -Label Repeat
& $test -Personal -Runs Pace4-18-2400 -Seconds 90 -Extra "$fall -SaddleBounds" -Commands $bounds -CsvFrames 1780 -Label Profile
& $test -Personal -Runs Pace4-18-2400 -Seconds 700 -Extra '-SaddleSweep' -Label Route
& $test -Runs Check,Check4-22,Traverse4-18 -Seconds 14 -Label Test
& $test -Runs Film4-12-3120 -Seconds 14 -Label Cockpit
& $test -Personal -Runs Check4-18 -Seconds 14 -Extra '-SaddleFast -SaddleMirrorTrace' -Label Personal
$paths='Pace4-18-4543','Pace4-12-3120','Pace4-6.4-4367-Down','Pace4-22-3142-Down'
& $test -Runs ($paths * 3) -Seconds 14 -Label Perf
```

For single omissions append e.g. `-SaddleOmit=Outer` to the short pass on the pre-grouping renderer. Use [the continuity controls](SADDLE_TREE_TRANSITIONS.md) for the film path, shade mask and extended reference. Keep synchronous readbacks separate from timing. Run shadows.py, report.py, ride_report.py and mirrors.py under the same QGIS Python environment.

### Evidence and limitations

* verify.ps1 records every requested run under Saved/SaddleGap01/Checks and retains failures. Recheck with `check_render.ps1 -Batch <manifest.json>` or `-Logs <array of run.log paths>`. Raw warnings from any phase and requested profile bits 1/4 fail independently. A manifest also checks for missing requests and process results. Tests passed on Windows PowerShell and PowerShell 7 including raw-only, CSV-only, truncated, missing, duplicate, misdirected and interrupted evidence. The original JumpAll failed despite its clean profile. The prior 25 C2 controls passed.
* The first long attempt VBlockLong stopped at the turnaround. The raw log was clean and the engine test declared success, but the route checker rejected it. Corrected the phase transition, required return before recovery and replaced a stale direction-column offset with a header lookup. The rejected trace now reports the missing decreasing 7,295 m checkpoint and wrong recovery. It is excluded from acceptance.
* The sweep moves a staged bike pose once per rendered frame with real camera, mirrors and streaming. It uses wall-paced movement up to 24 m/s with curvature limits and braking, a four-second stop and heading reversal, then a separate crash/recovery at the start. It is a presentation test. Powered coverage comes from the existing Pace, Traverse and Personal tests. Traverse can take 180 simulation steps per camera update. Sweep alone gets the longer timeout, bounded by 120,000 frames, a 760 s maximum internal allowance and 840 s process deadline.
* On this Development game launch, a preallocated 2,048-row rolling trace samples end-of-frame timing, road station (−1 off surface), body and camera, sun, cell and forest activity, mirror update, crash, resets and dropped steps. A new warning queues a private snapshot under `LocalBuilds/SaddleGap01/Saved/SaddleVSM/<UTC>-<frame>.csv`. Check it with the companion log under Saved/Logs. The automated sweep additionally writes the whole trace under its own Saved/SaddleSweep.csv. The warning callback and file output fired on the reproducing runs. Abrupt exit, repeated latched events or a warning before world setup can still require the raw log.

### Controller review

Use **Ultimate Flint County - Saddle Gap**. Leave the clock at fixed Golden Hour. Ride uphill from the start, slow into the first tight bend around 2,619 m, and glance across the outside trees as you lean. If a slide occurs, recover normally. Continue past the 5,390 m crest. Check the mirrors and gravel on the way back. If the warning returns, preserve the log and newest SaddleVSM snapshot. The next rendering check should replay the captured view on this same R07 data and require three clean repeats plus both directions before changing grouping again. Wider GPU and sun-angle coverage and a controller sign-off remain open. No county-wide, packaged-game or physical accuracy claim.
