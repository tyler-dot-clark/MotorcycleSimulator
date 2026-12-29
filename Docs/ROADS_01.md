# Roads 01 | Local review by Tyler

## Decision check before implementation

- Parallel Expansion 02 experiment at 0253d1d. The roadmap's Where we are and Phase 4 preserve the waterfront and training apron. Apply the ordinary road rules to existing districts only. No new public roads, phase changes, HUD, broad lighting work or handling changes.
- Design philosophy, Give every road a reason to exist. Identify the W14 decision before braking and guide the alternate Old Post return from the saddle.
- World Bible, Mill Creek First Baptist. Keep the steeple in sight and leave short, level access between parking and the historic sanctuary. Keep private drives distinct from signed public turns.
- Architecture, Prior work and reuse. B Post3 and C Ridge3 use expansion02.py, region.py, SaddleScene.inl and ExpansionParish.inl. Build on the GIS graph, road skin, sunday_lot and expansion02_test. CountyRoads paint is for a different map. Preserve stable parent stations, closures and access holds.
- Acceptance compares both existing controls to isolated candidates. Verify deterministic coverage, contact, bridges, return navigation, stall access, mirrors, capped and uncapped pacing. Tyler evaluates whether the trip works without F3 before adoption.
- Live reads before decisions on FlintBend for both profiles under /Game/ArtLab/Materials01/ (M_LaneAggregate, M_Strip, M_FieldDistance), /Game/ArtLab/Batch01/Meshes/SM_Oak and /Game/Study/Meshes/SM_58_B. Offline or runtime checks for graph, procedural signs, paint, lot, bridges, ride and pacing. No asset imports.

## Review ride

Use the private Roads 01 shortcuts under `Saved/Roads01/Play`. B selects Post3 and C selects Ridge3. Both run the development editor in game mode with the manual MT-07, local audio and Graphics 01 Ultra. Each creates its own profile on first use. Close the ride before switching. Roll back with the original [Expansion 02](EXPANSION_02.md) A, B or C shortcut. The original profiles and data are independent. No packaged build or content migration is needed.

Start at Motor Works, find Mill Creek First Baptist, park, then take a different route back without F3. Can you make the decision in time from the riding lane? Does a return in the other direction make sense? Tyler judges that independently of automation.

<details><summary>Route help</summary>

Turn left onto Landing Road and left again onto Old Landing. Beyond Blue Heron and the open rail bridge go straight for Mill Creek. Pass the first Porch Row turn. Look for First Baptist on the right. After parking, turn right onto Church Lane and stay straight for Old Post, then right onto 155. After the parapet bridge turn left onto Landing and then left onto Workshop Drive. An alternative from the church is Porch Row back to Mill Creek, left toward 155 and right onto 155. C adds the ridge ride straight past the church turn. Return before the barrier.

</details>

## Rebuild and reuse

Use the same private Roads.gpkg, First-Loop direction and movement tables, county survey and complete, paged district as [Expansion 02](EXPANSION_02.md#reproduce). Run from the root with QGIS Python. Use an unused destination for each generation.

```
python-qgis-ltr.bat -B Tools/MapC/roads01.py Saved/Expansion02/Post3 Saved/Roads01/NewB
python-qgis-ltr.bat -B Tools/MapC/roads01.py Saved/Expansion02/Ridge3 Saved/Roads01/NewC
python-qgis-ltr.bat -B Tools/MapC/test_roads01_lot.py Saved/Expansion02/Post3 Saved/Roads01/NewB
python-qgis-ltr.bat -B Tools/MapC/test_roads01_lot.py Saved/Expansion02/Ridge3 Saved/Roads01/NewC
python-qgis-ltr.bat -B Tools/MapC/test_roads01_paint.py Saved/Roads01/NewB/Yard Saved/Roads01/NewC/Yard
python-qgis-ltr.bat -B Tools/MapC/test_roads01_signs.py Saved/Roads01/NewB/Yard Saved/Roads01/NewC/Yard
python-qgis-ltr.bat -B Tools/MapC/test_roads01_controls.py Saved/Roads01/NewB Saved/Roads01/NewC
```

For a fresh district including the parish, append `--roads01 Saved/Roads01/NewProfile` to the existing `expansion_pages.py NewDistrict/Yard --district` command under QGIS Python. Do this once on new input. For already paged data use the standalone commands above. Inspect the profile's Coverage.csv, Roads01.json, Lot.svg and Lot.json. Use its own Yard and Landing.bin together with `-Expansion02 -Roads01`. The launcher uses Post3 or Ridge3 within Roads01. Test disposable bakes with separate selectors. Never substitute individual files. Runtime checks bind the sidecars to the district input list and validate CRCs.

- Road widths, management class, lane count, design speed, surface and shoulder come from the GIS road and the mapping to local segment and parent station. The local farm fork has its own record. The highway uses stronger 140 mm paint. County roads use 105 mm lines with separate age settings. Narrow chip seal has no edge stripes. Local streets, one-lane approaches and gravel remain quiet. Preserve the existing section, including shoulder surfaces, without widening. Check any new crown or irregular cross-section before painting. The generator rejects unsupported topology.
- Project yellow and white strips onto the actual lane mesh. Parent station controls the phase of 10 ft dashes on a 40 ft cycle. Screen both directions along the centre and lane centres, with a conservative sealed corridor, crest clearance and holds at approaches, bridges and drives. Withhold passing when unresolved. No posted limits, turn lanes, dotted guides or compulsory arrows were inferred from the GIS. Priority assignments are reviewed separately below. Inspiration came from [FHWA markings](https://mutcd.fhwa.dot.gov/pdfs/11th_Editionr1/part3r1.pdf) and [Alabama striping guidance](https://www.dot.state.al.us/publications/construction/pdf/StripingMarkingAndLegendLayoutMemo.pdf). This is a fictional screening model, not a traffic engineering determination.
- Derive road names and physical arrow directions from legal public graph movements. Check local destinations against downstream links. Keep Marquee one-way and put no directional arrow onto a closure. Advance panels, identities and reassurance are selected per approach. Reserve space against planting before registering tree visuals and corresponding collision. Retain property access and the sanctuary view. Use [conventional road signs](https://mutcd.fhwa.dot.gov/pdfs/11th_Editionr1/Chapter2dr1.pdf) and [Alabama guide signs](https://www.dot.state.al.us/publications/Maintenance/pdf/MiscellaneousGuideSignManual.pdf) as references.
- For a new parking site, survey the gate, building, walkway and pad first. Fit modules in local lot coordinates, approve maneuvering space, clip paint against sealed real faces, update every owning contact page and check clearance again. The present adapter expects the parish. A district without it needs a separate site selection. Canoe Landing retains loose gravel and canoe access. Paddles & Bait retains its separate entrance and visitor parking. Motor Works retains the training apron. Private drives and yard pull-ins get no public lot treatment.

## Church and network checks

| District | Active segments | Marked | Paint quads | Approach records | Panels | Legends | Directed movements checked |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Post3 | 35 | 20 | 57,650 | 58 | 58 | 110 | 98 |
| Ridge3 | 37 | 21 | 76,397 | 62 | 60 | 114 | 101 |

The coverage ledgers distinguish exits, naming-only blades, continuation, no graph movement and excluded directions. Totals include reassurance panels. A disposable Blue Heron to Gray Heron rename changed only two legends per profile with zero panel moves. Geometry and sign regeneration checks used QGIS Python. The paint tests sampled 402,141 interior points on lane faces across both profiles before a 4 mm rendering offset. The measured maximum discrepancy was below 0.08 mm. Markings have no physical surface of their own.

The church has 40 standard 2.80 m stalls, three 2.85 m accessible stalls and one 3.60 m van stall. Depth is 5.60 m. Two shared 1.85 m striped aisles lead toward the 1.90 m walk. A maximum sampled grade of 1.43% on those spaces and aisles does not certify building access. Existing sanctuary steps remain. See [DOJ parking guidance](https://www.ada.gov/topics/parking/) and the [Access Board parking guide](https://www.access-board.gov/ada/guides/chapter-5-parking/). The surveyed area includes the driveway and a 15-face shoulder tie. B has 2,730 m² sealed and 743.5 m² loose overflow. C has 2,729 m² and 743 m². Preserve the rest of the footprint, the graded surface and all road and building positions.

`-ExpansionBridgeChecks -RoadsManeuver` with the Expansion 02 virtual rider passed 42,557 B checks and 44,121 C checks. W14 and W04 bank and bed crashes recovered, and the utility crossing kept its independent audit. The first parking rig conflicted with the live pawn's streaming request, then sampled visibility before the pawn reached the lot. The corrected rig pins the test page, parks at the bay and lets the actual collision window follow before tracing. No gameplay streaming radius changed.

Each run compared both wheels along the entrance and turn in both directions plus every stall centre, 1,256 samples with a maximum 0.009 mm vertical discrepancy against Chaos. The powered simulation drove into the last regular space on the first row and stopped within 0.75 m of centre. A separately staged outward-facing run turned out and stopped within 0.55 m of the road point. Peak speed stayed below 3 m/s. The test does not operate reverse or prove manual clutch feel. Both original launchers and the original gravel lot remain the comparison.

## Editor and assets

The registered client was unavailable. The repository MCP probe confirmed idle FlintBend and the matching project on the same editor session before decisions at 0253d1d. It returned 8, 8 and 12 samplers for M_LaneAggregate, M_Strip and M_FieldDistance, and LOD0 counts of 338,849 and 517 triangles for SM_Oak and SM_58_B. No editor asset packages changed. The inspected packages could therefore be reused. The panels, paint, yard classifications and layout are generated in the project. Evidence for them comes from exported data and game mode. The private `Saved/Roads01/Handoff.ps1` calls TestEditorHandoff with five shared reads and seven offline categories for each profile. Passing that record check verifies the scope of the evidence only.

## Candidate verification

First powered checks used 88765e6 (Build05). After Tyler requested priority controls and further sign refinement, Build08 at 0bbd318 introduced the revised assemblies. Build09 at 78df0fe is the final sign candidate. No timing was taken on superseded sign variants. Compare against original B at the ride cap and original C uncapped for a repeatable increase in frame cost at W14, the church, the older Canoe Landing approach or the ridge. Use short capture-free windows and separate mirror delivery sessions, about two minutes per launch including startup. Investigate localized regressions before considering any further changes.

The first dark run showed that the low-beam cutoff fell below the guide legends. A headlamp follower on a dedicated lighting channel now approximates reflective sheeting after dusk. It is unshadowed and restricted to the sign faces and lettering. It does not model calibrated retroreflection or occlusion by every intervening object. The existing headlight, environment and exposure remain unchanged. The W14, church and Canoe Landing low-beam retests showed readable arrows and lettering. Far aisle checks confirmed that the back rows remain striped, although the stripes are difficult to see from the entrance at a grazing angle.

## Priority and appearance

The four local Alabama references informed the brief through its written descriptions. Decisions here apply to fictional roads. See [FHWA Chapter 2B](https://mutcd.fhwa.dot.gov/pdfs/11th_Edition/mutcd11thedition.pdf#page=117) and [Section 3B.19](https://mutcd.fhwa.dot.gov/pdfs/11th_Editionr1/part3r1.pdf#page=37) for the distinction between STOP and YIELD and their transverse markings.

- Both B and C have 14 red octagons, 13 white stop bars and one inverted YIELD with five separate upstream-facing triangles. Keep 155 flowing. Stop the four active side approaches at the highway and give the through county roads priority at the local exits. At the skew crossing beside the church, Porch Row stops on both sides for the Church Lane to Old Post movement. At the slow Canoe Yard T, the emerging rider can see both directions of Canoe Approach, so use a yield. Keep the Marquee gravel exit unpainted with a STOP on the exit side only. Its original ONE WAY and DO NOT ENTER remain in place. No regulatory signs are attached to private drives or closed stubs.
- These are explicit junction choices keyed by incoming source and node in [roads01_controls.py](../Tools/MapC/roads01_controls.py). A changed priority connection blocks generation for review. A new junction needs its own assessment. No simulated traffic counts, crash warrants, penalties, automatic braking or real-world compliance claims. Signs are roadside scenery without new motorcycle impact proxies.
- The nearer end of the original Porch Row bar conflicted with the angled crossing. The generator now screens the width of the whole line against neighboring travel corridors before clipping it to pavement. The bar moved from about 6 to 13 m back from the node. Its minimum sampled clearance from the cross road before line thickness is 2.065 m. Each profile passed [controls tests](../Tools/MapC/test_roads01_controls.py) on 174 triangles including corners and centroids, with less than 0.001 mm vertical error before the render lift. The control metadata appears alongside guide decisions in Coverage.csv. The first draft of the test used the opposite northing convention. It now samples both mesh and markings in east/south.
- YIELD uses the existing opaque CountyRoads capitals. The outer white outline and red edge follow concentric rounded corners. A separate rounded inner triangle frames the legend. STOP uses original upright lettering with square stroke ends, a continuous S and rounded counters. Its 745 mm width spans about 82% of the 914 mm face. Both follow Tyler's photographs, without importing the images or adding an ALL WAY plaque at side-road stops. Dropped the stretched ground grain from sign sheeting only. Guide plates have rounded edges, a narrow inset keyline, separate metal backs, rails, perforated channels and fasteners. Destination names retain mixed case and the project font. These are original procedural assemblies with the existing Flint and County finishes. No new Fab package, font or texture is required. See the [Materials 01 inventory](MATERIALS_01_ASSETS.md) for the inherited road and ground sources.

## Game evidence

The final incremental MotorcycleSimulatorEditor Win64 Development build for UE 5.9 completed four actions (compile, two link actions and metadata). The installed MSVC toolchain preference and the Fab / ToolsetRegistry dependency warning remain. No plugin edits. The local `Saved/Roads01/Probe.ps1` used the same Graphics 01 base in game mode with isolated settings, offscreen 1920 × 1080 and sound disabled for automation. The two normal shortcuts retain sound. The live editor handoff check covered 19 categories with none open.

| Powered route | Profile | Runtime source | Distance | Checks passed |
| --- | --- | --- | ---: | ---: |
| 12 Creek loop | B | 88765e6 | 8.459 km | 125,200 |
| 14 First Saturday | B | 88765e6 | 16.688 km | 258,036 |
| 15 Old Post return | B | 78df0fe | 16.773 km | 253,540 |
| 20 Ridge and western return | C | 78df0fe | 27.877 km | 414,066 |

Use the Expansion 02 powered route harness with the profile flags above and `-CountyTest -LiveTest -SaddleCheck -MapCDrive -MapCRoute=N`. These are accelerated route checks. Creek and First Saturday preceded the final sign and sightline pass. W14 and W04 retained positive sampled load on the Old Post run (minimum 1,212.93 N and 1,206.84 N). Automated travel cannot judge independent navigation, obeying the signs or the comfort of entering a stall by hand.

The private `Saved/Roads01/Review.html` opens on STOP. Use the next view for YIELD, space to compare and Full size to inspect. At noon, compare Post3 to the original Post3 on the way to the church and at Canoe Landing. The earlier graveled entrance control is B and the matched parking preview is C. Parking studies and the guide network include intermediate sign designs. Use the final reference, near and regulatory beam views for the new plates. B and C each logged 14 stops, one yield and 174 marking triangles on the final build. Inspected the original 1080p frames including the final regulatory silhouettes under low and high beams and the C golden-hour W14, church, Old Post and ridge views. The YIELD word is smaller in shade than STOP. The triangle reads first at a distance.

## Pacing at Ultra

Reproduce with Graphics 01 Ultra, 1080p, 100% TAA, noon start, mirrors enabled, VSync off and the ride cap at 60. Use `-MapCRoute=11 -VergeSettle -PaceSingle -PaceMetrics -MapCReal -PaceClock -GraphicsFast` with `-ExpansionPace=22:90+69:1766+24:177+5:2450` for B or `-ExpansionPace=69:1766+24:177+72:3812` for C. For uncapped C, remove the ride cap and set the frame limit to zero. No screenshots in these tests. Each spot covers about 80 m. [Metrics](../Tools/MapC/materials01_metrics.py) exclude the first five seconds of each window from frame timings but check the full 120 Hz ledger.

| Run | Location | Mean FPS | p99 ms | Worst ms |
| --- | --- | ---: | ---: | ---: |
| Original B capped | Canoe / W14 / church / 155 | 42.37 / 48.89 / 59.83 / 59.91 | 32.36 / 30.01 / 18.39 / 18.27 | 33.06 / 30.73 / 24.51 / 19.59 |
| Roads B capped | Same | 60.00 / 59.99 / 60.00 / 60.00 | 17.56 / 17.64 / 17.35 / 17.34 | 18.11 / 18.48 / 18.55 / 17.71 |
| Original C uncapped | W14 / church / ridge | 95.34 / 98.32 / 61.73 | 14.87 / 15.19 / 20.47 | 17.85 / 20.10 / 21.06 |
| Roads C uncapped | Same | 93.31 / 93.78 / 60.86 | 15.39 / 19.43 / 20.84 | 17.50 / 22.15 / 21.21 |
| Roads C capped | Same | 59.97 / 60.00 / 59.99 | 17.97 / 17.45 / 17.39 | 18.81 / 17.95 / 17.67 |

Zero warmed frames over 33.3 ms and zero lost steps across these runs. RimWorld was present during the accelerated ridge check and absent at a process check during Roads B pacing. No applications were closed by the test. Treat original B and the difference between the two B runs as uncontrolled for system load. The adjacent C tests indicate some possible additional cost near the church. The uncapped church p99 increase was absent at the ride cap. These are single short observations. The ridge has limited headroom. Avoid inferring sustained performance for an entire ride or reducing graphics settings from these samples.

Separate moving `-P2Delivery` checks at W14 and the church in B and C, plus the ridge in C, measured 29.969 to 30.031 fresh images per second per mirror. Both panes stayed bound. All 1,299 paired frame changes agreed with requests. No lost simulation steps. These instrumented checks are separate from frame pacing.

## Review limits and local accounting

Both church approaches used route 11, `-MapCShots -VergeRoad=24 -VergeFrom=177 -PaceSingle -VergeSettle`. Each covered 80.29 m in 221 frames with 11 samples and passed 1,987 checks. The matched views show the new paved entrance to the right, the unstriped lane and signed cross street. Samples cannot rule out transient shimmer in motion. The viewer has 60 entries and 89 distinct full-resolution images. All image headers, links and nine generated file hashes per profile checked out.

Storage assignment Roads01 closed with zero pending outputs and zero viewer issues. The ledger charged 1,120,312,711 bytes and reported 1,037,644,037 retained at finalization. The interim SteelBeams inventory was recorded before its writer finished. Its log passed and the final folder contained 17,575,919 more bytes. Counting the shared shortcut-check directory once gives 1,055,219,956 bytes observed across managed run folders, with zero recovered and 339,599,024 bytes free at closure. The two district bakes separately occupy 1,004,114,467 bytes. Private evidence stays local through review.

Tyler's remaining test is the unaided church trip, parking and alternate return. Also check the sign scale and readability from a moving bike under low beams. If ridge pacing feels uneven, repeat the matched ridge windows under known idle conditions before changing visuals. No phase change, public release, hardware test or packaged build.
