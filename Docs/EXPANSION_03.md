# Expansion 03 • Saddle Gap from home

Local UE 5.9 Development Editor ride for Tyler. Local checkpoints `f18aeb9` (district), `dded0e1` (paging and rider) and `79917f8` (final rendering) follow Ranch 01 at `c9e5b79`. This work opens one named circuit. Release, phase advancement and new asset deployments remain outside scope.

## Riding it

Open the single **Saddle Gap Circuit - Expansion 03** shortcut in the private Expansion03 Play folder. It starts at Motor Works on the manual MT-07. It uses Ranch 01 B's controls, lighting, artwork, personal audio, Graphics 01 and both mirrors in a separate profile. The old remote start and preload stay with Ranch 01 B. For rollback, exit and launch that original shortcut or the Living County 01.2 home ride. No generated district or profile needs replacing. For source rollback use a separate checkout of the base revision and rebuild there with its own private inputs.

1. Turn left on Landing, left on Old Landing. Cross 155 and continue along Mill Creek past the church.
2. Bear left onto Saddle Gap gravel. Stay on the main road over the pass. Allow room for the sharp right onto Shelter.
3. Left at Laurel Branch, left on Highway 60 west, left on 155. Right on Landing, then left at Motor Works.

Review the approach to R03, the inside return at R04, the change from fill to cut at R05 and the sightline down R07. Does the reverse ride reveal Mill Creek early enough? Check the turn at Shelter, the first view of the 60 bridge and the familiar apron over the final rise. The private Rider.html includes the map and 14 parked views, 11 matched again after the rendering change. These show composition only.

### ASSET03 · Half Moon on Shelter Road

The local Development Editor circuit now looks for the private H8 sign and optional FRIED PIES blade. Coming down Saddle Gap, turn right onto Shelter. Look across the field on the right about 1 km after the turn. From Laurel Branch the galvanized back is on the left roughly 420 m along Shelter. The west face lights with the county clock. The sign marks a future site. No new entrance or track is open.

Both meshes share the surveyed grade origin. The sign uses an emissive material without a local light or additional camera. The post and footing use the county obstacle channels. Neither the blade nor its support blocks the ground below. The components stay resident with an 850 m draw limit. Three generated conifers obscure the approach at Shelter stations 530–480 m. With H8 active, the woodland builder skips those stems before registering visuals or collision. If the required private packages are missing, the ride continues with the original trees and no sign or obstacles.

For an isolated comparison, append `-NoHalfMoonBlade` to the circuit arguments to remove only the blade and brace, or `-NoHalfMoon` to disable the entire pilot. Keep the owner shortcut and profile unchanged. Repeat the route 11 pacing method below with `-ExpansionPace=-163:531+163:303` to compare both approaches. Test day and dusk separately from timing.

For a parked route 11 survey with private packages installed, use `-CountyTest -ExpansionStops=-163:710+-163:490+-163:450+163:355 -HalfMoonChecks`. The first stop must load the H8 contact page. The check reads the actual grade and verifies the registered assemblies, material, transform and visual collision settings. It sweeps the full motorcycle shape across the base along four axes, once through the centre and once 1.5 m to either side. Expect four blocked and eight clear with either blade setting. With the entire pilot disabled, expect twelve clear. These are collision queries. They do not simulate a powered crash or the response to it.

## District and crossings

The signed First-Loop route from N025 back to N025 has 19 legs and 41.365278 km of surveyed centreline, including the shared driveway twice. **27.475563 km** of that route opens beyond the prior stops. District length grew from 28.107177 to 56.324391 km including short branches. Length to visible barriers grew from 28.044219 to 56.243447 km. The difference includes the newly visible side approaches.

The circuit preset starts from the fitted source. It replaces clipped 79 and 4 and includes 163, 28, 27, 78 and 26. No second smoothing of the 4.20 m gravel bed. The wider 155 section continues through the northern stub. At N007 the original widening left a 105 mm grade error on the skewed Highway 60 arm. Resampling the approach grade reduced it to 2.6 mm. The barrier list is 29, 65, 70, 75, 77, 156, 164, 170 and 172. Existing access holds, Old Stokes ends and one-way Marquee remain.

| Site | Parent station (m) | Verified section and minimum clearance |
| --- | ---: | --- |
| W20 | 79 at 396.1 | Box drain, 1.314 m road cover |
| W19 | 79 at 8626.0 | Arch, 0.781 m road cover |
| W18 | 78 at 1983.1 | 11.06 m girder deck, 1.943 m above water to soffit |
| W02 | 4 at 696.7 | 18.16 m girder deck, 2.049 m above water to soffit |
| W03 | 4 at 2648.8 | Lower box under widened crossfall, 0.723 m road cover |

Clearances use the dense offline surface samples, rounded. W02 carries 14.2 m of pavement, two 1.55 m sealed shoulders and two 0.43 m edges. W18 retains the local Highway 60 section. W03 carries both transformed banks through the width change. The game separately checked all eight sites including W14, W04 and W15. The largest step sampled on either new deck was 1.293 mm per 5 cm. Bridge checks covered dry recovery, collisions, joints, both approaches and under-deck separation. The runtime suite passed 126,955 checks. The survey gate rejected 40 bad cases including displaced stations.

## Integration

* Rebuilt the Yard and Landing mesh skin, 202 contact pages, church lot, driveways, signs, power and Ranch fit together. Only the temporary placement index uses 8 m cells to stay within the four-million-cell limit. Contact leaves retain the 6 m lookup. No reduction to the forest or changes to the motorcycle.
* The nine downstream suites checked highway widths, 6,015 church contact faces, 44 stalls, 435,621 drape samples (0.232 mm maximum rounded up), controls, signs, driveways, properties, power and house fit. The game reported 76 panels, 20 stops, one yield, 54 homes, 35 service sites, 445 built poles and 49 drops. No new feeder or housing program on the ridge.
* Retained the [Expansion 02](EXPANSION_02.md) vegetation set (04, 09, 41, 42, 56, 58, 59, 71–74). Inventory passes 01–04 reported one unrecognized register and five unnumbered folders. No new content selected, imported or cleared. In game, Vegetation 06 logged 384,147 conversions and zero fallback. The aggregate, field and strip materials bound at runtime. The three existing FC-HO homes 002 r01, 005 r01 and 007 r03 loaded with zero fallback on both rides. Placement counts do not prove individual asset visibility. No Blender work.
* The repository MCP probe inspected the unchanged lane aggregate in idle FlintBend after tool registration completed. It returned eight samplers and 770 pixel shader instructions. This establishes the material input only. The gameplay checks used the generated runtime world.

## Connected rides and corrections

The first virtual rider ran onto the earth margin at the 99° Saddle Gap to Shelter turn. Its planned path came within 0.17 m of the gravel edge. Matching the approach tangents through the shared gravel gives about 1.19 m there. This change affects the development test rider only.

A 40-update stress run then stopped at 38.886 km when page 1806 had yet to load. Sampled resident process memory had fallen from 10,496 MB to 375 MB in one sampling interval while private allocation remained near 12,881 MB. The cause of this drop is unknown. The contact guard worked. On the new district only, request contact within 290 m instead of 170 m, with release beyond 355 m. Keep the same concurrent read limit, validation, safety guard, pending recovery and last safe pose. The standard forward run loaded 1806 in 58 ms with 282.9 m remaining. Both the batching and memory conditions changed. The result does not isolate the effect of prefetch or reproduce the extreme trim.

| Cold process, powered ride | Legs | Tire travel | Longest contact load | Minimum margin on publication | Peak process MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| 21 via Mill Creek | 19 | 41,321.008 m | 208 ms | 271.31 m | 11,691 |
| 22 via 155 | 19 | 41,307.573 m | 484 ms | 272.07 m | 11,684 |

Each completed run used the standard 20 simulation updates per rendered frame. The first and last stations are 22 m inside Workshop Drive. Lane offsets and turn radii also affect tire distance. The route auditor checked signed legs, contact sweeps and crossing coverage against First-Loop. Both runs completed without contact holds, unsupported wheels, resets, detected crashes or lost simulation steps. Each logged 71 page publications and 71 releases to zero bytes while moving. The forward run used Build 3. Build 4 changed only the cold-page test fixtures for routes 16 and 19 before the reverse run. No change to the two circuit paths or game runtime. Existing plans including route 20 were checked offline. The previous Ranch 01 B cold-start cockpit check passed with the initial circuit build. No full rerun of the legacy route or fault matrix.

## Frame delivery

RTX 3070, 1920 × 1080, Ultra capped at 60, day at noon, two mirrors, real time. Each 165 m section starts with parked setup. Cold here means the first five moving-test seconds after that setup. A full cold process pays a separate district build and cockpit warmup. FPS, p99, worst and intervals over 33.3 ms below exclude those first five seconds. Lost steps include them. Values are independent of the accelerated travel tests.

The first pass launched with two Blender processes present. Warm FPS on descent, bridge and return was 29.59 / 41.11 / 36.62. P99 was 55.88 / 37.97 / 46.28 ms, with 261 / 44 / 126 intervals over 33.3 ms. One lost step on Landing. GPU utilization still varied from 4 to 96 percent immediately after game exit. The initial working set poll was stale, so use the game process peak (11,686 MiB) and the separate board sampler (up to 6,222 MiB during measured windows). This run cannot assign cause to Blender.

When the GPU settled to 5 percent and no Blender process was observed at launch, the same three runs improved to 50.30 / 56.63 / 57.71 FPS. They still missed 60. Render thread medians were 20.27 / 14.59 / 16.34 ms against game 4.84 / 4.34 / 4.23 ms. Cost was elevated before and after the descent page boundary. Investigate rendering before tuning the contact loader again.

The separate mirror readback after R05 and at Cove Fork saw 755 and 606 distinct changes on **each** pane, respectively. That is 29.87 and 30.01 Hz with no disagreements against submissions. Both glass meshes remained bound. Readback costs are excluded from timing.

The final change batches 6,648 plain distant ground patches into 502 groups, retaining all 356,820 triangles, full material attributes and existing UV phases. Road, channel, adjacent and cut sections stay separate. The game reported 2,845 total surface components instead of 8,991, with 1,080 corridor components in both. Median draw calls on the pass fell from 2,822 to 2,266. The three warmed intervals together had three frames above 33.3 ms, down from eight. **60 FPS remains open**, especially in the forest. The observed component savings did not recover the gap there. These are single-run comparisons.

| Final sample | First 5 s worst ms | Warm FPS | p99 ms | Worst ms | Over 33.3 ms | Lost steps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Saddle Gap descent into R07 | 28.10 | 50.25 | 31.08 | 35.94 | 3 | 0 |
| W18 westbound | 22.97 | 56.95 | 25.64 | 29.15 | 0 | 0 |
| Landing toward home | 22.58 | 58.96 | 22.96 | 29.87 | 0 | 0 |

No Blender process was observed at launch of either follow-up timing run. Final peak process memory was 11,894 MiB, with up to 3,907 MiB device use sampled during the three sections (whole board). The scene itself built in 48 s before the ride. No additional perf matrix or quality cuts. The next useful investigation is to separate render-thread visibility work, tree shadow costs and rear-view submissions on the descent.

The full powered laps, mirror motion readback and crossing suite predate the distant-terrain batching. The final build was checked separately with the three moving samples and parked rider views. The full circuit has not been timed in real time.

## Reproducing the checks

Build MotorcycleSimulatorEditor Win64 Development with UE 5.9 and the project file as in the README. Existing warnings about the nonpreferred compiler and the Fab ToolsetRegistry dependency remain. The launch is local and requires the original private district, reviewed Ranch intake and rider profile.

Run the GIS commands from the checkout with the established QGIS Python environment. Use a fresh subfolder for each rebuild. Never aim the baker at the playable directory.

```text
python -B Tools/MapC/expansion02.py Saved/Expansion03/Trial/Raw --district circuit
python -B Tools/MapC/expansion03_living.py --root Saved/Expansion03/Trial
python -B Tools/MapC/test_circuit_crossings.py Saved/Expansion03/Trial/Profile/Yard
python -B Tools/MapC/ride_expansion.py Saved/SaddleGap01/Overnight01/Brief/First-Loop --yard Saved/Expansion03/Trial/Profile/Yard
```

The private launcher is derived from Ranch 01 B. It redirects RoadSkin, SaddleGap, LivingData and LivingPower to matching rebuilt outputs, adds `-Expansion03` and removes the Ranch remote spawn. Keep `-Expansion02 -Roads01 -LivingCounty01 -Lighting02 -LivingCounty011 -LivingCounty012 -Ranch01` and the existing graphics stack. The Ranch fit manifest follows the circuit profile.

Use the guarded runner and isolated test profiles for single-game checks. Add `-SaddleLayer=4 -MapCLand -MapCRegion -SaddleCheck -MapCDrive` in the development test configuration. Choose `-MapCRoute=21` outbound or 22 reverse. Append `--logs` and paths to the two test logs to the route audit. Route 20 still doubles back on 72. The cold-page diagnostics (16, 19 and fault injection) on this district require `-SaddleStart=160` because the apron itself now warms page 2005. Keep that override away from the home ride.

For each paced run use route 11 with `-VergeSettle -PaceSingle -PaceMetrics -MapCReal -PaceClock -VergeLengthM=165`. Use `-ExpansionPace=79:6300+-78:2070+18:270` for timing. Use `-ExpansionPace=79:4500+-78:2070 -P2Delivery` separately to compare actual per-pane RGB checksums with submission frames. The automated runs use isolated profiles, no sound and offscreen rendering. They do not verify personal audio, controller bindings, real-time performance throughout the lap or how the route feels in human hands.

## Local handoff

The editor evidence check passed five declared milestones, one live and four offline or runtime. The first useful rider view was available around 21:48 local on 29 December. The first preview notice preceded the failed Shelter turn. The verified home-to-home ride was available at 22:16, reverse verification finished at 22:24 and the last game closed by 22:40. The first two powered checks failed as described above. The GPU samples include one controlled repeat and one test of the terrain change. The approved older profiles, rider settings, Blender work and incoming assets were left alone.

Integration storage closed under Expansion03SaddleGap. Twelve guarded runs charged 200,298,322 bytes and retained 200,298,322 bytes, with zero recovered, 293,872,078,848 bytes free, no unresolved outputs and no viewer errors. All 28 comparison stills remain protected for review. The refreshed editor thumbnail has an additional permanent record alongside the previous one. The 28 synthetic recording tests passed. The private working directory separately uses about 2.12 GB including the playable district, its pre-widening control and the diagnostic bake for the grade correction. The profile alone needs about 1.20 GB for geometry, dressing and independently validated contact pages. No release or publication.
