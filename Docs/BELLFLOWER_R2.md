# Bellflower Road and Hymnal Lane • local R2 study

Tyler is the human reviewer. This opt-in UE 5.9 Development Editor ride runs on the Map C development branch. It has its own data directory and profile, and leaves the installed rides and original launches alone.

## Try the ride

From the repository root in Windows PowerShell, after the H5 bake and editor build, run

~~~powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File Tools\MapC\RideHymnal.ps1
~~~

The first run copies personal inputs, graphics and sound from the existing local Motor Works profile into LocalBuilds/HymnalLaneR2. It starts the manual MT-07 on Bellflower Road facing east at parent station 125 m. The launch checks the active file hashes. Add `-CheckOnly` for a preflight without opening the game.

Turn right in about 155 m at the no-outlet sign. Look left for the old oak and weatherboard cottage, then right for the bungalow, brick ranch and later house. The warning at 486 m precedes the private farm opening on the left at about 510 m. Stay on the chip seal and turn in the wooded bulb. On return look for the cottage on the right. Try both exits at Bellflower. The road is temporarily closed near either end of this small study. Use Home to return to the entry.

The **Design philosophy** section *Give every road a reason to exist* informed the distinction between the lane, farm gate and public turn. No player route or objective points to them. In the **World Bible**, *Mill Creek First Baptist* describes neighbors close enough for a short trip to church. That suggested keeping the family's old cottage, big shade tree, mixed generations and unequal setbacks as the wayfinding sequence. The sanctuary and surrounding county are outside this experiment.

## Build and check

Use QGIS Python with GDAL, NumPy, SciPy and Shapely 2. Supply the owner's original Groundwork tree and extracted R2 package. The generator rejects changed hashes and existing output folders. Use fresh names for a rerun. Keep all inputs, imagery and evidence local.

~~~powershell
$q='python-qgis-ltr.bat'
$d='Saved/SaddleGap01/Flint County'
$o='Saved/Land02'
$p="$o/Flint-County-Working-Land-R2"
foreach ($name in 'check_trial','pattern','verify') { & $q -B "$p/Source/$name.py" }
& $q -B Tools/MapC/hymnal.py $p $d "$o/H5"
& $q -B Tools/MapC/hymnal.py $p $d "$o/Hold5" --off
& $q -B Tools/MapC/hymnal.py $p $d "$o/Repeat5" --shuffle
& $q -B Tools/MapC/test_hymnal.py $p $d Saved/Land01 "$o/H5" "$o/Hold5" "$o/Repeat5"
& $q -B Tools/MapC/test_hymnal_places.py $p "$o/H5"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File Tools/VerifyFireTowerM5.ps1 -Stage Build
~~~

Use the existing Saddle Gap runner for the following local evidence. Run one Unreal instance at a time. Run labels identify the folders under Saved/SaddleGap01/Runs. Personal runs are full-screen copies for automation. Keep the ride closed while testing.

~~~powershell
$test='Tools/SaddleGap/verify.ps1'
& $test -Data "$o/H5" -Runs Check4-12 -Extra '-MapCCheck' -Label Probe5
& $test -Data "$o/H5" -Runs Check4-12 -Extra '-MapCDrive -MapCRoute=7 -LandSlow -MapCShots' -Label West5
& $test -Data "$o/H5" -Runs Check4-18 -Extra '-MapCDrive -MapCRoute=8 -LandSlow -MapCShots' -Label East5 -Personal
& $test -Data "$o/H5" -Runs Check4-12 -Extra '-MapCDrive -MapCRoute=10' -Label Westbound5
& $test -Data "$o/H5" -Runs Views4-18 -Label Views5 -Personal
& $test -Data "$o/H5" -Runs Film4-22 -Extra '-SaddleNight' -Label Light5 -Personal
$folder=(Get-ChildItem 'Saved/SaddleGap01/Runs/*-Light5' -Directory | Sort-Object Name | Select-Object -Last 1).FullName
& $q -B Tools/SaddleGap/night_metric.py "$o/H5/Surface.bin" $folder "$o/Light5.csv" --poses 6
~~~

## Contracts and engineering findings

* MapC03 accepts the one-edge control or the checked three-edge registry. Slots 1 and 2 store separate halves of FC-0172 and slot 3 is TR-07. Parent station intervals survive in Intervals.txt. Local addresses are separated by 10 m to remove ambiguity in sampling. The shared vertex is physically identical. No Motor Works or landing identity is assigned. The genuine county keys 201 and 202 were loaded from Groundwork in a mixed codebook alongside pilot slots 201 and 202, which still mean keys 256 and 257. Zero, over-capacity, duplicate slot, duplicate source and ambiguous label fixtures were rejected.
* East/north data becomes east/south/up metres at export. The host window runs from 34.998 to 627.965 m. Vertex 280 at 279.984 m remains at −2562.40871 east, −11028.20025 north and 229.39862 m elevation. All 2,372 lane triangles keep source heights, XY and material. The existing 22 cm curb strip is flush. The mouth replaces its local band and refits the 213 mm apron drop to the through pavement plane. It blends into the study profile with a 1.6% crown and steeper gravel runoff. No raised curb was added. Hydraulic capacity and culverts have no simulation here.
* The lane follows all 555 supplied stations over 556.534 m. It has 5.30 m nominal sealed width and two 0.65 m gravel strips. Chip seal uses the existing worn asphalt shader and firm grip. Private drives and work tracks use gravel grip without road or recovery rights. An asymmetric turn inside the reservation includes a 9.25 m radius disk and flared entrance. The first disk-only prototype ran onto grass at lane station 545 m. The revised throat supports the scripted 4.5 m radius maneuver. Long diagonal edges now have paired material boundary samples.
* The surface and collision use one 151,774-vertex, 303,217-face mesh. No open interior edge or inverted face. Maximum sealed slope including the turn was 4.914%. Cut and fill across all development, including the shed, reached −0.520 and +0.309 m relative to the inactive control. All physical height, material, role, vegetation and cover deltas were in 23_09. The east Bellflower half also crosses 22_09 and has new slot and station metadata there. Both variants use the same adjacent terrain support grid and scenery horizon.
* The active and reordered bakes matched across all 21 files. The inactive bake holds four homes and one farm, including its shed and both fields. Removing either last field link from a disposable graph isolates only that destination. Restoring it restores access. All 96 vegetation candidates matched source layer, index, type and coordinates before local exclusions. The source placements were left intact. Only selected floor classes are translated. Study roads and reserved areas confer no land or road authority.
* The [site tests](../Tools/MapC/test_hymnal_places.py) check house pads and four drives, the shed and six farm links, 8.4 and 7.2 m gate openings, and 153 drying rows. Both fields retain at least 8.067 m of headland. The four landmark trees are 19, 16, 13 and 6 m tall. A shuffled cue order originally put a sapling at the cottage. Stable tree IDs now determine age. A vegetation pass failed the sign screen, then passed eight sight rays after trimming the sight triangle. The proxy silhouettes, species, roofs, gate hardware and windrows remain provisional.


## Unreal evidence on December 23, 2026

MotorcycleSimulatorEditor Win64 Development built using the UE 5.9 build wrapper. The last incremental pass executed four actions including C++ and linking. UBT warned about the installed non-preferred MSVC version. The tests below use the code at 611f1c2. Original inputs and negative cases were retained under Saved locally.

| Run | Observed |
|---|---|
| Probe5 | 50,159 checks passed. 22,872 paired contact samples, 28 split between live pages, 1,760 public vertical rays with maximum 0.0097 mm mismatch. Largest change at 100 mm spacing was 3.588 mm or less. Also checked 20,713 loose private faces without public authority and 159 private collision rays. |
| Stop and recover | Stopped on the T and resumed through travel under clutch and brake control. Four induced crashes recovered in both directions near the 22/23 seam and cottage with both tires supported and the engine off. Home restored the west entry. |
| West5 and East5 | Scripted throttle, clutch, steering and brake input from opposite Bellflower approaches. Reached 1,412.72 and 1,389.36 m of test progress respectively. Both completed four signed legs with a continuous public pad turn, maximum tracking error 0.414 m and no dropped steps. The test batches 20 steps per render and refreshes the helmet view before capture. |
| Westbound5 | Continuous reverse through movement on Bellflower, 263.14 m progress, both host edges. The timed runs below cover eastbound through travel. |
| Views5 and Light5 | Fourteen parked low-sun views. Six 22:00 poses at 1920 × 1080, each with main, dipped and disabled lights. The existing road mask passed all 18 bands. |
| Compatibility | Original test_pilot.py passed against C1, P7, R7 and the existing repeat, reorder and wide-key fixtures. The original MapCCheck script on the updated binary passed 6,250 checks at C1, 21,236 at P7 and 21,128 at R7. No full-project regression, physical validation or human controller test is claimed. |

### Matched performance

Run the four cases sequentially with the same automation profile. Each starts a fresh process. Cold here means first in this pair. No disk or driver caches were flushed. Time samples start after staging. Wall percentiles are calculated from the individual CSV rows. Memory is peak process MiB, distinct from total device use.

~~~powershell
foreach ($tag in 'OffCold','OnCold','OnWarm','OffWarm') {
    $data=if ($tag.StartsWith('Off')) {"$o/Hold5"} else {"$o/H5"}
    & $test -Data $data -Runs Check4-12 -Extra '-MapCDrive -MapCRoute=9 -MapCReal' -Label $tag -Personal
}
~~~

| RTX 3070, DX12, 1080p | Frames | p50 / p95 / p99 ms | Max ms | Over 16.67 ms | Peak MiB |
|---|---:|---|---:|---:|---:|
| OffCold | 3,740 | 8.48 / 12.54 / 14.29 | 22.81 | 5 | 3,390.3 |
| OnCold | 4,178 | 7.54 / 11.24 / 12.63 | 26.68 | 2 | 3,432.5 |
| OnWarm | 4,013 | 7.72 / 12.29 / 13.93 | 18.89 | 3 | 3,398.6 |
| OffWarm | 4,076 | 7.65 / 11.95 / 13.76 | 21.57 | 7 | 3,390.6 |

All four traversed the same ~263 m of Bellflower in about 33.5 s without dropped simulation steps in the timed interval. Startup catch-up warnings remain in the logs before timing. The largest active outlier at 112.11 m did not recur at that point on the repeated run. Warm active p95 was 0.34 ms above the warm control. These are short host measurements on one machine. They do not establish a county-wide budget or sustained performance in the woodlot.

## Other evidence and limits

* [Boathouse recognition](BOATHOUSE_R2_VIEWS.md) and [tractor sweep](WORK_SWEEP.md) report separate rider-view and provisional equipment tests. Manual sign recognition, equipment steering and equipment clearance still need human review.
* R7, unchanged six poses and thresholds at 1080p, OutR2 passed 17/18 with metric exit 1. At 483 m the far mask covered a narrow crest. All 261 depth candidates met the lamp core condition but only 78 survived the incidence threshold, below 80. **Uncovered.** InR2 passed 18/18, exit 0. Near455 with -FarmNightNearby passed 18/18, exit 0, with 889 eligible pixels at 455 m. This is supplementary evidence only. P7 route 6 repeated with 3,928 samples, p95 12.63 ms, zero dropped steps and two frames above 16.67 ms at 142.47 and 177.85 m (17.06 and 17.38 ms). The earlier 35.742 ms peak did not repeat.
* [Old Mill Creek](CREEK_PROOF.md) supplies a separate offline deck, shoulder, protection, bank and water proof for W14 and W04. Both layers passed 27,232 wheel contacts and 40 recovery placements in total. The original eight network tests, including 16,736.591 m First Saturday, still pass. The proposed 19,655.300 m variant has 22 mapped patch movements, two existing pad turns and three local study movements. Neither bridge is enabled for general import. The next bridge step is height-aware Unreal contact and collision with regional approach stitching. Require powered crossings and crash recovery from both ends without a deck snap from below before opening the longer route. Keep the other eight proposals disabled.

## Visual review and local handoff

The local review folder is Saved/Land02. Review.html steps through 392 actual screenshots from the six named runs. Bellflower.png is a north-up drawing made from baked road and track triangles, tree positions and site geometry. Its background is schematic. The review uses the existing local run directories and contains no game navigation. Matched.json contains the independent CSV summary.

I inspected the approach, home setbacks, both signs, the farm gate and the public turn at noon and low sun. The sign is easier to read as the lane straightens. Low sun makes the woodlot threshold distinct. The private entrance still has a small sign and a partly screened fence. Field color, some blunt vegetation boundaries and the gravel-to-asphalt outline at the T still read as development art. Shadows and crowns persisted in the sampled approaches. No VSM overflow was reported by the acceptance checks. Inter-frame shadow motion and LOD changes still need a controller pass.

Motion5 repeated the active route 9 run with -MapCShots. In the 20 mph stills I saw faint trailing on the mirror edge and display. The synchronous screenshot run dropped 151 simulation steps at its five captures (0, 55, 110, 165, 220 m) with a maximum 990 ms frame. This run cannot establish normal pacing. It is excluded from the four no-capture measurements. Keep the existing render settings and evaluate at normal speed without capture before deciding on further camera work.

The personal development launch loaded MapC03 layer 4, all 17 site records and 5,085 hay vertices. EngineVoice reported local recording 1, V2 enabled 1 and 20 loops. All six impact layers reported no fallback. The process was responsive. Hardware input, subjective sound, real-time visual transitions, sightline recognition and rider approval remain Tyler's checks. No installer, package, default shortcut or public release changed.
