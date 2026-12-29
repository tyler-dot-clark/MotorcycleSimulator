# Living County 01 | Local comparison for Tyler

## Design decision check

- Parallel opt-in experiment at Roads 01 cc41459. Where we are and Phase 4 of the Flint County roadmap preserve 4.2, the original waterfront and apron. Apply Phase 3 access rules to the current footprint including the ridge and earlier farms. Preserve all eight holds, roadless land, identity, signs, sightlines and stopping points. No new public road, GIS edits, release, plugin change or phase advancement.
- Design philosophy, Give every road a reason to exist. Use a farm entrance and the back of its shed as two views of one return landmark. Leave gaps for long views.
- World Bible, Southwest river flats and Mill Creek First Baptist. Vary generations of homes without competing with the steeple. Keep the waterfront businesses distinct. No invented family names or surveyed boundaries.
- Architecture, Prior work and reuse. Reuse expansion02.py parish and ExpansionParish.inl for existing addresses, river_land.py and test_river_land.py for working access, BoathouseCrops.inl for rows and Roads 01 signs and lot tests for clearances. Fill the gap between selected homes and working access separately from locked contact pages. Use expansion02_test.py and powered checks for return, surface and paging evidence.
- After the first playable comparison Tyler narrowed the focus to Ridge3. Compare the unchanged Roads 01 profile with optional treatments, both directions, deterministic identities, connected private entrances or explicit holds, wheel and bridge support, 60 FPS Ultra and independent 30 Hz mirrors. A passing ride enables Tyler's review only.

## Inspection scope

Live MCP targets before decisions are /Game/ArtLab/Materials01/M_FieldDistance, /Game/ArtLab/Materials01/M_Strip, /Game/ArtLab/Batch01/Materials/M_Bale, /Game/ArtLab/Batch01/Meshes/SM_Bale and /Game/ArtLab/Batch01/Meshes/SM_Oak. Recheck changed bindings. GIS, buildings, access, vegetation, crops, streaming, views, performance and mirror delivery use separate generator and game evidence.

## Rebuild and rollback

Local branch `codex/living-county-01`, base `cc41459`. Use the existing QGIS Python environment with the private world, Roads 01 Ridge3 district and working land inputs installed. From the project root, choose fresh private output directories. Substitute real directory names in these commands.

```text
python -B Tools/MapC/living_addresses.py PROFILE DRIVES
python -B Tools/MapC/test_living_drives.py PROFILE DRIVES --locality
python -B Tools/MapC/living_county.py PROFILE DRIVES OUTPUT
python -B Tools/MapC/test_living_county.py PROFILE OUTPUT
```

PROFILE is the original directory containing Landing.bin and Yard. The address stage reads parish and settlement records and rejects unserved sites. The second generator reads the private world, holdings, water, vegetation and access. It emits County.txt, Drive.bin, Parts.bin, Rows.bin, Cover.bin and a Coverage.json audit. The manifest binds the four layers to the surface, parish and Roads 01 definitions. Rebuild them together. The rider must use the matching original road skin, Yard, visual packages and Roads 01 flags. Add `-LivingCounty01 -LivingData="OUTPUT"` in the Development editor game. Omit both to roll back. No manual placement, canonical data write or route change is needed. Missing visual dependencies can change the appearance even when the sidecars validate.

Optional private `--overrides FILE` on living_county.py accepts JSON keyed by exact site IDs, e.g. `{"F1153":{"omit":[9]}}`. Omit an incidental tank (5), garden (7), bale (8), gate (9), service (10) or parcel belt (11). Recheck access and regenerate the atlas after overrides. The extra background screens follow road geometry and are separate from parcel overrides. There is no general per-district runtime switch. Tyler deferred Marquee Lane and the drive-in. The earlier Core pilot no longer receives matching bakes or testing.

## What the rider sees

- 37 segments totalling 28.107 km in the Ridge3 road table. Entrance-first siting preserves the original six Farm Lane plots, Canoe Landing, training yard, church parking, crossings, closures and the eight protected holdings. The separate Hymnal ride is outside this experiment.
- 29 existing parish locations and 25 additional addresses. The 54 homes have gravel access and mailboxes. The treatment includes 17 barns, 6 shops, 6 garages, 14 bins, 18 tanks, 12 gardens, 65 bales, 33 gates and 35 service placements. Pole barns have open trusses, a sheltered side and a clear equipment aisle. Some interiors still look empty.
- Of 82 nearby plot candidates, 59 have working access and 1,908,960 m² of treated land. These comprise 20 corn, 16 cut hay, 12 soybean, 5 melon, 4 grazing and 2 wheat/stubble plots. F1097 preserves existing work. 22 plots lack an eligible entrance and receive no new crop. Original cotton and corn remain. No claim of 22 new reachable farms or surveyed property rights.
- Live game logs report 122,440 groups, 244,880 generated core and detail instances, zero skipped. The field-back experiment progressed from 582 shelter trees to 8,155 and then 16,530. The last pass uses broken stands behind open gaps and excludes sensitive sites. 109,275 V06 conversions, no fallback. Highway 155 still has long exposed views and the stubble pattern reads as repeated rows from above.
- The #10 SM_Bale with M_Bale is instanced. Buildings, crops and service details use original construction and existing finishes. No new external packages were imported. The private asset notes cover the house pack, garages, tank, trailer and harrow, including incomplete dependencies and holds. Reference checks do not confer clearance.
- At FC-0074 near 326 m the pale edge is a flush curb on an unmarked local street. Private gravel crosses the curb, never the lane. The final pass reuses M_LaneAggregate, looking up the exposed perimeter once and sampling broad triangle interiors to avoid transverse wear bands. A 2–7 mm visual lift preserves support, although a hairline joint remains at low angles. The first receiver was too uniform and a trial intersecting the turf produced jagged edges. No change to the contact data.

## Verification by revision

- Editor Development Win64, UE 5.9. Build 6 compiled the first refined variant. Build 10 compiled and linked the driveway correction in four actions at `fe48be7`. Existing Fab dependency and nonpreferred compiler warnings remained. The earlier woodland count failure was detected in game logs and corrected before review. Do not rely on the test exit alone.
- Existing access test and final sidecar audit passed. 113 served sites, 7,107 sampled gravel contacts and 38,532 clipped triangles. Independent atlas check of 9,733 path samples found no unmatched entrances. Home drives total 1,962.38 m. Peak local grade 17.413%, 5 m grade 12.794%, crossfall 9.087%, minimum radius 6.56 m. These are simulation checks. The audit does not demonstrate turning a truck into every field or riding each entrance by hand.
- `fb87bf0` with final shelter trees before gravel shader work completed accelerated routes 12/13 (Old Mill 8.457/8.450 km), 14 (First Saturday 16.686), 15 (Old Post 16.770), 17 (alternate 17.501), 18 (existing Marquee loop 17.968) and 20 (Ridge 27.870, 22 legs, 414,066 checks). The route 20 ground-cover job queue counted late work at accelerated speed. No claim of flawless visual residency during jumps. Physics, drives, roads and contact data are unchanged by the later finish.
- Deliberate bad page 2005 was refused, support held and the retry published generation 1 in 366 ms, releasing the hold. The private wrapper flagged the expected error. Game exit 0, 495 checks passed. The subsequent 10-lap release test on the first gravel revision passed 10,320 checks. Process memory increased 43.6 MiB between laps 1 and 10. This short sample cannot rule out long-session growth.

- Final `fe48be7` bridge, recovery and church maneuver rerun passed 44,123 checks, including 44 spaces and 1,256 parking samples with maximum error 0.000009 m. The two low-speed maneuvers stopped. The accelerated seven-route set was not repeated for a material-only change.
- Live editor, repository MCP client, idle FlintBend. Five initial inspections and six final inspections (added M_LaneAggregate). TestEditorHandoff passed 12 pre and 13 post entries including the offline milestones. SM_Bale reports 4,953 triangles at LOD0 and one LOD, SM_Oak 338,849 and five. M_FieldDistance uses 12 samplers. The high sample count favored reuse. The private drive receiver binds the existing eight-sampler M_LaneAggregate on 100 noncolliding tiles. Runtime reported 38,532 source triangles, 786 road-edge segments and zero bad placements. Editor inspection cannot establish generated placement.
- The local review has 54 positions or comparisons, including 18 matched day and 18 angled golden hour pairs, low/high beams, overhead checks and two samples per parked station. Parked clocks read the same 18.010, so those pairs alone do not test a changing sun. Motion pairs match 306 timestamps and stations. The local link audit checked 715 targets and script syntax. A separate atlas distinguishes held plots from connected access. Both Ridge shortcut targets and profile selections were checked. Each starts with a private settings and recording seed. Test runs used isolated muted profiles. Controller feel, listening, live head turns while braking and complete visual stability through every turn need Tyler's ride.

## Timing and delivery

RTX 3070, 1920 × 1080 Ultra, mirrors enabled, VSync off for measurement. No RimWorld or competing ride seen at the initial process check. GPU utilization was 15% before launch. Separate real-time route 11 runs used `-MapCReal -PaceMetrics -PaceClock -ExpansionPace`, without capture. The 60 cap ran separately from the uncapped test. Alternate control and candidate order across three sets at both ridge stations and the busiest Mill Creek frontage. Other sites have one pair per limit. The local Timing page gives each observation, cold first five seconds, worst rolling second, worst station, threshold counts, thread, GPU, memory and full 120 Hz ledger. No single 60 FPS claim applies to the whole route.

| Road and start in metres | Lowest capped mean | Lowest uncapped mean | Worst uncapped p99 ms | Largest warmed frame ms, either limit |
| --- | ---: | ---: | ---: | ---: |
| Ridge 3812 | 59.83 | 60.33 | 21.20 | 22.09 |
| Ridge 3896 | 59.29 | 59.52 | 21.77 | 22.40 |
| Mill Creek 190 | 59.99 | 89.55 | 17.11 | 19.07 |
| Highway 155 at 400 | 60.00 | 88.23 | 16.74 | 18.18 |
| Farm Lane 440 | 59.99 | 77.63 | 15.95 | 16.59 |
| Canoe Approach 90 | 59.99 | 76.81 | 16.20 | 17.03 |
| Church Lane 177 | 60.00 | 91.58 | 16.34 | 22.93 |
| Old Landing 1766 | 59.99 | 82.90 | 17.09 | 20.36 |

The ridge misses headroom on both versions. The control reached 59.50 capped and 59.57 uncapped at its slowest and 58 in its worst rolling second. Living reached 57 in the worst ridge second. Peak leg-average render and GPU times at 3896 were 17.78 and 17.50 ms. Only Church Lane met all warmed uncapped criteria including p95 at most 15 ms. Keep these limitations visible. No reduction to vegetation, graphics or mirror cadence was made.

Continuous Mill Creek from 55 m, 888.49 m traveled in 122.806 s, 59.95 warmed FPS, worst second 55, p99 17.67 ms and peak 27.23 ms at 628.76 m. Cold arrival hit 82.14 ms at 63.04 m, 4.50 s in. The floor queue's late counter reached 61 during startup, stopped increasing within the first second of the drive and finished with zero pending. The cause of the cold hitch remains open. Profile that first arrival and ridge render cost before expanding this treatment. No warmed interval above 33.3 ms or lost steps in the 66 measured legs including diagnostics. Full requested and executed steps matched at 128,674.

Separate moving delivery at noon, advancing dusk and night returned 2,542 matching requests and changes on each pane across nine warm windows. Both panes bound together, no skipped frames or disagreement. Mill Creek 29.93–30.03 Hz, Farm Lane 29.99 Hz and ridge 29.99–30.04 Hz. Worst observed request age 50.96 ms and longest change gap 55.46 ms on each pane on the ridge. Readback itself lowered the dusk ridge sample to 57.93 FPS. Do not mix it into capture-free results.

Storage LivingCounty01 closed after 71 managed runs. Generated and retained 2,551,732,844 bytes, recovered 0, free 335,678,132,224. No incomplete outputs, unresolved recordings or viewer failures. Keep the comparisons and diagnostic evidence through review. The uncertain project thumbnail is pinned. Tyler reviews this local experiment. No packaging or publication.
