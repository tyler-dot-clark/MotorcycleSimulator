# Fire Tower M2 · Four resident cells

The control is [M1](FIRE_TOWER_M1.md) run `20261221-203119-18536/A`,
from 56e0ce4, baseline 1a7a95b. Both sides use the blended, refined QT
survey and two-patch pitch. The original Fire Tower shortcut selects
different terrain. This Development Editor experiment stays local and
leaves Sprint 23 unchanged.

## Rider review

Open one shortcut at a time from the project folder. Exit fully before
switching. Both start the manual MT-07 at The Fork, 12 m in, engine off.

* **Fire Tower A - M1 One Piece** loads the approved uncut replay.
* **Fire Tower B - M2 Four Tiles** loads only the four cells and route data.
* The two identically named options with **- Downhill** under
  `LocalBuilds/Shortcuts` start at the summit.

The links target UnrealEditor directly. Each version has its own initial
copy of the same Fire Tower player and graphics preferences, controller
layout, tuning, environmental mix, music, impact sounds and personal engine
bank. The uphill and downhill links for a version share its profile.
Preferences changed in one version will not follow you to the other.
Use the same camera, time of day, speed and lane for comparison.

1. Hold the brake, release the other controls, hold Back and tap X to
   start. Pull LB, tap B for first, feed in RT and ease off LB.
2. Compare both directions through the first two cuts, the two Notch
   approaches, the climb at 3.68 km and the two high bends at 4.54 and
   4.67 km. The road has no artificial seam markers. Distances below are
   along the road from The Fork, even when riding down.
3. Check for a handlebar or helmet kick, loss of grip, a visible line
   across the road, doubled posts or a frame hitch. Try recovering near
   the upper bends. Record the version, direction and nearest landmark
   if anything feels different. Agreement by feel awaits rider review.

## Rebuild and verify

With the editor and game closed, from the repository root on Windows:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyFireTowerM2.ps1
```

Keep the passing M1 run in place. The runner requires the original
Win64 toolchain and bundled UE 5.9 Python. A fresh ignored
`Saved/FireTowerM2/<run>` contains the report, compiler output binary,
input copy, two independent builds, offline audits, regression evidence,
and isolated editor profiles. Exact command lines are in each session's
`launch.json`. Read `report.json`, check `passed`, and inspect the
performance and image comparisons before accepting a new run.

Personal setup is separate. On first setup only, run
`Tools/SetupFireTowerM2.ps1 -RunDirectory <passing-run-folder>` in PowerShell
with the existing personal blended uphill shortcut available. It verifies
the hashes, copies only local ride data, and refuses to replace existing
links or comparison profiles. No private files belong in source control.

## Design and limits

* The offline MSVC tool decodes QTROAD01 once per clean build. The two
  cuts are county east 4,000 m and north 0 m. In metres from The Fork
  these are X = 1219.3751499728278, Y = −100.18731929617513. Local Y
  increases southward. The road and ground share a single indexed cut.
  There is no added ground outside the surveyed footprint.
* Each original edge and axis has one intersection in canonical endpoint
  order. X is cut before Y, including the four-way corner. Strict signed
  comparisons keep vertices on planes and retain near-plane slivers.
  Children inherit the parent surface, paint band and identity. The two
  deck coordinates are affine interpolants. Split faces retain the parent
  normal, tangent and projection origin so that changing the first vertex
  cannot reset the material phase. Units change at the Unreal boundary.
* QTCELL02 stores four independent little-endian indexed surfaces with
  their own 6 m CPU lookups. The manifest records extents, tile origins,
  counts and SHA-256 hashes. QT.route holds the unchanged survey, offsets,
  original outer horizon rim, retaining/rail relief and original planting
  eligibility. It has no support triangles. The editor checks the pinned
  artifact sizes and fingerprints before accepting the complete set.
* Point queries choose one cell, giving east and south ownership at exact
  equality. Tire patches, rigid-body ground, scenery and recovery share
  that path. As in M1, the hidden Chaos deck blocks visibility only.
  Road and shoulder triangles cook in local panels within each cell.
  Panels near the same cut use a common anchor on the cut plane. Terrain
  beyond the deck uses CPU ground contact. Display triangles retain the
  existing 160 m material batches, independent of the survey grid.
* Roadside runs stay continuous and are counted at their first anchor.
  Registered plants, trunks and other crash obstacles belong to the cell
  containing their center. One ordered generator pass maintains the
  random sequence and avoids generating another copy on the opposite
  bank. All cells live for the process lifetime. Eviction, reloading,
  junctions and new road authoring are outside this experiment.

## Measured comparison · 2026-12-21

Local run `Saved/FireTowerM2/20261221-210533-16680`, revision
`10407ac37832dc87c30602938591e73b23df0e05`. Relative paths below are
under this run. The verified input was
`b5abf545a81077886d3c87bb46d7a51d131af6a05f88abcd7f5e1a27d15f207a`.
Two new output directories matched byte-for-byte by SHA-256 in 1.64 s
combined including audit and manifest creation, excluding compilation.

| File | SHA-256 |
| --- | --- |
| manifest.json | `df933e61a624c1941d59eaab923a1b15b032bb5c99cf5b755e22c764c3faffcb` |
| QT.route | `b9e073ac31093e9a4a4bc9b8489560daec6a8a4dc5176f41d0c9794def8ea5ba` |
| NW.cell | `2729f997470a33a56bb1bdf0a0c7291f900be9eb4b6093f12b3532bda410b3ca` |
| NE.cell | `f38e30c7001437613ce9e76dc61e3d67fbd361da76a642f0873e231544f3867c` |
| SW.cell | `a8d1fbe77b88f45b5413b34c01f2c75e527814dffba4e431eec124d59b482ff0` |
| SE.cell | `ea6401f5a7f308ceb1aa1a782818175149f08189841601650c189412d1bacbc7` |

The editor logged zero faces on the M2 route root. It verified an
independent query in every child, submitted every child face and recorded
the following tagged deck hits per direction. Owner checks matched the
control, including position fingerprints and zero missing or duplicate
instances. Solids include trunk proxies.

| Tile | Vertices | Faces drawn | Cooked deck triangles | Hits | Trees | Understory | Rails | Walls | Solids |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| NW | 58,708 | 116,533 | 56,922 | 75 | 11,236 | 9,021 | 6 | 4 | 12,512 |
| NE | 8,334 | 16,191 | 5,058 | 27 | 4,910 | 780 | 0 | 0 | 4,910 |
| SW | 74,544 | 147,999 | 57,878 | 86 | 14,338 | 12,103 | 9 | 5 | 15,751 |
| SE | 47,217 | 93,751 | 43,402 | 42 | 5,963 | 6,665 | 6 | 3 | 7,126 |

### Boundaries

`A.txt` and `B.txt` contain the independent triangle solutions and worst
coordinates. Every crossing has 20,451 identical-XY comparisons, signed
1.40 m wheel spans at 1 cm increments, straight and diagonal shoulder
traversals and cut-line probes. Columns below give station in metres along
QT at the signed lateral offset. The final columns give each cooked
visibility surface's maximum deviation from its own CPU surface (mm)
and M2's largest actual pitch change per centimetre (degrees).

| # | Plane | −1.75 | Center | +1.75 | M1 cook | M2 cook | Pitch step |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | N 0 | 142.638681 | 143.372093 | 144.117962 | .000062 | .000003 | .0001809 |
| 2 | N 0 | 395.986132 | 397.630965 | 399.300793 | .000014 | .000007 | .0003979 |
| 3 | N 0 | 1554.322847 | 1554.128070 | 1553.931610 | .000034 | .000003 | .0010590 |
| 4 | N 0 | 2170.501377 | 2169.993042 | 2169.479445 | .000056 | .000005 | .0004019 |
| 5 | N 0 | 2467.878794 | 2467.455751 | 2467.032709 | .000077 | .000004 | .0002368 |
| 6 | N 0 | 3170.629195 | 3171.097518 | 3171.565919 | .000009 | .000002 | .0003287 |
| 7 | E 4000 | 3681.799327 | 3682.279376 | 3682.771009 | .000048 | .000004 | .0007327 |
| 8 | N 0 | 4537.172007 | 4535.772827 | 4534.382642 | .000022 | .000004 | .0005252 |
| 9 | N 0 | 4667.668195 | 4669.234857 | 4670.723719 | .000086 | .000005 | .0002102 |

* The largest discrepancy with the rounded guide was 2.377 mm at
  crossing 4 on the negative offset. Both triangle solutions agree.
  Of 187,955 probes including all sweeps, 3,798 border probes, 81 corner
  probes, The Notch and the sliver fan, the maximum M1/M2 height
  difference was 5.68 × 10⁻¹¹ mm at (1368.339067, −100.187419) near
  crossing 9. This is floating-point roundoff. No missing support,
  material mismatch or overlap away from shared edges was detected.
  Maximum additional signed pitch step was 2.33 × 10⁻¹² degrees.
* Each of the 1,611 split parents retained winding and material identity.
  The largest projected area discrepancy was 1.72 × 10⁻¹³ m². All interior
  edges had two opposite uses. Only the surveyed perimeter was exposed.
  All 5,063 samples matched byte for byte. Both distinct Notch passes
  retained their asphalt addresses. The independent 60,744-point ripple
  check measured 0.11786 mm for both builds (limit 0.25 mm).
* At crossing 8 the nearby asphalt vertex remained 0.781575 mm north of
  the cut. Its six incident parents produced 14 children. The smallest
  had projected area 0.055292 mm². All five extra cooked traces returned
  the intended support, including both tiny north-side centroids.
  Across all 230 deck queries M2's worst reported cook error was
  0.000007 mm at (201.333541, −100.167319) near crossing 2. Exact shared
  edges permit either adjacent trace owner. Away from the cut a second
  trace excluding the first component found no overlapping support.
* M1 passed 3,849 checks each way and M2 passed 3,853 each way. The
  additional four checks assert all collision tags contributed. Verge
  rejoin at 1, two-patch landing at 8, committed crash and recovery at 7,
  edge ground reaction, Home, launch and braking passed. The accelerated
  traversal uses scripted inputs. No controller was exercised.
* Disposable fixtures omitted NE and flipped one byte in SW respectively.
  Each run returned code 0 but identified its rejected file, logged four
  expected errors and never spawned. Both subsequent valid modes ran.
  See `missing/run.log` and `corrupt/run.log`.
* The paired helmet captures in `M1-up` and `M2-up` covered 21 poses.
  I reviewed `Pairs0.jpg`, `Pairs7.jpg` and `Pairs14.jpg` at the approach,
  overlook, walls, hairpin, upper slopes and tower. No visible change in
  the line, roadside spacing, sightlines or vegetation stood out.

### Frame pacing and memory

Same 1080p offscreen DX12 Development Editor route on both sides,
manual MT-07, noon, helmet, TAA 100%, grass/trees/shadows 2 and mirrors
30 Hz. VSync, smoothing, cap and sound disabled. The editor measured
15.95 / 16.09 s initializing in new processes, including 1.194 / 1.188 s
for mountain setup. OS and shader caches were retained. The first pass
warmed the route. Each pass ran the original eight motion windows plus
18 cut approaches using real frame deltas. Screenshots, file writes,
accelerated scenarios and resets were kept out of measured intervals.

The table shows wall time per moving frame in milliseconds. RAM is
process resident memory at the end of a pass in MiB. See `report.json`
and each motion profile's `Saved/TowerMotion*.csv` for the underlying
measurements.

| Pass | Frames | Median | p95 | p99 | Worst | Over 33.3 | RAM |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M1 first | 3106 | 13.140 | 19.537 | 21.493 | 24.883 | 0 | 3801.2 |
| M1 warm 1 | 3068 | 13.224 | 19.793 | 21.730 | 33.391 | 1 | 3795.8 |
| M1 warm 2 | 3070 | 13.231 | 19.793 | 21.893 | 32.239 | 0 | 3795.3 |
| M1 warm 3 | 3069 | 13.286 | 19.772 | 21.782 | 31.361 | 0 | 3795.4 |
| M1 warm pooled | 9207 | 13.251 | 19.786 | 21.782 | 33.391 | 1 | — |
| M2 first | 3065 | 13.190 | 19.947 | 21.984 | 26.631 | 0 | 3827.7 |
| M2 warm 1 | 3059 | 13.318 | 19.896 | 22.002 | 29.399 | 0 | 3829.4 |
| M2 warm 2 | 3063 | 13.292 | 19.963 | 21.847 | 27.575 | 0 | 3826.5 |
| M2 warm 3 | 3067 | 13.253 | 19.758 | 21.636 | 26.106 | 0 | 3834.8 |
| M2 warm pooled | 9189 | 13.284 | 19.851 | 21.779 | 29.399 | 0 | — |

* Each version completed all 72 moving straddles, four passes × nine
  crossings × two directions. Motion checks passed 20,916 / 20,934.
  Counts vary with frame pacing. No dropped-step counter increased inside
  these passes. Minimum observed normal load was above 1,210 N for each
  path. Largest warm helmet pitch change in the crossing windows after
  settling was 0.0291° on both paths.
* Warm p99 changed by −0.015% overall. The original eight windows measured
  22.512 / 22.454 ms p99. The added crossing windows measured 20.809 /
  20.984 ms p99. Per-crossing p99 and spikes are under
  `sessions.*-motion.per_crossing_ms` in the report.
* One uncut frame exceeded 33.3 ms at 143.784692 m on the first warm
  descent through crossing 1, 0.413 m from the centerline crossing and
  1.146 m from that lane's actual crossing. Within 1.5 m of this lane's
  cut the three warm downhill maxima were 33.39, 18.42, 18.60 ms on M1
  and 18.07, 18.42, 18.02 ms on M2. Across both directions and all
  nine cuts, M2's three warm maxima within 1.5 m were 20.78, 21.26
  and 21.23 ms. No repeatable new hitch was observed.
* Process peak RAM measured 4,044.8 / 4,056.9 MiB. GPU memory sampled
  every 500 ms peaked at 3,426 / 3,465 MiB across the whole adapter.
  These are short route samples. They cannot establish long-session
  stability. 25.24% / 25.45% of warm frames exceeded 16.67 ms. Neither
  version maintained a continuous 60 FPS under this workload.

### Shortcut checks and synchronized views

Additional checks used the saved shortcut targets and arguments with
temporary copies of their profiles, offscreen windowed rendering and
automatic exit. The four normal-speed sound checks (`M1-AudioUp`,
`M2-AudioUp`, `M1-AudioDown`, `M2-AudioDown`) reached the expected
manual spawn, reported local recording 1, V2 enabled 1 and 20 loops,
and exited successfully. Both sides used the same position per direction.
These are load checks. Fullscreen interaction, listening and Xbox testing
await rider review.

The separate fixed-rate comparison in `M1-Seams` and `M2-Seams` used
`-benchmark -fps=15 -CountyTest -FireTowerMotion -FireTowerSequence -FireTowerM2Check`.
Benchmark mode disables audio. Each path passed 5,271 checks and produced
416 images. Review of paired views at step 48 for all nine crossings in
both directions showed no obvious seam, shifted plantings or doubled
structures. This was a visual sample. Across the 26 synchronized windows,
all 5,200 matched physics rows agreed on position, speed, yaw, parent
face, pitch and tire measurements. All 650 matched frame rows agreed on
station, actor, chassis and helmet pitch and helmet height at CSV precision.
See `fixed-difference.json` and the individual `testargs.txt` files.
These extra checks are separate from the automated runner and timing data.
