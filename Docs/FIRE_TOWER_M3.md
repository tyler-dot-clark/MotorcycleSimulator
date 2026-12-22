# Fire Tower M3 · Streaming the accepted climb

Win64 Development Editor experiment. The rider reported no perceptible
difference from [M2](FIRE_TOWER_M2.md) on the controller. The personal
ride confirmed both tires on both rebuilt eastern cells and no safety
holds. See the [development log](DEVELOPMENT_LOG.md) for the review.
Keep the M2 fixture and both installed rides intact. The
reference is the four-cell run `20261221-210533-16680` from `10407ac`.
The runner checks the manifest SHA-256
`df933e61a624c1941d59eaab923a1b15b032bb5c99cf5b755e22c764c3faffcb`
and the five payloads before launching. No edits to the survey, grading,
two-patch pitch, simulation tuning or graphics presets are needed.

## Compare with an Xbox controller

1. Double-click **Fire Tower B - M2 Four Tiles** in the project root.
   Ride the familiar climb. Exit fully before switching.
2. Start **Fire Tower C - M3 Streaming** in the same folder. Ride from
   The Fork past West Overlook and The Notch to Fire Tower. Watch the
   distant trees and road edges during the first kilometre. Check the
   climb through cut 7 at about 2.29 mi and turn around near cuts 8–9
   (2.82–2.90 mi). These distances are approximate from The Fork.
   Check pitch, supports, rails, shadows and recovery on both sides.
3. Exit, then open **Fire Tower C - Last Ride Report** in
   `LocalBuilds/Shortcuts`. On a complete uphill ride expect SE and
   NE released, read from disk and used by both tires, zero holds and
   zero rejections. An early exit can show only a release or reload.
4. Compare the corresponding **B** and **C** downhill links in that
   folder. On descent the eastern tiles normally retire near the foot.
   Continue back uphill in the same ride to see them return. Check the
   report after each session. There is no in-ride debug overlay.

Personal setup is a one-time operation using
`Tools/SetupFireTowerM3.ps1 -RunDirectory <passing C directory>`.
It reads both B links, checks the mountain, clones selected private files
into an independent C profile, and refuses to replace existing links.
Later changes to one profile do not propagate to the other.

## A · Lifetime and proof of reclamation

The route lives for the session. M2's persistent child arrays, shared
160 m sections, ISM groups, solid lookup, spatial brush bins and foliage
cull listeners were the main obstacles to release. The editor switch
`-FireTowerM3="<verified directory>"` builds all four initially. This
allows the same ordered vegetation pass, parent addresses, canopy shading
and crash IDs as M2. It does require the complete mountain at startup.

| Lifetime | Resources |
| --- | --- |
| Session | Route, planting mask, rim, horizon, species assets, canopy map and placement recipes. Shared visuals for continuous rails, retaining walls and summit structures. The M2 long-range tree species retain their original culling. |
| Distant | Each cell has an indexed, visual-only proxy with locked border vertices. It has no deck queries or collision. The detail and proxy sections switch together. |
| Generation | Leaf triangles, 6 m lookup, paint and parent attributes, per-cell display batches and cooked deck panels. Near foliage, trunk and roadside collision groups and soft contacts. |
| Retirement | Remove registered contact mappings and cull listeners, clear the leaf, destroy detail components in batches and wait for a render-command fence. Normal play leaves reclamation to Unreal. Only the isolated cycle test asks for garbage collection and checks old weak handles even for unreachable objects. |

Each collision instance belongs to the cell containing its center.
Soft-contact bins stay indivisible with their center owner. Structures
crossing the cut keep one continuous visual and never gain duplicate
collision. Placement recipes retain translations, rotations, sizes, IDs
and brush bounds. Rebuilding instances does not depend on RNG call order.

First passing A run `Saved/FireTowerM3/20261221-215356-22136`, source
checkpoint `0ea3c3c`. At The Fork the NE test alternated absence and
real file-backed reconstruction 11 times. Gen 1 through 12 restored
82 components, 6,023 instances including 4,910 collision cores and 928
additional brush contacts. The tracked detail footprint alternated between
zero and 10,294,664 bytes. The ledger counts leaf vector capacities,
mesh section buffers and logical ISM, contact and brush storage. It excludes
retained recipes and proxies, object overhead, Chaos internal structures,
allocator slack and GPU backing. SW support stayed live. NE deck traces,
CPU support and the probe for trunk 29725 disappeared and returned.

After the first cycle, request to activation measured 724 ms median and
760 ms maximum. Restored process memory ranged from 3,969 to 4,172 MiB
and settled around 3,971 MiB. The process samples include unrelated
cached resources. The independent object and physics probes are the
release test. These short tests cannot establish a long-session bound.

## B · Streaming policy

`FireTowerStreamPolicy.inl` measures planar separation to a survey
quadrant. A serpentine road can approach the same boundary long before
the next intersection along its centerline. The surrounding reserve also
protects sideways slides, reverse travel and the off-road approach.

* Release one eligible active tile per tick beyond 1,160 m, provided
  its projected separation exceeds 850 m. The horizon remains visible.
* Request below 965 m for NE and 1,010 m elsewhere. Extend the trigger
  to 800 m plus speed times 3 s for NE or 7 s for the heavier cells,
  capped at 1,120 m. Also check forward projection against 800 m.
  The 800 m band clears the 762 m foliage fade. NE rebuilt in under
  0.8 s in the cycle test. SE required more panels and about 1.7 s in
  the traversal. The lead includes extra time for a direction change.
  These margins are specific to this mountain and machine.
* A worker validates and decodes a fresh cell file. Drop obsolete reads.
  Schedule registration and retirement in cooperative slices with a
  1 ms target, prioritizing the destination, then the closest tile.
  An individual Unreal operation can exceed the budget. Only publish
  the surface after completing the visual and collision work.
* Keep an omnidirectional guard of 40 m plus 0.35 s of motion around the
  bike, including during crashes. Hold on verified ground if that guard
  is compromised. No catch-up, substituted surface or alternate file.
  Keep the old pose while recovery preloads the 800 m destination
  neighborhood and verifies actual pavement. A permanently invalid file
  requires repair and a fresh session.

B gate `20261221-215834-29372` (checkpoint `16a3a50`) and C replay
used continuous measured-bar control, 36 advances of 1/60 s per rendered
frame. There were 161,678 uphill and 137,450 downhill physics steps,
all nine front/rear straddles each way, no forced holds and zero dropped
steps. These accelerated runs test continuity and are excluded from
frame-time decisions.

Ordinary uphill events from the C rerun, in metres from The Fork.
Both cells went from gen 1 to gen 2 without a stress policy.

| Cell | Released | Requested | Decoded | Active | First front | First rear |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SE | 12 | 322.123 | 327.149 | 582.878 | 3682.098 | 3683.510 |
| NE | 12 | 939.382 | 941.633 | 1042.224 | 4533.714 | 4535.091 |

The ordinary descent released SE at 61.563 m and NE at 24.384 m.
The separate recovery test refused an unloaded spawn and held the old
pose at 15.614 m. Both eastern cells rebuilt, NE in 400 ms and SE in
1,388 ms, before recovery at 4,599.999 m with both tires supported.
The western cells stayed resident during the traversal.

The road enters NE for just 133.46 m. SE stays within 29 m of this
segment, well inside the reserve. After the full climb, paired 21 m/s
rolling starts in opposite directions across cuts 8 and 9 exercised
rapid direction changes with road and trunk probes. These are staged
starts, so a continuous controller U-turn remains a rider check.

## C · Verification at 0758adc

Run `Saved/FireTowerM3/20261221-220831-19820`. Compare
`report.json` and each session's `run.log`. The fresh M2 uphill and
M3 downhill checks passed 3,853 assertions each. M3 uphill passed
3,866 including the controlled view tests. These include both lanes
and directions, Notch passes, corner ownership, airborne landing,
verge rejoin, crash and recovery at crossing 7. The resident replay
compared deterministic ownership records and seam results to M2.

* 230 cooked hits (NW 81, NE 27, SW 80, SE 42) including five
  sliver probes at crossing 8. Largest seam discrepancy 0.000007 mm
  against 1 mm. Independent pavement ripple 0.11786 mm against 0.25 mm.
  All four placement checksums matched with zero duplicate or missing IDs.
* Missing and corrupt disposable NE inputs exited with process code
  zero. Explicit rejection and absence of a successful spawn determined
  the result. A staged reversal during a pending read discarded the
  result. Three in-play holds at 4,506 m, with 23.35 m of clearance,
  preserved the bike during missing, corrupt and delayed reloads.
  The harness repaired its test input and retried. Normal gameplay
  does not silently bypass the failure.
* Inspected 21 matched M2/M3 helmet views and six more pairs with
  detail absent and reinstated. No obvious hole, displaced tree,
  disappearing horizon or duplicated structure in the images. Compare
  `M3Pairs0.jpg`, `M3Pairs7.jpg`, `M3Pairs14.jpg` and `Far.jpg`
  in this run, or open the local `Review.html` beside its captures.
  The runner produces raw PNGs. The sheets and viewer are local review
  aids. Stationary pairs cannot rule out a single-frame pop in motion.

Controlled visual checks exercised every tile, including deliberate
retirements much closer than the production eviction radius. The first
return for each had the same resources as startup.

| Cell | Test station m | Components | Instances | Tracked bytes | Faces | Panels | Decode ms | Request to active ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| NW | 3611 | 226 | 22,954 | 70,726,164 | 116,533 | 20 | 29.40 | 1,469 |
| NE | 12 | 82 | 6,023 | 10,294,664 | 16,191 | 2 | 3.99 | 382 |
| SW | 4975 | 290 | 29,916 | 88,817,200 | 147,999 | 25 | 38.35 | 1,393 |
| SE | 1047 | 154 | 14,552 | 55,893,448 | 93,751 | 15 | 21.88 | 1,200 |

In C's repeat of A the ten warmed NE returns took 708 ms median,
725 ms maximum. Restored working set changed by −167.88 MiB from
first to last warm cycle. All eleven object and contact checks passed.
Forced-cycle and screenshot timings include test-specific scheduling.

## Performance

UE 5.9 Win64 Development Editor, offscreen DX12, 1920 × 1080, noon
helmet camera, TAA 100%, grass/trees/shadows 2, mirrors 30 Hz,
no VSync or cap. Timing runs used temporary profiles without sound.
The tests include rendering. No screenshot requests, accelerated steps
or failure injection in the frame samples. GPU memory is sampled
device-wide usage on the RTX 3070, including other processes. Process
peak RAM includes initialization with all four cells.

### Real-time continuous approach

Stage at 655 m after the initial retirements, then time from 660 m
through 1,030 m using actual frame deltas, no intervening resets.
Elapsed 102.67 s M2 and 102.66 s M3. Times in milliseconds.

| Ride | Frames | Median | p95 | p99 | Worst | >16.67 | >33.3 | Dropped steps | Peak RAM MiB | GPU peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M2 | 7998 | 11.730 | 18.532 | 20.040 | 32.914 | 1520 | 0 | 0 | 4049 | 3531 |
| M3 | 7979 | 11.723 | 18.567 | 20.335 | 30.551 | 1536 | 0 | 0 | 4159 | 3559 |

P99 rose 1.47%. The real-time test starts farther up the road than
the continuous traversal, so the SE request occurs on the next approach.
From each request through 0.5 m past activation the worst frames
were 18.99 ms SE and 23.23 ms NE (M2 in the same station ranges
17.63 and 19.94 ms). Neither was the worst frame in the full run.

| Tile | Request → active m | Decode ms | Elapsed ms | Total sliced work ms | Largest slice ms | Final commit ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| SE | 703.678 → 708.810 | 24.07 | 1519 | 221.17 | 6.41 | 0.110 |
| NE | 938.200 → 940.728 | 4.13 | 683 | 69.08 | 3.55 | 0.113 |

Peak planner time of 6.415 ms occurred in a 10.484 ms frame.
The 1 ms scheduling target is soft. In the separate forced NW view
test a slice reached 10.87 ms. Investigate individual registration
and cooking cost before relying on these budgets at larger scales.
Peak RAM was higher for M3. The current experiment proves component
release and reconstruction, without establishing global memory savings.

### Matched motion windows

One warm-up plus three measured repeats of eight original windows and
18 directional boundary windows. Each ran at least 198 physics steps.
These compact windows kept all four cells active. They isolate contact,
rendering and planner overhead. Use the continuous approach for frame
cost during actual disk reads. Results from the three warm passes in ms.

| Ride | Frames | Median | p95 | p99 | Worst | >16.67 | >33.3 | Dropped steps | Peak RAM MiB | GPU peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M2 | 9142 | 13.261 | 20.026 | 22.313 | 39.135 | 2373 | 2 | 0 | 4040 | 3619 |
| M3 | 9192 | 13.178 | 20.065 | 22.445 | 34.734 | 2304 | 1 | 0 | 4161 | 3682 |

Warm p99 rose 0.594% against the fresh resident run. Drops are deltas
inside each pass. The cumulative startup counters stayed fixed at 82
and 85 throughout the measured M2 and M3 windows respectively.
M3 end-of-pass working sets were 3,927 / 3,936 / 3,933 MiB rounded.

| Boundary | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | All crossings |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M2 p99 | 19.48 | 20.09 | 20.57 | 21.76 | 21.98 | 22.01 | 21.53 | 18.55 | 19.84 | 21.19 |
| M3 p99 | 19.29 | 20.05 | 20.69 | 21.61 | 22.02 | 23.59 | 21.48 | 21.51 | 20.25 | 21.46 |

Both modes spiked on the first warm descent at cut 1. M3 at 143.343 m
and M2 at 144.154 m. M3's next two cut 1 maxima were 20.56 and
21.26 ms. M2 also spiked near cut 6 on pass two. No retirement or
reactivation coincided with any spike. The exact cause is unknown.
Cut 8's isolated p99 was 16% higher, so check it on the controller.
Its M3 maxima by pass (22.57, 25.16, 25.56 ms) were within the range
of the M2 worst case (26.29 ms). The paired runs contained only seven
M3 and six M2 frames at or above 22 ms there. No repeatable streaming
stall appeared in the recorded tests. These are short samples on one
PC, without a guarantee of a locked 60 Hz or a long-session soak.

## Reproduce the evidence

Close editor and ride windows. From the repository root on Windows
with the accepted local M2 data, run

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyFireTowerM3.ps1 -Stage C
```

C includes the Development Editor build, County60, Pitch, A, faults,
B, views, pace and motion, one session at a time. The runner uses
`UE59_ROOT` or the usual 5.9 installation under the user profile.
For diagnosis use `-Stage A`, `B`, `Faults`, `Views`, `Pace` or
`Motion` separately. Each run writes fresh local evidence under
`Saved/FireTowerM3`. Keep the M2 evidence directory, including
the reference logs. The runner rechecks the accepted hashes on exit.

For the full event trail after a test, substitute the evidence folder
for RUN below. For the latest personal C log omit `-LogPath`.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\ReadFireTowerM3.ps1 -LogPath .\Saved\FireTowerM3\RUN\M3-up\run.log
```
