# Boathouse Lane • local riding review

Tyler reviews this development experiment. Base **03d53b3** on **codex/saddle-gap-rendering**. It started with three untracked owner documents and no tracked changes. The original files stayed in place. No change to the default county, sprint, owner launchers or shared vehicle model. P7 and R7 are review directories for two alternative bakes. They cannot coexist in one ride.

## Take a short ride

Use Windows PowerShell from the project root after the local editor build.

~~~powershell
powershell -NoProfile -ExecutionPolicy Bypass -File Tools\MapC\RidePilot.ps1
~~~

The command verifies the revision manifest and starts the manual MT-07 at Motor Works. It reads the local Motor Works audio and settings into a separate review profile on first use. Close the ride before comparing the proposal with the same command plus **-Data Saved\Land01\P7**. The existing Motor Works shortcut remains C1. These are Unreal Development Editor game sessions. There is no packaged release or added shortcut.

Ride about 320 m up Workshop Drive. Cross Landing Road and take the road slightly right of straight ahead. Follow Boathouse Lane as it bends left. After about 600 m on the pavement, turn right onto gravel at the GRAVEL / NO OUTLET sign. Look left for the older home and oak break, then right for the later home. The red barn and its working entrance are on the left beyond the rise. Turn around on the wide gravel circle before the two private field tracks. Turn left back onto pavement and return across Landing Road to the workshop. The direct round trip is about 3 km. Judge whether the return is recognizable without prompts. The optional water detour starts west along Landing Road and continues onto Canoe Approach.

The Design philosophy section **Give every road a reason to exist** informed the decision to reserve a public turn before the private fork. The World Bible entries **Flint County Motor Works** and **Canoe Landing** preserve the warehouse yard and seasonal river business as distinct places with separate dead ends. The carry west from the landing includes a timber crossing over drainage 11. It is a visual reservation. There is no pedestrian or vehicle bridge simulation. The homes, clearing history and gate treatments are proposals. See [world direction](WORLD_DIRECTION.md) for draft versions and the decision check, [access](BOATHOUSE_ACCESS.md) for six paths and changed identities, and [land](BOATHOUSE_LAND.md) for retirement and pattern tests.

## Engineering record

- The Groundwork roads, terrain, fitted road triangles, verge records and C1 settings remain read-only. The package supplies versioned site, patch, work and entrance geometry. Select exactly one case. Keep the three old fields, their edges and openings retired only here. No Highway 155, navigation overlays or private route credit.
- The bake adds a junction on a measured vertex of FC-0062. Preserve the old axes and vertical profiles. The eastern child gets an appended station interval so other roads retain their addresses. The shared gravel surface is 5 m wide. The 12 m radius turnaround is centered about 18 m before the fork. The drives are 3.4 m wide, the work paths 4 m. Fit aprons to the measured asphalt tangent, grade the lane and feather earthworks into the same mesh used for display, tire probes and collision. Grade the court with the barn and start easing onto equipment turns before the gates. Crossfall here is a grading proposal, not proof of drainage performance.
- C1 still uses its original triangulator. In the pilot, adding samples can change Delaunay diagonals even on distant unchanged grid squares. Preserve old triangulation outside connected insertion cavities bounded by common edges. Check winding, coverage, closure, original axes and all 16,073 retained road, junction and pad triangles in identical order. Both cases match the original top coordinates byte for byte. Their SHA-256 begins 89ed54ad1942e88a. Pads, closures, banks, rails, and the river table match too.
- Groundwork's supplied verge records have a byte at offset 10 of a 44-byte record. Its original upstream writer is unavailable. Reject out-of-range selection before reading. Only after that step does the adapter append the two edges. MapC02 records the slot, unsigned source number and stable segment label in SegmentKeys.txt. The FaceInfo writer emits four 32-bit values, with a checked local slot for the first. Runtime narrows only valid local slots 1–255 into contact tags. Zero is outside road identity. Source zero and 4294967295 are reserved. Route and segment lineage live in Access.json. Public edge names use the source number. Tire address, active segment, surface generation and reset use the local slot. PlaceKeys.txt resolves pads through their sole incident edge. MapC01 still reads without sidecars using the explicit old aliases.
- The source numbers 256 and 257 are regional proof values. The experiment does not increase simultaneous capacity beyond 255 segments or retrofit the upstream writer. Before connecting regions, version that writer, record a county registry and translate durable identities per loaded region with an ownership epoch. Resolve saved attachments and cross-region handoffs before reuse of any slot. Do not persist temporary indices as world identity.
- Twelve regular and twelve perturbed synthetic grid centers warned. Adjacent rectangles and legitimate internal orchard rows passed. The three current agricultural uses fall below the warning floor. Review the overhead and helmet captures independently. The C1 experiment does not consume the old agricultural vectors or a live atlas. The former preview producer cannot be reconstructed from this checkout. Future map and distance products need the same replacement layer before approval.

## Reproduce in a fresh workspace

Use QGIS Python with the dependencies in [regional surface](../Tools/MapC/REGION.md), including Pillow. Set $q to its installed python-qgis-ltr.bat path. Extract the immutable package into the ignored directory below. Use a fresh output root if review results already exist.

~~~powershell
$p = 'Saved/Land01/Flint-County-Codex'
$d = 'Saved/SaddleGap01/Flint County'
$o = 'Saved/Land01'
foreach ($check in 'pilot','access','pattern') { & $q -B "$p/checks/check_$check.py" }
& $q -B Tools/MapC/network.py $d "$o/Network"
& $q -B Tools/MapC/test_network.py "$o/Network/network.json" 'Saved/SaddleGap01/Overnight01/Brief/First-Loop'
& $q -B Tools/MapC/region.py $d Tools/MapC/motorworks.json "$o/Control"
& $q -B Tools/MapC/check_region.py $d "$o/Control"
& $q -B Tools/MapC/test_access.py $p $d "$o/Access"
& $q -B Tools/MapC/pilot.py $p $d "$o/Control" "$o/P7" proposal
& $q -B Tools/MapC/pilot.py $p $d "$o/Control" "$o/R7" revision
& $q -B Tools/MapC/pilot.py $p $d "$o/Control" "$o/Repeat7" revision
& $q -B Tools/MapC/pilot.py $p $d "$o/Control" "$o/Shuffle7" revision --shuffle
& $q -B Tools/MapC/pilot.py $p $d "$o/Control" "$o/Wide7" revision --id-fixture
& $q -B Tools/MapC/test_pilot.py $p "$o/Control" "$o/P7" "$o/R7" "$o/Repeat7" "$o/Shuffle7" "$o/Wide7"
& $q -B Tools/MapC/test_landscape.py $p "$o/Control" "$o/Review7" --variant "$o/P7" --variant "$o/R7"
~~~


## Evidence • December 23, 2026

Local evidence lives under Saved/Land01 and Saved/SaddleGap01. The supplied checks passed on immutable inputs, including eight expected negative cases and 98 pattern-review centers among 1,526 legacy records. The original test_network.py fixture passed without edits, with 359 contacts, 747 movements and the original network digest starting 4eac4535. C1 regenerated byte-for-byte, including 14,066 firm tops and 6,891 lips. The project access suite rejected 30 bad inputs. The two bakes retained 71 semantic IDs. Eighteen digests changed. See Access/changes.json for bounds, rejected cases and hashes. Both independent revision replays matched every one of the 23 delivered files, including the reversed record order test. The submission ZIP remains local and is needed to regenerate the pilot.

**Connected in plan** for both homes, barn, hay, corn and cotton, six of six twice. **Terrain fitted** for all seven connected chains. Measured7.json gives peak absolute longitudinal grade, crossfall and adjacent grade change from tire-mesh interpolation at roughly one metre intervals and offsets 35 cm inside the nominal edges. The revised public center reaches 10.666%, with 0.963% peak sampled crossfall. The steepest work chain reaches 9.609%. Overall both cases remain within the 12%, 8% and 10 percentage point import screens. These are not civil standards. The control points and lane samples do not guarantee every intervening triangle or a swept vehicle path. The work-yard turn originally intruded into the barn foundation. Grading them together reduced the sampled footing spread from 825 mm to less than 1 mm. The older house stays within 16 mm.

**Runtime checked** on UE 5.9, MotorcycleSimulatorEditor Win64 Development. Use Tools/VerifyFireTowerM5.ps1 -Stage Build. The compiler warned that Visual Studio 14.52 was not preferred. Build 140007 ran eight actions. The final development verification build 140815 ran four after the last timing and parked-camera fixture changes. Runtime source checkpoint 62976dc includes the tested ride. Earlier checks below are identified separately by local run labels. The two final fixture changes do not affect the ride.

Use Tools/SaddleGap/verify.ps1 from PowerShell, one run at a time. Give each command a distinct -Label. The runner saves per-session manifests under Checks and profiles, logs, images and CSVs under Runs. Run labels below are suffixes. Personal tests use isolated copies. All other automated laps use the runner's offscreen profile.

~~~powershell
$test = 'Tools/SaddleGap/verify.ps1'
& $test -Runs Check4-18-Down -Data "$o/R7" -Extra '-MapCCheck' -Label Check
& $test -Runs Check4-18-Down -Data "$o/Wide7" -Extra '-MapCCheck -WideProof' -Label Keys
& $test -Runs Check4-18-Down -Data "$o/R7" -Extra '-MapCDrive -MapCRoute=4 -MapCShots' -Label Fork
& $test -Runs Check4-18-Down -Data "$o/R7" -Extra '-MapCDrive -MapCRoute=5' -Label Reverse
& $test -Runs Check4-12-Down -Data "$o/R7" -Extra '-MapCDrive -MapCRoute=3' -Label Water
& $test -Runs Film4-22-Down -Data "$o/R7" -Extra '-SaddleNight' -Personal -Label Dark
& $test -Runs Film4-22-Down -Data "$o/R7" -Extra '-SaddleNight -FarmNightReturn' -Personal -Label Return
foreach ($name in 'Control','P7','R7') {
    & $test -Runs Check4-12-Down -Data "$o/$name" -Extra '-MapCDrive -MapCRoute=6 -MapCReal' -Personal -Label "Pace$name"
    & $test -Runs Views4-12-Down -Data "$o/$name" -Extra '-LandViews -LandPace' -Personal -Label "Views$name"
}
~~~

| Local run | Observation |
| --- | --- |
| LegacyC / LegacySG | Earlier control build 134957. Original MapC01 passed 6,250 checks. Saddle R07 passed 43,846 including six courses and six recoveries. |
| Proposal7 / Review7 | Build 140007. 21,236 / 21,128 checks passed. 2,401 lane probes and 1,650 width samples each. All 10,517 / 10,410 private loose face centers had 0.66 grip and no public route or reset authority. Wrong turns were probed geometrically. No powered tractor test. |
| Review7 | 804 tire pairs, 279 straddling cells, 459 collision rays, maximum 0.0095 mm height discrepancy. Four crash recoveries in both directions across two seams. Loose shoulder excursion, junction stop, clutch restart and Home at Workshop Drive 323.5405 m. Contact cell 1805 released and rebuilt 9,085,036 bytes, generation 1 to 2. Stale recovery was rejected. Cells 1905 and 1906 passed the same cycle. These are contact resources, not a full graphics streaming benchmark. |
| Identity7 | Build 140322. 21,132 checks passed. Simultaneous source IDs 1, 255, 256, 257 resolved to contact slots 20, 21, 201, 202. Probe, edge, reset and cell checks passed. Invalid and reserved keys were separately rejected offline. |
| Lane7 / Other7 / Pier7 | Build 140322. 3,005.43 m, 4,332.95 m and 3,252.81 m powered accelerated rides, including both turns, turnaround and water return. 48,263 / 73,521 / 57,857 checks passed. Maximum tracking errors 0.413, 0.529 and 0.408 m. No dropped simulation steps. |
| Beams7 / HomeNight | Outbound build 140007 and return build 140322. Each set has six triplets with off, low and high at fixed 22:00. Tools/SaddleGap/night_metric.py with the R7 surface, run folder, CSV path and --poses 6 reported 17/18 and 18/18 bands. Outbound at 483 m the far mask contained only 78 eligible pixels. No coverage is unresolved. The existing thresholds were kept. |

### Matched driving measurements

RTX 3070, 1920 × 1080, daylight, full scene, TSR, live personal test profile with V2 recorded layer active. Build 140815 at 62976dc. Travel from original FC-0062 station 305 toward 40 past both T locations. Approximately 264 m in 34 s, 9.03 m/s peak. No discarded simulation steps or reported VSM overflow. These are short comparisons at one speed, with no change to rendering settings.

| Run | Frames timed | Average FPS | Median ms | p95 ms | p99 ms | Maximum ms | Frames over 16.67 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| MatchedC • C1 | 4,781 | 140.5 | 6.824 | 9.701 | 10.689 | 12.542 | 0 |
| MatchedP • proposal | 4,695 | 137.9 | 6.801 | 10.294 | 11.285 | 35.742 | 2 |
| MatchedR • moved | 4,710 | 138.4 | 6.889 | 10.064 | 11.001 | 14.169 | 0 |

Both proposal outliers coincided with render-thread spikes, at startup and 155 m along the test. Root cause is unknown. A successful short run does not establish sustained county-scale frame pacing. Earlier failures are retained. RLSeam caught 90 recovery failures from local versus network station origins. RunBase, RunMoved and RunProposed sampled before a 120 Hz step at reset. The matched test now establishes supported contact at rest before timing. All changes to test driving remain outside player control.



### Visual and launch review

FinalRide on build 140815 completed the P7 direct return in 2,912.12 m, including the pad and all six legs, with 47,055 passing checks. Base5, FinalP and FinalR provide the same four FC-0062 viewpoints at noon plus diagnostic views. The first control set used the earlier 134957 build. The first four poses stayed fixed. The oblique shots are deliberately rotated parked views, not steering tests. At low sun Lane7 recorded 55 accelerated third-person samples. These show the barn, crop edges and the gravel return. They are unsuitable for judging camera lag. No obvious persistent cockpit double image or alternating hedge grid was visible in the inspected stills. The long east drive and pale open ground need art review, including the readability of the small approach sign at speed. Still frames cannot rule out transient ghosting or foliage pops.

Private evidence in Saved/Land01 includes Review7/Boathouse.png, Review7/Helmet.jpg, Review7/ByStop.json, Review7/Evidence.json, Measured7.json, Beams7.csv, HomeNight.csv and Lane7.jpg. Contributor.zip was used to check the guidance without either private draft. Both pointers and the tracked conflict, decision and scope guidance resolved. Only the shared guidance belongs in the repository.

The ordinary RidePilot.ps1 command started R7 on Workshop Drive in the outbound direction. The new private profile loaded both pads, 21 site records, 9,538 crop vertices, the recorded engine, Audio V2 and 20 loops. This is a startup verification. Physical controls, subjective sound, collisions with every proxy, tractor clearance, drainage and long-duration performance have no manual sign-off. Before extending to Old Mill Creek, run one slow no-HUD discovery ride each way and sweep an agreed tractor and towed implement through the barn-to-hay turn. A loaded turn must clear the barn, posts, gate, drainage and crop edge in both layouts without moving fixed buildings.
