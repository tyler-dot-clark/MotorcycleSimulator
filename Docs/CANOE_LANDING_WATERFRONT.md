# Canoe Landing waterfront

## Design decision check before implementation

Tyler Clark reviews this local Phase 4.1 experiment. Both private references were available. Follow [world direction](WORLD_DIRECTION.md).

- Design Philosophy, rider feedback and exploration. Let the rider find a shaded creek from the helmet without prompts, then park on gravel and hear the river when the engine stops.
- World Bible, Canoe Landing and sound and light. Keep the modest seasonal outfitter on the east bank. Preserve a hand carry opening and the separate tributary beneath the timber. No invented confluence.
- [Roadmap](FLINT_COUNTY_ROADMAP.md), Where we are and Phase 4. Use accepted [living landscape](BOATHOUSE_LIVING_LANDSCAPE.md) and [corrected crossing](CANOE_CROSSING.md) at 277ba5f with Groundwork as dependencies. Make the waterfront readable from both directions without changing routes, access, traction, controls or approved rendering. No permanent buildings, new roads, asset acquisition, water physics or later phases.
- Check waterlines against terrain, over and under support, maintained openings, deterministic local edits and mesh substitution, matched helmet imagery, sound, lights, launches and the 60 FPS budget. This enables Tyler's ride and decision only.

## Ride the local comparison

Close any other Unreal session. Open `Saved/Land10` and double-click one of the following. These are direct fullscreen UE 5.9 Development Editor game launches of the manual MT-07. Exit one ride before starting the next. The accepted shortcut in `Saved/Land09` is still the corrected, dry control.

| Shortcut | Starting point |
| --- | --- |
| 1 Motor Works to Canoe Landing | Workshop Drive at the warehouse |
| 2 Canoe Landing waterfront | Just past the timber facing down the hand launch |
| 3 Timber creek crossing | Near the east approach looking toward the water |
| 4 Golden hour waterfront | Same launch, 18:00 |
| 5 Nighttime waterfront | Same launch, 22:00 |

For a quick review start with 3. Look along the shaded stream on the bridge. Continue past the canoe on its stand, stop near the river, switch the engine off and look both ways along the bank. Turn back toward the bridge and listen for the change in water. There is no new public route, riverbed waypoint or recovery point. The two preview positions apply only on initial entry. Home and recovery still use the road. For the full approach from 1, take Workshop Drive to Landing Road, follow it west to Canoe Approach and the gravel apron. Leave the turn space heading west along the existing carry.

[RideWaterfront.ps1](../Tools/MapC/RideWaterfront.ps1) seeds three local profiles once from the corrected ride, with a common day profile and independent golden and night copies. It checks the data and refuses to replace unexpected shortcuts. Keep the approved audio banks, settings, links, GIS inputs, review files and screenshots local. This is an experiment in the existing editor game executable. No distribution or cooked package.

## Diagnosis and implementation

[Region export](../Tools/MapC/region.py) used the single river ID in [motorworks.json](../Tools/MapC/motorworks.json). [Map C sites](../Source/MotorcycleSimulator/MapCPlaces.inl) swept the four-column river file past the landing. Its depth and pier disturbance came from the original county coordinates in FlintScene. That river, reservoir and its bridge locations belong to a different world. The existing Fire Tower audio path also set water to zero. More than a missing surface was involved. In the first 100 m either side of the carry, coarse terrain rose through the authored stream level at 73 of 104 surveyed center positions.

- [Waterfront bake](../Tools/MapC/waterfront.py) verifies the Land09 input hashes. It clips the existing river extent and a 450 m window either side of the tributary station, reading XYZ, actual widths and depths from Groundwork. Rows store source ID, downstream station, east, south, water elevation, **full** wet width and nominal depth in metres. Preserve every original knot and subdivide long gaps. East/north becomes east/south once. New streams can select another profile window. The launch and the scope selection are site-specific.
- Refine terrain only in local triangulation cavities, extending the existing address, face and cover tables. Retain original access faces and all four timber vertices. The hand launch descends over 33 m with eased ends. The walking width grows from 4 to 5.2 m. A short run of erosion timbers frames the last stretch. A single canoe on trestles marks the head of the slope. Living cover paints wear on the actual support. Neither bank treatment nor the water changes the tire material or establishes a road.
- [Waterfront](../Source/MotorcycleSimulator/Waterfront.cpp) groups stations into indexed reaches. A fixed ±3 m tangent window cured 63 river and one creek edge inversions at uneven GIS knots. Depth is the interpolated water level less the actual terrain height below it. The query remains available beneath the bridge. The existing survey, wheel and crash systems own contact. Preview shortcuts do not enter the road graph.
- [Rendering](../Source/MotorcycleSimulator/WaterfrontScene.inl) shares rows at chunk boundaries, rebases phase by complete wave periods and buries the sides in soil. The 57 small render sections remain resident with 187,896 triangles. They receive light and have neither collision nor shadow casting. [M_Waterfront](../Tools/CreateCountyArt.py) uses downstream motion, competing ripples, view angle, the existing gravel scan, depth and local lighting. Deeper water tends toward olive and shallow gravel toward brown. The stream adds shorter disturbances. A moving pawn close to shallow water drives a small ripple, gated by height so the deck stays separate. It is a visual approximation without fluid simulation. Gravel seen through water is reconstructed in the opaque shader. It does not refract individual submerged objects. No added reflection pass.
- [Riparian dressing](../Tools/MapC/riparian.py) uses terrain, existing vegetation, distance to water and working clearances. The first daylight pass showed bare gaps across the river and a straight, bright ditch beyond the rail. The second added taller scrub, sedges and lower cover. The final pass grouped another 554 stones, 1,134 scrub and 1,903 fern groups at creek edges while keeping a 2.2 m center passage. The dressed set contains 95,610 plant records including 71,379 retained originals. Cleared 274 original flooded or access-conflicting placements. Preserved the existing detail and shadow policies. No new global render settings.
- [Audio](../Source/MotorcycleSimulator/FlintEnvironment.cpp) measures listener displacement to both channels and pans toward the nearest reach. The [stereo mixer](../Source/MotorcycleSimulator/FlintEnvironmentDSP.h) keeps the slow wash and blends a brighter, offset, variably paced creek voice. Both use the approved local field take through Water, Environment and Master. No replacement of the engine or synthetic substitute when the take is absent. A dedicated brook recording would improve variety.

## Evidence from geometry and contact

| Survey | Result |
| --- | --- |
| Flint River, ID 1 | 4,507.86 m, 3,094 stations, 25.84 m wet width, center depths 1.450–1.451 m |
| Tributary 11 | 899.90 m of 8,905.05 m, 460 stations, 3.264 m wet width, center depths 0.253–0.274 m |
| Timber | Deck 194.15710 m, water 192.18431 m, bed 191.91510 m, column 0.26921 m. Center bed to soffit 1.712 m |
| Launch | Original last 12 m lost 3.959 m at up to 51.52%. New peak 15.31%, final 3 m 6%, final waterline agreement within 2.28 mm |
| Bank and coverage | 15,466 river and 2,296 creek cross sections. Both sides buried at least 106 mm. Strips stay 38.73 m apart. The actual confluence lies outside this reach |
| Isolation | 104,854 protected faces unchanged. 498 old heights changed, 1,893 terrain slots refined, 28,214 posts added. Same 17.952 km² domain and boundary edges |

[Offline verification](../Tools/MapC/test_waterfront.py) rejected reversed flow, missing coverage, raw folded banks, the old dry creek, the old steep ramp and the earlier bridge dive. Editing 21 heights in a scratch GeoPackage affected 56 terrain posts within 1.95 m of the edited stations, at most 4.74 mm vertically. Only the profile, terrain and their manifest changed. Restoring the copy reproduced all 29 base files. The separate [placement replay](../Tools/MapC/riparian_check.py) reproduced all 30 dressed files and rejected four corruptions. No source GIS edit was required to change models.

Win64 Development Editor on UE 5.9. The first build exposed a pawn pointer type error, corrected before running. The first survey tried to raycast unaddressed ground as if it were cooked road. All 21 bed rays failed. The final fixture intersects the actual rendered triangles at those locations, tests the water visibility channel independently, and preserves the original deck rays. WVerify passed 30,033 checks, including 804 tire pairs, 279 owner splits, 594 visibility rays with 0.0095 mm maximum error, three releases and four recoveries. All 1,803 offline deck and 16,575 bed comparisons matched the control. Both powered deck passes recorded 173 two-tire timber samples and peaked at 3.36 and 3.37 m/s. Both underpasses completed at peaks of 3.24 and 3.25 m/s. No support loss, water-plane hit or transition to a valid road. The 21 visual sections matched bed and water within 1 mm. These are simulation checks only.

## Listening, lighting and replacement checks

- WBanks clock 12, WSunrise clock 6 with the cycle active, WGolden fixed 18 and WNight fixed 22 each captured 14 views. WBefore used Land09 at noon in the same binary. First seven views use the helmet on the actual surface at the same XY and heading, so the camera height follows the new grade. The next six are fixed inspections and the last is on FC-0063. Both mirrors were visible in helmet captures. I inspected representative frames at all four times. The unlit rural bank is very dark beyond dipped beam. No artificial area light was added.
- Open `Saved/Land10/Waterfront.html` in the owner workspace for full-size pairs, the optional mesh test and two ten-second solo excerpts from the water mixer. The screenshots are live renders. The excerpts use the private recording offline at unity gain. Listening to the final game mix requires the ride.
- [Mixer check](../Tools/MapC/test_water_audio.cpp) passed at 44.1, 48 and 96 kHz. At 48 kHz the river alone was −41.7 dBFS RMS and the creek −38.6. The estimated 155 m distance measured −64.5. Simultaneous maximum mix peaked at 0.150. Tested pan reversal, silence inland, mute, pause and missing take. A separate legacy comparison matched the old mix at two rates. During WBanks the runtime reported the local stereo take, Water bus 0.60, river gain 0.985 at 4.68 m and creek gain 1.0 over the timber. Engine masking, spatial impression, repetition and the transition after shutdown need human listening.
- WLight and WLightBack exercised lights off, dipped and high at six poses per direction. Return passed 18/18 bands. Outbound passed 17/18 with one **no coverage** at the established Farm Lane 483 m far band. The original stride found 78 of 80 required samples. Rechecking station 4596.1009 with the existing full-grid mode passed all three bands. Far mean luma was 5.67, 22.16 and 54.65 across 274 pixels. Keep the sparse result on record.
- [Asset workflow](WATERFRONT_ASSETS.md) describes registering and removing licensed static meshes. WBanks and WStatic read exactly the same baked inputs. The approved engine sphere was scaled and oriented over all 1,727 cobble placements. The role digest remained `07531e1e`, reported local bounds error 0 cm. All 2,898 gravel pieces stayed procedural with digest `e5a172c8`. WMissing deliberately requested a missing mesh. All 1,727 returned to procedural geometry with the same digest and 30,033 passing checks. Bounds and pivots do not certify the silhouette or materials of a future asset. Neither role supplies wheel support.
- First priorities for later owner-approved assets are native riparian sedges and varied understory, irregular weathered stones and root masses, then a working canoe. The first pass's gaps were an issue of placement, the original dry bed a sampling problem and lighting variation a material concern. No Fab content was acquired.

## Reproduction

Run in a clean output location with the existing QGIS Python environment and the accepted Land09 data. `python` denotes that interpreter. Use a new scratch directory each time. The optional comparison before the final creek dressing is useful for checking locality. The launcher expects the paths below in the owner workspace.

```powershell
$world='Saved/SaddleGap01/Flint County'
$a='Saved/Land09/Review'
$o='Saved/Land10'
$b="$o/ReviewBanks"
python -B Tools/MapC/waterfront.py $world $a "$o/BaseFinal"
python -B Tools/MapC/test_waterfront.py $world $a "$o/BaseFinal" --scratch "$o/Replay"
python -B Tools/MapC/riparian.py "$o/BaseFinal" "$o/ReviewFinal"
python -B Tools/MapC/riparian.py "$o/BaseFinal" $b --creek
python -B Tools/MapC/riparian_check.py "$o/BaseFinal" $b --compare "$o/ReviewFinal"
python -B Tools/MapC/test_waterfront.py $world $a $b
./Tools/VerifyFireTowerM5.ps1 -Stage Build
./Tools/MapC/RideWaterfront.ps1
./Tools/MapC/RideWaterfront.ps1 -CheckOnly
./Tools/SaddleGap/verify.ps1 -Personal -Data $b -Runs Check4-12-Down -Extra '-MapCCheck -CarryCheck -WaterCheck'
./Tools/SaddleGap/verify.ps1 -Personal -Data $b -Runs Views4-12-Down -Extra '-WaterViews -LandPace' -CsvFrames 750
```

The checked-in material is sufficient. For changes to the graph run [CreateCountyArt.py](../Tools/CreateCountyArt.py) with the [rendering commandlet](COUNTY_ART.md) and `-CountyWaterfrontOnly`. Run only one Unreal session at a time. The local [runner](../Tools/SaddleGap/verify.ps1) copies personal settings and recordings into each isolated test directory under `Saved/SaddleGap01/Runs`. Add a unique `-Label` for each run.

| Test | Same runner with these settings |
| --- | --- |
| Matched daylight | Substitute $a for $b. Use `-RiverViews -LandPace` for Farm Lane. |
| Other light | `Views4-18-Down`, `Views4-22-Down` with `-WaterViews`. Use `Views4-6-Down` and `-WaterViews -AfterDarkHour=6` for morning. |
| Model fit | Add `-ShoreMesh` to the day views or `-ShoreMissing` to the crossing check. Pass day and mesh logs to riparian_check.py with `--logs`. |
| Travel | `Check4-12-Down`, extra `-MapCDrive -MapCRoute=3 -MapCReal`, 5,500 CSV frames. Use routes 4 and 5 without real time or CSV for accelerated Farm Lane and the long return at 12 and 18. |
| Headlamp | `Film4-22-Down`, extra `-SaddleNight` and repeat with `-FarmNightReturn`. Use [night_metric.py](../Tools/SaddleGap/night_metric.py) with Surface.bin, the run folder, output CSV and `--poses 6`. Add `--full-grid --stations 4596.1009` for the sparse station. |
| Offline audio | Compile the mixer check with a C++17 compiler. Run with the local 18.3 s stereo River.wav. Optional second argument writes private interleaved stereo float samples at 48 kHz. |

## Performance and regression protocol

Ryzen 7 5700G, RTX 3070 8 GB, 32 GB system RAM. Fullscreen 1920 × 1080, personal settings, 100% scale, TAA and the existing mirror and shadow tiers. No quality, distance, warning or mirror overrides to hit a timing target. Control data is Land09 from 277ba5f. The control real-time pass ran before rebuilding. Matching view tests used the same updated executable with the control or review data selected at startup. One sample run per condition. Device memory is sampled whole-GPU usage at approximately one-second intervals. CPU game and render thread times overlap GPU work and cannot be added to predict a frame.

| Parked comparison, 400 frames each | Median ms | p95 | p99 | Max | Mean game / render / GPU ms | Peak device MiB |
| --- | ---: | ---: | ---: | ---: | --- | ---: |
| WBefore · crossing and launch | 6.98 | 9.29 | 10.11 | 10.82 | 3.08 / 7.15 / 6.24 | 3658 |
| WBanks · crossing and launch | 8.44 | 10.86 | 11.67 | 12.41 | 3.25 / 8.60 / 7.72 | 3651 |
| WAFarm · control | 7.08 | 10.50 | 11.80 | 12.84 | not measured | 3593 |
| WBFarm · review | 6.93 | 9.64 | 10.63 | 11.30 | not measured | 3620 |

The first waterfront render took 6.70 ms GPU on average and the denser far bank 7.45 ms. The final creek treatment used 7.72 ms. The visible gain at the waterline justified keeping the denser pass. All four matched parked runs passed the 750-frame virtual shadow page checks. The renderer's GPU category warning affects CSV collection. GPU times above come from the runtime frame counters. The virtual shadow flags are a separate CSV check.

WA4 / WB4 and WA5 / WB5 passed the same 48,263 and 73,521 checks respectively. These were accelerated powered drives, unsuitable for real-time frame claims. Day and golden-hour routes covered 3,005.43 and 4,332.95 m with zero dropped steps. Matched routes retained peak speeds, tracking errors and forest detail update counts (115 and 186). Peak process memory changed from 3,703 to 3,812 MiB on route 4 and 3,649 to 3,824 MiB on route 5. Across all 14 matched Farm Lane views the largest frame-average absolute RGB difference was 0.76 on a 255 scale. Parked views do not rule out every moving transition.

A first accelerated control run finished its driving checks but exited before the 6,000-frame shadow recording ended. Its short profile failed. The complete real-time comparison uses 5,500 shadow samples from each run and separate timing CSVs spanning the full drives. The MSVC version preference and Fab ToolsetRegistry dependency warnings remain.
