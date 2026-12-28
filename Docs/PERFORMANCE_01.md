# Flint County performance 01

Local review for Tyler, starting at [Lighting 01](LIGHTING_01.md) `aaa9f7a`. Development Editor, Win64, DX12. This keeps the current Phase 4.2 neighborhood. The rider needs to recognize the same outbound and return views in both directions, including the rear glass. Keep the seasonal outfitter entrance, wooded access and open workshop sightlines. The roadmap decision is to measure this buildout before any expansion. There is no adoption or phase change here.

## Ride and rollback

Use the local `Saved/Performance01/Ride` shortcuts. Both copy the same local profile, start the manual MT-07 at fixed Golden Hour and use V06 with Lighting 01. Enable the time cycle at 18:00 to try the hardest case. Between automated checks a queued personal ride has priority. Exit the ride before switching sides.

**A** runs the original lighting and tree renderer. **B** adds `-Performance01`. Choose A to roll back, or remove that single argument and restart. No setting file, content package, tree source, GIS layer or original shortcut needs restoration. The older Lighting 01 A and Vegetation 06 A shortcuts are different controls.

## What changes

- In `Vegetation05.inl`, the existing 64 m detail pages keep the same membership, activation tests, load budget, hysteresis and stable per-page transforms. Group the 446 retained oak tips by cell, high-detail trunks in 192 m regions per form and their shared far trunk proxy in 256 m regions. A remote add or release now updates a local instance component. Each group retains the source mesh, material slots, minimum LOD, culling band, shadow behavior and non-colliding role. The permanent V06 foliage is untouched.
- In `CountyGraphics.cpp`, request `r.Shadow.Virtual.Cache.FramesStaticThreshold=5` for **fixed** lighting in the opt-in V06 editor ride. This is a process-wide cache age, including other primitives. It replaces the engine default of 100 frames in that process. UE still invalidates changed casters. Repeatedly changing primitives do not go static while they keep changing. The threshold controls how soon a quiet primitive returns to static caching. Quality settings, sunlight, time, projections, page resolution and the mirror schedule are untouched.
- The first prototype used smaller groups in all modes. That added about 180 median submissions in the moving-sun canopy sample. It could not save the directional pages with the sun moving and hurt some frame times. The final version uses the original large batches and initial cache threshold for the cycle. Changing the cycle setting exchanges the active bindings on the next forest update. The alternate components are empty when unused. There is a one-off cost on changing mode. It does not replan or repopulate the map. The `-VergeScale` stress check switches both ways and verifies transforms, instance IDs, total counts and empty groups.

## Repeat the measurements

Use the local Lighting 01 B launch setup for **both** sides with a fresh copy of the same seed for every process. Use one UE session at a time. Keep live 30 Hz mirrors, 1920 × 1080, TAA, scale 100, VSync off and no frame cap. Check the oak material, ten active crown bindings, `converted=10557 fallback=0`, and the recording in each log.

1. In the [existing Map C harness](LIGHTING_01.md), run `-SaddleCheck -MapCDrive -MapCRoute=11 -VergeSettle -LightingPace -PaceMetrics -MapCReal`. Use one of `-CountyDaylight`, `-GoldenHour` or `-AfterDarkHour=18`. Vary only the performance switch within each pair. Alternate AB, BA, AB. No captures or heavy tracing. `-PaceSingle` is for short investigations only.
2. The three independent powered approaches are FC-0022 from stations 70 and 90 and FC-0202 from 143. Each session produces `Saved/MapCLap_11_0.csv` through `_2.csv` under its isolated profile. The 70 m start ends near 150 m. Use the second start for the complete 135–155 m window.
3. Run `python -B Tools/MapC/frame_report.py path/to/MapCLap_11_0.csv` with one or more files. Keep full rows and skip the first five seconds once per lap for warmed comparisons. FPS is count divided by summed wall intervals. Percentiles use nearest rank. Count strict exceedances of 16.67 and 33.3 ms. Check the final step ledger as well as the sampled dropped counts. The engine duration counters overlap and can lag by frames. Do not sum them. Mirror counts measure scheduled captures. Confirm the imagery separately. The new columns are opt-in.
4. For connected rides on routes 3 and 4, `-PaceClock` advances the existing clock while the test driver owns ticking. `-PaceFast` allows a 16 m/s target on eligible straights while retaining curvature and braking limits. Neither changes manual controls or dynamics. These are functional traversals, separate from the three repeated starts.

## Evidence

Private local artifacts in `Saved/Performance01` include the split viewer in `Review.html`, `Performance.html`, every CSV source path, `Windows.csv`, `Stalls.csv`, timing traces, process snapshots, build logs and test commands. No rider data, captures or licensed content belong in this document.

### Results on the review PC

Code checkpoint `396e7f8`, Development Editor DLL fingerprint `D3A4D2163C9728C2`. The incremental build compiled two units and succeeded with the existing compiler preference and Fab dependency warnings. Runs 4–6 are the final 18 launches. Runs 1–3 belong to the superseded prototype. The RTX 3070, Ryzen 7 5700G and 32 GB machine also ran ordinary desktop applications including Discord, Brave and ChatGPT. No RimWorld was observed in the baseline check. No applications were closed. Per-process snapshots cannot rule out all contention.

Means of three individual warmed results. Counts sum the three runs. Every candidate fixed run averaged at least 60 FPS, but every scenario missed the 16.67 ms p99 target. No general steady-60 claim.

| Light | Start | A → B FPS | A → B p99 ms | Frames over 33.3 ms A → B |
| --- | --- | ---: | ---: | ---: |
| Noon | FC-0022 70 | 59.33 → 64.36 | 26.48 → 22.86 | 5 → 0 |
| Noon | FC-0022 90 | 64.69 → 65.55 | 22.48 → 22.01 | 5 → 0 |
| Noon | Farm 143 | 69.68 → 71.92 | 20.75 → 19.57 | 0 → 0 |
| Fixed 18 | FC-0022 70 | 45.05 → 60.79 | 37.08 → 26.19 | 22 → 3 |
| Fixed 18 | FC-0022 90 | 58.65 → 62.10 | 29.65 → 25.85 | 11 → 6 |
| Fixed 18 | Farm 143 | 68.17 → 71.41 | 21.98 → 19.37 | 0 → 0 |
| Cycle 18 | FC-0022 70 | 29.39 → 29.43 | 38.04 → 38.34 | 514 → 520 |
| Cycle 18 | FC-0022 90 | 28.87 → 28.82 | 38.67 → 38.84 | 608 → 621 |
| Cycle 18 | Farm 143 | 58.02 → 58.00 | 22.39 → 22.56 | 0 → 0 |

All 90,952 requested simulation steps executed across those laps, including the five-second warmups. The process-start catch-up warning preceded each timed test. The ledger already had 44–55 discarded steps at its initial reading. Do not generalize the zero in-lap loss to startup. B sampled device-wide VRAM peaks of 4,547–4,697 MiB and process peaks of 4,514–4,563 MiB. No logged VSM overflow. Measured clock and light yaw advanced in every cycling pass. Mirror scheduling varied from 28.6 to 30.1 Hz against the unchanged 30 Hz limit. Under 30 FPS a new frame cannot always be supplied at 30 Hz.

### Diagnosis

The stock DLL with the oak fix, before optimization, yielded 54.88 / 59.56 / 65.80 FPS at noon, 42.15 / 55.18 / 50.33 fixed and 29.21 / 28.92 / 54.57 moving in start order. These are individual diagnostic baselines. The paired A rows above control for run variance and verification instrumentation.

In the separate cycling trace over 97–135 m of the first approach, median GPU shadow depth work was 19.54 ms, projection 0.44 ms, base pass 3.74 ms and prepass 1.91 ms. Holding only the sun direction during that cycle gave 15.78 ms depth and brought static page hits from zero to 28. The other sky updates continued. The fixed panorama is a different test. Direction changes invalidate the clipmap in UE 5.9. The main scene and rear capture both consume shadow time. Their overlapping CPU and GPU durations must not be added. The GPU cost of shadow rendering alone can exceed the 16.67 ms budget.

Temporary 70 m diagnostics measured about 48 FPS with mirror updates frozen, 37.9 with retained oak shadow casting omitted, 33.8 without the replacement crowns casting. Removing tree shadows together dropped depth work close to 1 ms early in the approach. These are separate, interacting effects. None of those shortcuts are in B. Coarse-page exclusion, forced invalidation, per-instance occlusion and alternative batching did not establish a sufficient benefit. The profile exports included category warnings, so use only populated counters and cross-check GPU events. Heavy traces were excluded from timing.

The fixed-sky noon and 18:00 candidates had no warmed frames over 33.3 ms in the 142–146 m interval. Moving light still had 83 there across both starts versus 84 for A. Fixed Golden Hour still spikes near 127–128 m from the earlier start and 147–148 m from the later start. Do not interpret the disappearance of a peak at one station as elimination of streaming costs.

In a separate fixed 18:00 B trace, shadow depth reached 22.4 ms at frame 720 near 127.3 m. From the later start it reached 24.0 ms at frame 1620 and 23.4 ms at 1625. Frame 1623 at 146.85 m recorded 39.58 ms wall, 39.32 ms render, 4.77 ms game, 22 static pages invalidated and 19,374 non-Nanite instances drawn in the shadow counters. Projection was about 0.4 ms. These pipelined counters describe a burst across adjacent frames. A nearby six-instance V05 update preceded the later peak in two of three untraced repeats. One repeat had no nearby V05 edit. The evidence supports shadow redraw bursts but cannot assign them to one streaming layer.

The same diagnostic ended its 1,900-frame CSV capture during the subsequent Farm Lane warmup. Frame 1900 lasted 91.04 ms at station 143 while stationary. The ledger advanced by three discarded steps on frame 1901. This coincided with profiler finalization. The exact contribution of the profiler is uncertain. Keep that loss in the diagnostic record and keep traced runs out of the performance table.

### Visual review

The separate visual suite used the same DLL and seed as the timed set. It paired 53 parked 1920 × 1080 views across noon, fixed and cycling 18:00, dawn, sunset, twilight and night, including low and high beams. Five synchronized moving comparisons covered the wooded approach, the reverse climb, Farm Lane, Workshop Drive and the night arrival. All 1,491 motion pairs matched on sampled time, station, direction and speed. These are 20 Hz visual samples. Use uncapped lap data for frame pacing.

The local viewer links to full-size images and the frame report links to decoded RGB differences. Across all pairs the largest frame-wide mean absolute channel difference was 2.31 levels out of 255 at the noon turn-in. This is a screening measure. Temporal sampling, grass, small clock differences and compression affect it. In sampled frames including the noon entrance, fixed sunset pasture, oak return, shaded pavement, dusk skyline and night approach, I saw no new holes, tree line changes, obvious shadow jumps, stale glass or lost surface detail. A discrete capture can miss brief shimmer or popping. Tyler should check the approach in real time, look back at the store in the mirrors, then enable the cycle and repeat.

### Functional coverage and limits

- The separate B tree sweep checked 1,265 occupied cells and revisited its first cell. All 11,111 authored roots, including retained trees, paired with their live transforms without faults. Each timed launch logged the 10,557 V06 conversions without fallback. The ledger checks instance presence and pairing. The image suite checks appearance.

- Stress changes of layout verified 14,347 / 27,083 / 10,665 / 14,347 instances with no errors. The remote empty stop retains distant trunk proxies. Rebinding took 6.44 and 3.86 ms of game-thread work. This does not time the complete settings transition. The map and forest check passed 21,128 assertions.
- The 3.32 km route 3 return through the outfitter, pad, parking and Motor Works passed 70,966 checks. All 63,106 steps executed. The clock went from about 17:00 to 20:31. FC-0022 legs averaged 36.9 and 35.0 FPS despite a 65.5 route average. The 3.01 km route 4 night return through Farm Lane passed 80,067 checks and executed 48,258 steps. Its warmed average was 99.35 FPS with p99 14.71 ms.
- Faster probes were partial. At up to 55.1 km/h, B completed the outward wooded approach, parking maneuver and wooded return, then exceeded the unchanged 2.25 m test path tolerance on FC-0021 at 2.272 m. The faster night probe hit 2.252 m on FC-0201 in both A and B at 15.18 m/s, within 0.25 m of the same station. Road samples remained valid. No steps were dropped in those probes. Do not claim a full fast lap or controller validation. The local faster-run tables retain the failures separately.
- Proposed follow-up for Tyler after review: isolate exact silhouette-preserving shadow geometry and duplicate main/rear depth work in a small trace study. Require the same moving-sun controls and mirror comparison, including the shaded return, before adopting any change. Separately validate the automated steering target at higher speeds against A before using it for a full-lap performance claim.
