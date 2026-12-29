# Hidden Basin Â· Expansion 02

Local review by Tyler. This is a parallel Development Editor experiment off `e3d7437`. It leaves the official neighborhood sequence, packaged ride, Graphics 01 and [Expansion 01](EXPANSION_01.md) selectable independently.

## Ride

Use the private A, B and C shortcuts under `Saved/Expansion02/Play`. A uses the accepted Graphics 01 Ultra control. B adds `-Expansion02`, points both the Yard and Landing skin at the same district, and starts the manual MT-07 at Motor Works. C uses the same flags and the longer ridge data. All three use separate user directories. The shortcuts use the current development DLL. Close any game first. For immediate rollback, use A. Do not exchange individual surface files, saved profiles or audio banks.

Turn left off Workshop Drive onto Landing Road and left again onto Old Landing Road. Pass Blue Heron Lane. The open-rail bridge leads to a choice. Turn left onto Highway 155 for the short return, or continue onto Mill Creek Road. Take the right onto Church Lane and look for the white steeple. Continue via Old Post Road, then turn right onto 155. Alternatively take Porch Row back to Mill Creek Road, turn left and then right onto 155. After the solid parapet bridge, turn left onto Landing Road and left onto Workshop Drive. In B the continuing road ends at the marker. In C staying on Mill Creek past the church turn instead leads toward the ridge. Turn back before the barrier. F3 exposes the trial road inset.

The [world decision check](WORLD_DIRECTION.md) favors an uninterrupted ride and a second recognizable return. The church pull-in, homes and the different bridge silhouettes identify places on the way back. The owner-authorized scope stops at investigated connections. Both Old Stokes ends, all eight working-land holds, TR-07 and the distinct Hymnal variant retain their prior status. A preview does not confer public access or advance the roadmap.

## Reproduce

Start with the private Groundwork, First-Loop and Working Land trees and the approved Expansion 01 Ready bake and Atlas. Keep both owner drafts and all licensed assets private. Begin a managed assignment first. Use the project QGIS Python interpreter for the two GIS steps. The names below assume an unused output and the defaults in the scripts.

```text
python-qgis-ltr.bat -B Tools/MapC/expansion02.py Saved/Expansion02/New --district post
python -B Tools/MapC/expansion_pages.py Saved/Expansion02/New/Yard --district
python-qgis-ltr.bat -B Tools/MapC/expansion02_test.py Saved/Expansion02/New/Yard
python -B Tools/MapC/test_expansion_pages.py
python -B Tools/MapC/ride_expansion.py Saved/SaddleGap01/Overnight01/Brief/First-Loop --yard Saved/Expansion02/New/Yard --route 12 13 14 15 16 17 18 19
```

For C use a separate destination, change the district to `ridge` and include route 20. The presets are `creek`, `saturday`, `post` and `ridge`. The first includes the creek circuit. The others add the church neighborhood, western return and ridge approach in turn. Use `--roads` only with reviewed, connected source IDs. Unsolved crossings and conflicts abort the bake. Qualify each added arm separately. The gate is not a countywide permissions engine. To repair an earlier untrimmed district in a new folder, use `--refresh-banks Saved/Expansion02/Ridge` instead of the district argument. Rebuild contact pages afterward. The refresh verifies the source hashes, removes only soil fully covered by the roadway, remaps affected tables and compares the station output.

For the optional night gravel correction, start with [staged Materials 01 inputs](MATERIALS_01.md). Use the [County Art](COUNTY_ART.md) rendering commandlet for `Tools/CreateCountyArt.py` with `-Materials01Only -Roadside01 -ExpansionAggregate`. Only the local M_LaneAggregate package is written. In Expansion 02, verify the selected path in the Materials01 log. The fallback is M_Lane. Close-up stone relief is retained. The blend attenuates the tangent normal perturbation on loose surfaces at grazing angles, leaving the sealed center and lighting alone.

Build MotorcycleSimulatorEditor Win64 Development as described in the [README](../README.md). Use existing private asset preparation. Pair the selected directory's `Landing.bin` and `Yard`. Verify `ExpansionInputs.txt`, the source digests in `Surface.json`, the runtime mapping and contact page checksums. Check all launch flags including `-ManualRide`, `-Graphics01 -GraphicsPreset=2`, `-Performance02`, the existing vegetation and lighting flags and full-resolution TAA. A single binary or map name cannot identify the ride.

## Ownership and limits

- The generator reads east/north/up metres and exports east/south/up. It retains the original road IDs and stations through the split of Boathouse Lane. Runtime 201 and 202 are local slots. Dairy Road and Creamery Ridge Road are separate source identities. The route checker resolves direction and allowed turns including Marquee Lane's one-way restriction. A wrong-way rider is not physically blocked by an invisible wall.
- The generated road triangles remain the riding surface. [Bridge code](../Source/MotorcycleSimulator/ExpansionBridge.cpp) and the culvert importer accept only the validated sites. Deck, channel, structure, guards and water have different roles. The bike can pass beneath a deck without switching to the upper surface. Recheck crossfall, world collision and recovery whenever changing geometry.
- [Contact paging](../Source/MotorcycleSimulator/ExpansionPage.inl) reads bounded leaves on workers. Pin current and last safe support, look ahead using velocity and keep neighbors available in every direction. The minimum 170 m request distance, 235 m retirement band and velocity guard separate loading, removal and refusal. Errors withhold activation. Late obsolete completions are discarded. Recovery and contact must keep using the same active generation.
- The home cells, district geometry, render surfaces, skyline, collision stems, shared meshes and material resources remain global. The generation and placement pass still pays a startup cost. [Woodland paging](../Source/MotorcycleSimulator/ExpansionFloor.inl) compresses the generated transform source once, retains the backing in RAM and releases distant expanded arrays after instance retirement. The V06 queue owns active instances. Accents reload from district seeds. The distant supports are grouped spatially so a near/far switch does not dirty the entire trunk buffer. Shared asset and render resources are not proven to unload per cell.
- The private atlas uses [district_review.py](../Tools/MapC/district_review.py) with `--yard`, `--out` and `--manifest`. Give it arrays of successful matching run pointers in `powered` and `timing`, an empty `personal` array until owner review, and local `open_crossings`. Approaches count once up to their barriers. Sampled coverage merges station intervals in either direction and omits junctions. Whole journeys include turns. Timing coverage means sampled, not a promise of 60 FPS.

## Checks

Under the [managed workflow](DEVELOPMENT_WORKFLOW.md) use one game at a time, isolated test settings, `-CountyTest -SaddleCheck -MapCDrive` and a matching input profile. Keep measured runs free of screenshots, mirror diagnostics and other workloads.

| Probe | Question |
| --- | --- |
| `-ExpansionBridgeChecks` | Does rendered geometry agree with tire and Chaos queries, including the bed, guards, both joints, impacts, crash restores and W15 cover? |
| `-MapCRoute=12 -ExpansionRepeat`, 13, 14 | Old Mill two continuous home laps with a reset between laps, reverse route, original First Saturday including the Canoe Landing turn |
| 15, 17, 18, 20 | Old Post, alternate neighborhood turn, one-way Marquee return, climb and return via Old Post |
| 16, 19 with delay on 19 only | Ten powered release cycles, reversal while loading with `-ExpansionDelayMs=2000` |
| `-ExpansionFault -ExpansionDamage -ExpansionDelayMs=300` | Reject one corrupted read in memory, preserve home contact and retry from intact data |
| `-MapCRoute=11 -MapCReal -PaceMetrics -PaceClock -ExpansionPace=22:90+68:350` | Separate 82 m probes after parked warm-up. Run once capped and once uncapped, then repeat separately with `-P2Delivery`. |
| `-ExpansionStops=68:120+22:115` | Parked visual comparison only. Use legal recovery stations away from junctions. Add `-ExpansionNavView` for the development map. |

## Evidence for Tyler

The main B comparison uses `Post3` with 35 runtime roads, 1,325,933 vertices and 2,650,921 faces. C keeps the larger `Ridge3` bake separate. Its Landing skin, 1,637,887 surface vertices and 3,274,463 triangles are paired with the 37 runtime roads. The private review links the coverage atlas, the source and assignment inventory, native rider views and per-pass timings. In the atlas, use the source key *and* the local station range. The sum of all road lengths includes overlaps with the two itineraries.

| District | Generated km | Reachable km up to closures | Complete segments km |
| --- | ---: | ---: | ---: |
| Graphics 01 A | 3.982 | 3.955 | 3.412 |
| Expansion 01 | 5.461 | 5.425 | 4.702 |
| B · Hidden Basin | 22.911 | 22.848 | 21.582 |
| C · Ridge Trial | 28.107 | 28.044 | 26.778 |

- The gains over Expansion 01 are 17.423 km in B and 22.619 km in C. Seven short branches have physical end markers. The 41 km Saddle Gap circuit is still blocked. The next proposed connection is FC-0079 past W20 and W19, dependent on measured headroom and separate crossing approval and tests. FC-0078 needs W18. The long highway return needs W02 and W03.
- The page regression suite passed eight checks. In a disposable derived strip the station on FC-0005 moved 3.0493 m across the boundary, affecting planting pages 19_06 and 20_06. The restore returned to the original value with zero recorded position error. The distant 1,315,785 vertices on B and 1,627,739 on C retained their digests. See private `Post3Boundary.json` and `Ridge3Boundary.json`. This checks the local derived data, not an edit to the master GIS.
- `CheckCore` passed 38,361 checks on B. In the original ridge run `FinalAudit` passed 39,926 checks. W14 spans 23 m with 2.061 m of measured clearance and W04 spans 30 m with 2.030 m. Peak joint changes across 5 cm samples stayed below 1 mm. Both structures received diagonal, side, height, crash and recovery checks. Twelve redundant soil faces under the roads were removed before this test. W15 had 198 probes and a minimum 0.697 m of cover under the lane.
- On the ridge bake, `ColdWarm` completed two separate 8.459 km creek loops. `Westbound` covered 8.451 km in reverse. `Saturday` completed 21 legs covering 16.688 km on the original itinerary. `LongWay` ran 27.877 km continuously via the ridge and Old Post, with 42 activations, 15 returning generations and no support holds. `Marquee` completed 17.970 km. These are powered automation runs with accelerated simulation. They establish traversal, not frame pacing or personal controller approval.
- `Cycles` released contact ten times, with nine reconstructions after the first visit. The measured first-to-tenth process increase was about 14 MiB. `ReverseDelay` tested a two-second delay on reversal. `FaultRepair` passed 499 checks with a deliberately damaged read and retry. A first fast creek trial that departed the course was excluded. An unsafe parked photo request at Church Lane 268 m was rejected. The new photo uses 261 m.
- The asset check covered procurement passes 01–04. The private inventory associates runtime observations with #04 red oak, #09 weeds, #41 and #42 grasses, #56 oak, #72 pine, #73 and #74 secondary tree forms, and #58, #59 and #71 woodland accents. The game reported 42,924 V06 conversions on B and 92,785 on the ridge with zero fallback trees, plus the Materials 01 lane, field-distance and parking materials. Package and log evidence alone cannot establish visibility of every individual plant. The church uses procedural details. Existing holds and credits remain in the private inventory.
- No registered Unreal MCP client or matching idle local editor was available. The context check returned no editor object. The original oak, verge and ground inspections were recorded as open in `CoreEditor.json` and `Editor.json`. The game generates the crossings and district at runtime. Separate offline and game checks cannot close those three live inspections. The handoff checker now requires the target list independently and rejects a GIS result offered for a required tree.

### Responses to ride feedback

The Sunday gravel lot follows the three surveyed parking points and the side of the sanctuary inside the church green. The apron grows from about 653 to 3,259 square metres. Its entrance is 7.3 m wide. The generation check requires over 2,100 finite 1 m grid samples inside the rim, with 2,870 measured on B. The road-owned parking tag now participates in the existing two-sided turf margin. This removes the sawtooth outline without changing the support faces. Use `-ExpansionLook=81 -ExpansionStops=24:239+24:253` on the parked photo rig. The approach and turning probes saw a peak step of 24.54 mm. The station CSV hashes match before and after on each district. The regenerated terrain, vegetation exclusions and surface files are versioned together.

At 22:00, residual gravel relief was turning much of the headlight response away from the rider. A controlled shader change recovered both bridge shoulders and Blue Heron Lane without changing exposure, lamp aim, intensity, collision or traction. Compare `DarkCore` with `LooseBridge` and `GravelNight` with `LooseRoad`. Mean displayed luma in 8-bit code values, on identical 1920 x 1080 rectangles, is an image diagnostic only.

| Patch (x, y, width, height) | Low before / after | High before / after |
| --- | ---: | ---: |
| 155 shoulder (1078,365,17,8) | 1.94 / 41.18 | 1.75 / 84.63 |
| 155 center (940,365,40,8) | 18.05 / 17.87 | 85.08 / 84.29 |
| Blue Heron (934,354,48,16) | 3.42 / 45.26 | 3.60 / 172.21 |

### Development build and regression scope

Build 17 succeeded with four actions in UE 5.9 Win64 Development Editor. The local DLL hash starts with `1302B5AF1E0C525C`. Visual Studio 14.52 produced a non-preferred compiler warning. The local M_LaneAggregate package starts with `485B5249088E3AD4`. The station hashes start with `5602C5B8AA4480E0` on B and `7E3B77DD7806564C` on C. B uses Post3 and C uses Ridge3. The previous two district bakes remain separate.

The first Post3 audit failed when its artificial jump from W14 to W04 dropped the previous recovery cell 2105. It reloaded on frame 51, one frame after the assertion. The test now pins the real prior safe position until the pawn updates it. The five-frame check, position tolerances and game recovery logic are unchanged.

Build 17 passed `SundayCheck` (38,361 checks) and `ClimbCheck` (39,926). Both bridge audits sampled 36,456 wheel positions in total per build. The maximum joint step was 0.986 mm and W15 minimum cover on C was 0.6973 m. The two banks and the wet recovery all passed on both bridges. B and C preflight verified isolated profiles, audio hashes, manual launch flags and district paths. Runtime automation was silent and offscreen. No human control test, physical validation, listening approval or packaging is claimed.

### Frame time and mirror delivery

The test question was whether the settled B and its larger lot retain 60 Hz and both 30 Hz panes at the shared approaches, crossings and new district. Separate capture-free runs took about nine minutes. All use 1920 x 1080, 100% TAA, Ultra, rear quality 2 at 30 Hz, grass 3, cycling from 18:00. Measurements use the warmed interval following five seconds of riding. Each range spans the individual stations, with the worst frame in the last column. Frame time is in milliseconds.

| Run | Sites | Average FPS | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: | ---: |
| A ControlOpen | 2 | 77.37-106.63 | 13.80-15.84 | 15.41-16.98 | 20.13 |
| B FirstPost, uncapped | 8 | 81.24-116.13 | 12.19-15.27 | 13.28-15.98 | 17.84 |
| B HomeRoads, capped | 11 | 59.98-60.00 | 16.89-17.08 | 17.10-17.65 | 20.70 |
| B PostGlass, separate readback | 6 | 59.99-60.00 | 16.90-17.03 | 17.16-17.53 | 18.43 |

- Zero warmed intervals above 33.3 ms, zero lost steps across 41,799 requested B steps including warm-up. The longest frame anywhere in HomeRoads was 22.51 ms on Church Lane before the window. No new late woodland counts during these measured legs. Capped intervals include limiter waiting. FirstPost game/render/GPU medians ranged 3.85-4.24 / 7.79-11.47 / 7.18-10.74 ms. Peak sampled process working set and total device use for that run were 6,191 and 3,255 MiB respectively. Device use is system-wide.
- Comparing A to B uncapped, Canoe Approach at 90 m went from 77.37 to 81.24 FPS, p99 16.98 to 15.98 ms. Old Landing at 45 m went from 106.63 to 99.82 FPS, p99 15.41 to 14.40 ms. One pair cannot establish a causal speedup. The A Canoe run missed the uncapped p99 target. In B the first and repeat at 350 m on Old Landing were 60.00 and 59.98 FPS capped. P99 was 17.14 and 17.24 ms. New areas were sampled after parked setup, separately from the cold connected rides.
- PostGlass verified 29.99-30.05 distinct images per second on each pane, zero disagreements, with logged head turns and braking. Stills show both mirrors. This does not rule out brief visual defects in motion or stationary shimmer.
- Earlier tests exposed a large trunk update stall and excessive shadow cost on the ridge. Spatial trunk groups prevent the whole district being rewritten. Static canopy shadow groups now use 448 m stands. A diagnostic that removed tree shadows improved ridge performance but was rejected. In the earlier Ridge2 TreeOrder test, passes at 3,812 and 3,896 m reached only 59.81 and 56.15 FPS. C remains an optional experiment. Its performance result predates the final parking and gravel changes. Do not extend that district without measuring the canopy and creek boundary again.

### Powered coverage on the revised layout

Build 17 B completed First Saturday (21 legs, 16.688 km), two 8.459 km Old Mill Creek loops with a reset between laps, the reverse creek loop (8.451 km), the western return (16.773 km), Marquee (17.970 km) and the ten-cycle test (14.837 km). These were separate accelerated rides. No contact holds or dropped steps were recorded on these routes. The two creek runs ended at 5,831 and 5,815 MiB of resident process memory. The Atlas counts tire station coverage once even when a return uses the same road.

- SundayCycles observed ten successive generations of cell 2005, each released to zero contact bytes. Nine returned after the initial load. The largest contact request took 86.08 ms asynchronously and publication took up to 0.025 ms. The run loaded 366 woodland pages, retired 346 and rebuilt 313. Expanded transforms peaked at 82.57 MiB. The longest observed woodland load was 732 ms. The ten nearest two-second memory readings to successive contact releases stayed within 5,786-5,830 MiB working set (first 5,830 and last 5,806 MiB rounded). Device readings were 2,692-2,735 MiB. This is short-run evidence only.
- The compressed backing store remains global. The preparation log recorded 335 pages / 518,660,714 compressed bytes on B and 426 / 635,159,028 on C. Compression alone took about 1.55 and 1.84 seconds. Shared geometry and device resources do not unload per leaf. GPU readings include the desktop. No per-page VRAM reclamation claim is made.
- During accelerated runs a render frame can span many physics steps. The floor detail queue recorded 3,085 late frames on SundayCycles. This is an accelerated visual limitation. The capped and uncapped primary pacing runs recorded no additional late frames between each settled start and finish. Confidence is limited to the measured sections and settings.
- The older Marquee run was marked interrupted when a storage status query could not see the elevated process. Its exit code, complete log and byte count were verified afterward. The ledger retained the conservative 96 MiB charge for that run. SundayMarquee independently repeated that journey.

### Final coverage and review

- B is the recommended candidate. The separate noon PostArms check measured Farm Lane and the other seven short branches at 60 FPS, no warmed frame above 19.15 ms and no dropped steps across 14,058 requests. In total, every B segment has a powered sample. The union covers 21.042 of 22.848 reachable km. Whole segments, every turn combination, private approaches and turnarounds have not all been ridden end to end. See `CoreMap/Roads.csv` for exact station ranges.
- C's final Summit run covered 27.877 km in 22 continuous legs and 414,066 checks. It crossed the culvert in both directions with no dropped steps or contact holds. It activated 42 contact pages, 15 on later generations. The longest request took 181 ms with publication under 0.008 ms. Peak expanded forest was 82.57 MiB with 545 releases and 167 reconstructions. Its final map records only this ride, 22.077 distinct km. It intentionally keeps 17 other road keys untested for that bake, including the short FC-0079 spur. The previous ridge study remains separately labeled.
- The private `Saved/Expansion02/Review.html` has 84 stills in 29 groups and links to both coverage maps, earlier C evidence, material bindings and per-run measurements. Earlier daylight and golden-hour pictures are labeled separately. The field-distance layer, lamp response and verge were inspected at rider height. The church still has a visible change of aggregate at the public shoulder. Houses are simple and the ridge cut needs more art direction. Check the junctions, canopy stability while moving, both mirror views and recognition on return during personal review.
- The live editor check was repeated after the last game. No eligible session was returned. The rendering commandlet created the separate material but did not satisfy the live inspection. These three checks were deferred until the live follow-up below. The storage record closed with 74 entries, 1,219,401,530 bytes charged, 1,126,568,736 observed retained, zero recovered, 256,745,725,952 free and no incomplete runs or viewer failures. Separate district generation folders total 3,481,384,623 bytes including comparisons. Original profiles and sources remain private.

### Live editor follow-up

The [repository MCP probe](DEVELOPMENT_WORKFLOW.md#live-editor-first) later read the shared assets on the idle FlintBend level for Expansion 02 at `67afb14`. The B (Post3) and C (Ridge3) handoffs each passed four live and three offline/runtime checks. The private `CoreEditorLive.json` and `EditorLive.json` records preserve the new results separately from the original blocked reports.

- The control oak returned five detail levels and 338,849 triangles at LOD0. Its bark and leaf slots use M_Bark and M_OakLeaf. Retain the mesh. The editor read does not establish placement counts.
- The #58 fern B returned three levels and 517 triangles at LOD0. Its atlas and billboard slots use M_58 and M_58_Billboard. Keep the M_Soft58 override from AccentMeshes.inl. The editor returned two samplers and four pixel texture samples for it. The SundayCheck and ClimbCheck game logs confirm that binding on SM_58_B instances.
- M_FieldDistance returned 12 samplers and 31 pixel texture samples. Both logs identify it as the active field material. Retain the field treatment. Shader counts alone cannot establish frame time.

The generated district and bridge still depend on the original GIS and in-game evidence. This follow-up changed no scenery and ran no new rides.
