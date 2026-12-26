# Boathouse Lane · Living Landscape 03

## ArtLab comparison · Phase 4.2 decision check

See the [ArtLab ride, placement and timing report](BOATHOUSE_ARTLAB.md) for the separate local comparison.

Tyler Clark reviews a bounded visual experiment from c400c8a. Both owner drafts were available.

- Design philosophy, Give every road a reason to exist. Compare the approach to the barn and the reverse view after turning. Let the rider recognize two crops without prompts. Keep signs and the way home clear.
- World Bible, Reading Hidden Basin and Roads. Keep the existing working flats, equipment gaps and private tracks distinct from the public gravel turn. Retain the field paths and farm identities from the approved GIS bake.
- [Roadmap](FLINT_COUNTY_ROADMAP.md), Where we are and Phases 3 and 4. Preserve Living Landscape, Yard07 and the Land12 cleanup in both rides. Only B may change selected canopy sections. Keep imported art outside the simulator. No changes to access, collision, ownership, physics, scenery elsewhere, phase or release.
- Compare matched day, dusk, night and moving helmet views. Check roots, placement repeatability, missing art, recovery, both routes, frame pacing, memory, and the three shortcuts. Success enables Tyler's review of the samples and independent imports in the separate lab.

## Design decision check · before planning

Local Phase 3 comparison from f33d378. Tyler Clark reviews the ride. Both private drafts were available.

- Design Philosophy, Give every road a reason to exist. Approach from Motor Works, read the difference between an occupied driveway, farm entrance and public turn without guidance, recognize the way back through a different opening. Test the Canoe Landing detour too.
- World Bible, Reading Hidden Basin, Flint County Motor Works and Canoe Landing. Retain the former warehouse apron, seasonal business and independent carry reservation. Let the wet low ground support deeper woods and leave the working flats open. Give the eastern home a clear link to its entrance.
- [Roadmap](FLINT_COUNTY_ROADMAP.md), Where we are, Phase 2 access and Phase 3 Living Landscape. Use [R7](BOATHOUSE_PILOT.md) as A, its real holdings and access as dependencies for B. Move only a test entrance in scratch data. Keep IDs, fixed anchors, profiles, roads, turn space, sightlines and all eight holds. No Phase 4 work, expansion, bridge, new public access, gameplay or handling changes. Test the Hymnal discrepancy offline only.
- Compare both directions, matched overhead and helmet images, day, evening and night, equipment clearance, tire support, recovery, shadows and frame times. Restore the input and reproduce identical data after the relocation. A pass gives Tyler evidence for the next decision, without advancing the roadmap.

## Tyler's ride

Close any other Unreal ride. In `Saved/Land08` double-click **A - Boathouse Lane - Original** or **B - Boathouse Lane - Living Landscape**. Exit one before starting the other. Both load the manual MT-07 in fullscreen Development Editor game mode. One separate profile, seeded from Saddle Gap, keeps any later settings changes common to both. No packaged release.

Both shortcuts passed a launch and clean exit in the original Saddle Gap night light and again with the latest Hymnal E graphics file in the new profile. Only the light differed. Both now start in Golden Hour. Workshop Drive index 24, direction −1 and start coordinates matched. Both reported local recording 1, Audio V2, 20 loops and active stereo ambience.

Ride 320 m up Workshop Drive. Cross Landing Road slightly to the right. Follow the paved left bend for about 600 m, turn right at GRAVEL / NO OUTLET. Look left for the porch, then right through the brick piers. Check the wooded dip and the view that opens at the red barn. Turn on the wide gravel pad before the two private tracks. Return left on pavement and cross Landing Road to Motor Works. The loop is 3 km. For Canoe Landing, go west along Landing Road to Canoe Approach.

## What changed

| Holding | Intent and treatment |
| --- | --- |
| H1Y and H1W | A long-settled porch yard with a surviving oak belt, scattered open-grown shade, low beds and a sheltered edge. Keep the approach clear. |
| H2Y | Later subdivision of cleared ground. Open frontage, closely cut green strip, paired piers and short pale board returns point along the 115 m dogleg to the ranch. Best seen looking right. |
| AGY and AGP | Leave the work court bare. Short timber fencing frames the tractor entrance. Round bales sit beside the shed and across the small hay holding. |
| BEND, POINT and GROVE | Retain cotton, corn, rows, private gates and the dividing woodlot. Regrowth follows the outer margin. No trees through the crops. |
| River and fallow corners | Deepen the low woods around the drainage and carry corridor. Leave windows across the working flats. The landing and workshop stay separate. No new river surface or public access. |

The first trial read as broad capsules from above. The second tapered the regrowth, moved detail into the verge and softened the soil transition. A sapling then overlapped the turn board. The final pass reserves signs, boxes, posts and open gate leaves from the site records. All 18 board probes and four eye-to-entry probes cleared. These are plan and sampled height checks, not a guarantee through every crown.

[Generator](../Tools/MapC/river_land.py) keeps all 24,107 R7 plants. It adds 2,287 trees, 15,009 understory plants and 30,250 grass groups. The history sketches and individual shade picks are art direction. Stable world-cell samples and access exclusions control regeneration. [Details](../Source/MotorcycleSimulator/RiverPlaces.inl) root 28 fixtures on the final surface with simple collision proxies. The two-tone gravel seam came from shading the pad by public road offset where private tracks lacked that reference. Use distance to the outside of the joined loose faces for wear. No face cut, physics edit or new traction boundary. The 12 m turn reservation still contains an inscribed 11.30 m public gravel circle.

The placement roles resolve to the current vegetation codes late. The [existing renderer](../Source/MotorcycleSimulator/SaddleWoods.inl) checked the dogwood envelopes and used 515 fork and 333 limb substitutions at the same roots. The original woodland forms remain the fallback. The 13,972 split brush instances retain their frames as sprays fade. Future assets need matching pivot, crown envelope, shadow distance and crash proxy checks. Plant codes, instance naming and procedural mesh vertices still participate in rendering and collision. There is no general asset importer.

## Regeneration and ride evidence

Runtime source 090c3cd, verification tools through 45cc9d4. Local scope only. [Original access](BOATHOUSE_ACCESS.md), [land](BOATHOUSE_LAND.md) and [equipment](WORK_SWEEP.md) checks passed on the original P7/R7 inputs, including 30 negative access cases. Existing eight R2 road holds remain closed. Treat wet woods as planting beside mapped channels. There is no new culvert hydraulics, crossing, river simulation or business redevelopment.

[Scratch replay](../Tools/MapC/test_river_land.py) moved HOME_E 12 m along the boundary. Four of 71 digests changed with all identities retained. The mailbox moved 2.18 m and eight ranch pieces moved 3.61–5.55 m. The other 20 fixtures stayed fixed. The edit removed 175 and added 173 plants within 7.79 m. All 70,799 beyond 25 m stayed identical. Restoring and reversing input order reproduced all 23 R7 and 28 B files byte for byte. The review uses the original entrance.

- Both plans passed all 16 links, six stops, both business pads and the carry reservation. The review sampled 71,715 supported positions including rail ends. Equipment swept both ways with 2.00 m to new plants and 3.09 m to details. Minimum wheel-center margin 0.155 m using the existing provisional driver line. No physical equipment validation.
- UE 5.9 Win64 Development Editor build 012147 ran four actions after earlier builds. Nonpreferred MSVC 14.52 and Fab dependency warnings remain. BACheck and BBCheck each passed 21,128 checks. B had 804 tire pairs, 279 owner splits, 459 rays, 0.0095 mm peak discrepancy, three releases and four recoveries. Zero rejected plants. Powered tests covered the 4.33 km reverse at Golden Hour, 3.25 km landing detour by day and 3.01 km night loop.
- Off, low and high at 22:00, six poses per direction. Both versions passed all 18 return bands and 17 outbound. Farm Lane 483 m far had 78 eligible samples against 80 required in both. Supplemental `--full-grid --stations 4596.1009` retained the 4 px inset, found 274 pixels and passed. B road luma there was 5.67, 22.16 and 54.66. Default CSV replay was byte-identical.

## Frame pacing

RTX 3070, fullscreen 1920 × 1080, 100% TAA, 30 Hz mirrors, personal audio, same daylight profile, no image capture. Full route 4 covers 3,005.43 m in 402 s. Route 6 is a 264 m junction sample. Each row is one pass. Time in ms, memory in MiB. Device peak is sampled whole-GPU use.

| Run | Median | p95 | p99 | Max | Above 16.67 | Above 25 / 33.33 | Peak process / device |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| BAStart4 · original binary | 7.76 | 13.69 | 15.43 | 39.81 | 127 / 45,887 | 7 / 5 | 3622 / 3668 |
| BBPace4 · final B | 8.03 | 11.73 | 13.40 | 43.26 | 40 / 47,470 | 8 / 4 | 3642 / 3703 |
| BAStart6 · original | 7.53 | 12.68 | 14.15 | 17.46 | 3 / 4,106 | 0 / 0 | 3617 / 3584 |
| BBFirst6 · first trial | 8.02 | 13.24 | 14.66 | 22.19 | 2 / 3,857 | 0 / 0 | 3603 / 3787 |
| BBPace6 · final B | 8.33 | 11.57 | 12.81 | 16.54 | 0 / 3,926 | 0 / 0 | 3605 / 3540 |
| BARepeat6 · final binary A | 7.76 | 11.16 | 12.14 | 21.67 | 2 / 4,200 | 0 / 0 | 3603 / 3541 |

Zero dropped simulation steps and zero reported virtual shadow map marking or pool overflows. Both full runs passed six legs. Added work is most visible on Farm Lane where GPU p95 rose from 8.53 to 10.32 ms. Local iteration concentrated understory near access and redistributed grass toward the verge. Split brush dropped from 24,972 to 13,972 while total plants rose from 68,215 to 71,653. Same-binary junction median cost was 0.57 ms. Do not infer a general speedup from a single p99.

Six long game-thread frames in each full ride recurred at about 61.1 s intervals. B's slowest frame had 43.53 ms game and 7.65 ms GPU. All eight B frames over 25 ms were at least 0.30 s away from a logged forest update, contact load or visibility switch relative to the first leg. Cause unconfirmed. Proposed follow-up in Phase 3 only if Tyler prioritizes it, trace both game threads over a full uncaptured ride and check recurrence without changing foliage settings.

## Separate Hymnal decision

[Offline proposal](../Tools/MapC/hymnal_traction.py) retains the accepted winning triangle, support, normal, address and recovery. Only resolve tire material within that parent's visible E cuts. On two independent 768,000-point grids the junction went from 7,277 disagreements to zero and the turn from 130 to zero. Proposed area change 4.79 m², including 0.26 m² of lane becoming loose. The outer pad witness would become turf. All 25 inputs stayed identical. E passed its road-skin and woodland suites, 50,167 contact checks and 23,653 powered ride checks. No live grip change. Tyler should decide whether to test that proposal separately with front and rear crossings, both directions, private gravel and recovery before adoption.

## Reproduction and private evidence

From the repository root use a compatible QGIS Python with NumPy, SciPy, Shapely and Pillow. Use a fresh destination on replay. Review is already built locally. Keep test data, local audio, links, images and movies ignored.

```powershell
$land='Saved/Land01'
$base="$land/R7"
$world='Saved/SaddleGap01/Flint County'
$root='Saved/Land08'
$data="$root/Review"
python -B Tools/MapC/river_land.py "$land/Flint-County-Codex" $world $base $data
python -B Tools/MapC/test_river_land.py $land $world $data "$root/Proof/Final"
python -B Tools/MapC/river_overview.py "$land/Flint-County-Codex" $base $data "$root/Atlas"
python -B Tools/MapC/test_hymnal_traction.py
./Tools/VerifyFireTowerM5.ps1 -Stage Build
./Tools/MapC/RideRiver.ps1
```

Use [verify.ps1](../Tools/SaddleGap/verify.ps1) with `-Personal -Data $data -Runs Check4-12-Down -Label NAME -Extra FLAGS`, one process at a time. Substitute $base for A, 18 for Golden Hour or 22 for night. See [R7](BOATHOUSE_PILOT.md) and [E](HYMNAL_MARGINS.md) for the baseline commands.

| Test | Flags and run labels |
| --- | --- |
| Survey and return | `-MapCCheck` BACheck, BBCheck. `-MapCDrive -MapCRoute=N` BBReverse 5 at 18, BBCanoe 3, BBDark 4 at 22. Add `-MapCReal` for timing. |
| Matched parked poses | Views4-12-Down `-RiverViews` BAFull / BBViews. Views4-18-Down `-LandViews` BALand / BBLand. 14 per set. BAViews was discarded after requesting 155 m on the 146 m approach. Replaced with 113 m. |
| Powered motion | `-MapCDrive -MapCRoute=4 -MapCShots -RiverPass` BAFilm / BBFilm. Original PNG-only check missed the JPEG sequence. Rechecked all requested names in both. |
| Lights | Film4-22-Down `-SaddleNight` BANight / BBNight. Add `-FarmNightReturn` for BABack / BBBack. Use [night_metric.py](../Tools/SaddleGap/night_metric.py) with `--poses 6`. |

Raw logs and originals are in `Saved/SaddleGap01/Runs`. See `Saved/Land08` for Atlas/Boathouse.png, FarmLane.jpg, Approach.jpg, Evening.jpg, Light.jpg, Proof/Final/Proof.json, Traction/summary.json and Pacing.json. Homes, FarmTurn and Return are silent MP4s, A above B, upper 648 rows per view, 20 Hz of simulated time. All 2,359 pairs matched elapsed time, station, speed, direction, helmet position and yaw. The renderer refreshed the mirror on 2,357 B samples and was two frames behind on two. Reviewed the stills and sampled motion including peak frame changes around vegetation loads. No obvious missing mirror forest, cockpit trail or sudden shrub wall in those samples. A fast turn and ground texture still produce large image changes. Subjective continuity, ambient mix and controller feel need Tyler's ride.
