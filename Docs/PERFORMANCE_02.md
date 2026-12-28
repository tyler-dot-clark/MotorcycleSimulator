# Performance 02 • Canoe Approach

Local review for Tyler, Phase 4.2. Rendering experiment only. Keep the
P01 route, moving sun, rear framing and readable road through the woods.
Compare the return past the outfitter, its driveway and the tree line in
both panes. Keep all developed properties, access and asset roles intact.
No change to the map, phase, rider model or player presets.

## Compare or roll back

Use the same UE 5.9 Development Editor standalone game, DX12 and private
V06 Map C setup as P01. A uses `-Vegetation06 -Lighting01 -Performance01`.
B adds only `-Performance02`. Each runs in its own process from a fresh
profile. Return to A by starting the original shortcut or omitting
`-Performance02` on the next launch. The renderer choices live only in
the game process. They do not apply to PIE, ordinary editor work or packages.

The local review directory under `Saved/Performance02` contains the
shortcuts in `Ride`, the randomized `Blind.html` with separate reveal,
`Review.html` for split views and glass crops, and `Performance.html` with
per-lap, station, memory and step evidence. The motion clips sample the
ride at 20 Hz. They cannot demonstrate mirror cadence or display latency.
Keep personal profiles, recordings, licensed data, executables and review
files local.

## What changed

* **Shadows.** P01's registered rear capture still rendered dynamic
  shadows. The moving sun redrew expensive virtual shadow geometry in both
  views. CountyGraphics now selects two conventional directional cascades
  in B. The first concentrates on about 22 m at the tested settings.
  The second reaches 512 m and avoids a redundant distant directional
  shadow pass. The two views keep their own shadows. No solar quantization.
  The maps use 2048 texels per side at the tested shadow setting, with
  blending at the split and no added sharpening.
* **Trees.** PerfTreeShadows pairs eligible instances with noncolliding,
  hidden shadow casters. Use the same material cutouts and transforms with
  minimum shadow LODs of 3 for retained oaks, 2 for stems and 1 for crowns,
  clamped to authored levels. Leave single-level trees on their source.
  Stream and retire paired IDs together. Check the active transforms and
  counts after reversals and boundary crossings. The visible models keep
  their authored detail. Hardware instance occlusion uses hierarchical
  depth. B uses the conventional mesh path when raster fallbacks are
  allowed. The only eight virtualized meshes identified here were V06
  trunks with detailed conventional LODs. **Re-audit all visible meshes
  before applying this process-wide choice to a different scene.**
* **Mirrors.** BikeVisuals shares the global distance field only for the
  rider and the same-scene rear view within 2.5 m. Keep independent
  view history and occlusion, 576 × 176, 70° horizontal field, 360 m
  reach, both panes every capture and the Lighting 01 fill. Preserve
  refresh controls. A shadowless rear and removing rear ambient occlusion
  made shaded roads too bright and were rejected.
* **Streaming.** Keep one real placement per shade-pocket group resident
  so the first nearby plants do not register seven empty groups at once.
  Separate deferrable forest-floor writes from rear rendering when safe.
  No delay to mirror requests, wheel contact or required page activation.

## Reproduce

Build `MotorcycleSimulatorEditor Win64 Development`. Use native
1920 × 1080, TAA, scale 100, uncapped with VSync off and both mirrors
at 30 Hz. On the owner checkout use this local check from the project root.
It writes a timestamped JSON summary, fails on missed warmed targets or
lost steps, and requires the local profile, assets and launchers.

```powershell
& .\Saved\Performance02\Quick.ps1 -Sun M -Side B
```

For the paired suite use `-SaddleCheck -MapCDrive -MapCRoute=11 -VergeSettle
-LightingPace -PaceMetrics -MapCReal` with the existing pilot test setup.
Run `-AfterDarkHour=18`, `-GoldenHour` and `-CountyDaylight` separately,
AB then BA then AB for each. Exclude exactly five seconds once per lap,
check the entire ledger including warmup, and retain failed or incomplete
runs. Use `python -B Tools/MapC/pace_compare.py <csv> --legs --json`
to inspect an individual recording. Check wall FPS ≥60, p99 ≤16.67 ms,
zero warmed intervals above 33.3 ms and no lost steps. Track p95 ≤15 ms
separately. Do not add overlapping GPU, render, RHI and game counters.

Use separate runs for the following diagnostics.

* `-P2Hold` and `-P2Freeze` isolate direction changes and capture cost.
  Neither belongs in a timing score. Compare identical 97–135 m windows,
  dividing incremental wall cost by actual captures.
* `-P2VSM`, `-P2OriginalCasters`, `-P2Separate`, `-P2Nanite`,
  `-P2NoHZB`, `-P2Immediate` and `-P2ColdAccents` isolate components.
  Apply one at a time to B. The previous passing shadow configuration
  uses `-P2SplitBias=10 -P2Penumbra=0.36`.
* `-P2Delivery` reads back disjoint interior RGB regions of the texture
  bound to each mirror, including frames without new requests. Compare
  change IDs to the request sequence, binding flags and frame ledger.
  Age is measured at submission. `-P2Hands` measures scripted control
  sampling to simulation, camera, submission and a render-thread marker.
  Neither measures hardware input to monitor scanout.
* Exercise routes 3 and 4 with `-PaceClock`, then `-PaceFast` separately.
  Route 3 with `-P2Soak` uses three connected circuits without a reset,
  clock seek, visit or speed override. Recheck the same cycling approach
  before and after. Protect the existing path tolerance.

## Local evidence and limits

Code checkpoint `fb6b31c` compared with the P01 mode from `396e7f8` on
the same binary. Win64 UE 5.9 Development Editor game on a 5700G and
RTX 3070, with 32 GB system RAM. Native 1080p. The build succeeded with
a non-preferred compiler warning. All 18 timing launches verified the
same profile, oak correction, 10 crown bindings, 10,557 V06 conversions
without fallbacks and the local engine recording.

| Three paired repeats per row | A mean FPS | B mean FPS | Highest B p99 ms |
| --- | ---: | ---: | ---: |
| Moving 18:00, FC-0022 70 m | 29.32 | 82.11 | 15.85 |
| Moving 18:00, FC-0022 90 m | 28.78 | 81.08 | 16.25 |
| Moving 18:00, Farm Lane | 57.95 | 90.40 | 15.21 |
| Fixed golden, FC-0022 70 m | 61.03 | 81.81 | 16.00 |
| Fixed golden, FC-0022 90 m | 62.18 | 80.96 | 16.22 |
| Fixed golden, Farm Lane | 71.48 | 90.71 | 14.92 |
| Noon, FC-0022 70 m | 64.36 | 80.54 | 16.44 |
| Noon, FC-0022 90 m | 65.53 | 80.83 | 16.48 |
| Noon, Farm Lane | 72.04 | 91.99 | 14.92 |

All 27 B results passed. Of these, 9 met the optional p95 goal. There
were 52 individual late intervals, none consecutive, none over 33.3 ms
and zero steps lost including warmup. The moving return improved from
27.09 to 90.16 FPS. The optional render profile preserves the tested
content. Shadow footprints, leaf-sized gaps and highlights can differ.

* Both connected evening runs averaged over 103 FPS in B, with no lost
  steps or stalls over 33.3 ms. Individual FC-0063 legs reached 16.92 ms
  p99 despite 81+ FPS and a slowest full second of 76 frames. This is
  a residual miss. The connected night route averaged 116.70 FPS. A
  control startup failed its first combined contact check before moving.
  Preserve the failed log and use the new A/B pair for night timing.
* The three-circuit ride ran for 1,269.88 seconds and covered 8.47 km.
  B averaged 114.82 FPS as the clock advanced into night, p99 14.71 ms,
  maximum 26.46 ms, 152,386 steps executed and none lost. The second
  moving start went from 82.36 before to 81.94 FPS after. Device memory
  peaked at 2,661 MiB in sampled lap data. No pool overflow was detected.
* The faster path probes remained incomplete on both sides at the 2.25 m
  limit on FC-0021 and FC-0201. One incomplete B probe had a 346 ms
  stall near FC-0063 station 128 and lost 33 steps. The reversed-order
  repeat lost zero steps. The cause is unresolved. No tolerance or
  physics changes were made.
* Both panes delivered 29.98 and 30.02 Hz on the two wooded starts in B
  versus 28.58 and 28.61 in A. No mismatched or unbound panes in the
  measured windows. Worst woods gap fell from 72.71 to 40.11 ms.
  Submission-age p95 rose from about 35 to 38–39 ms. Frame quantization
  matters here. Do not claim equal display lag. Scripted fullscreen
  input-to-submission median on the first start fell from 28.97 to 9.68 ms.
* Switching mirror rates worked. Forcing two lighting panorama changes
  while unpaused still hit 64.86 ms. Normal pause-menu changes were
  tested separately. The Map C ride does not expose ordinary fast travel.
  Physical controller feel, display latency and final visual acceptance
  remain with Tyler.

## Diagnostics outside the score

In the same 97–135 m window, freezing the rear after one valid frame
gave a wall estimate of 13.17 ms per actual P01 update with solar motion
and 12.76 ms with direction held. Traced estimates were 12.75 and
12.17 ms. A fixed preset changes other lighting inputs. Do not use it
as the held-direction control. In the early moving-start probes the
original configuration ran at 30.07 FPS, cascades alone at 48.73,
shadow geometry alone at 53.60 and the combination at 61.35.

Median GPU scene scopes on simultaneous capture frames in the moving
approach trace fell from 11.13 to 2.70 ms for the rear and 17.99 to
9.14 ms for the rider. Rear shadow depth fell from 7.89 to 0.54 ms.
FC-0063 still cost 4.22 ms for the rear including 1.43 ms in shadow
depth. On the isolated return, eight of nine late intervals followed
a rear update at the observed two-frame counter delay. This is an
association. It does not explain the single 346 ms interruption.
The heavy final approach trace itself recorded an 81.25 ms frame
and one lost step. Use untraced measurements for acceptance.

One extra evening experiment with `-P2TrunkLOD=3 -P2OakLOD=4` brought
all three FC-0063 leg p99s to 15.95–16.05 ms and averaged 104.99 FPS
overall. It remains a separate experiment because the additional
geometry simplification needs its own full visual and timing review.

Proposed follow-up before adoption: profile FC-0063 rear caster selection,
replay the faster contact probes with separate wheel and step diagnostics,
and compare shadow detail in motion before promoting any cheaper caster.
Require the same matrix, continuous ride and mirror checks for a new default.
