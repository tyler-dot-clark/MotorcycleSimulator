# Boathouse Lane · ArtLab 01

Tyler Clark reviews this Phase 4.2 experiment. See the [decision check](BOATHOUSE_LIVING_LANDSCAPE.md#artlab-comparison--phase-42-decision-check) and [surface control](CANOE_LANDING_PADDLES_AND_BAIT.md). This does not advance the phase. The two private drafts, art project, profiles, recordings, bakes, screenshots and shortcuts stay local.

## Canoe Landing and full fields · Materials 01 follow-up

Tyler reviews this local Phase 4.2 correction. Make the gravel boundary readable from the saddle, keep the carry pedestrian and preserve the working fields and their access gaps. The turnaround stays at its surveyed diameter. The shop path and west carry meet the gravel separately. The former perimeter walk returns to grass, with a small worn area for the canoe racks.

Use QGIS Python to run `Tools/MapC/landing_fields.py KIT YARD07 NEW_OUTPUT` with the Canoe Landing R2 study directory and the untouched Yard07 deck. Run the Materials 01 B development ride with `-BoathouseCropTrial -LandingFields01`, pointing `-SaddleGap` at the new `Yard` and `-RoadSkin` at its sibling `Landing.bin`. To revert, restore the original Yard07 and Land12 skin together and omit `-LandingFields01`. The frontage-only trial below remains the control.

The final 12.93 m of FC-0063 use pad gravel on 52 existing triangles. Geometry and recovery ownership stay unchanged. Generation checks the seal against contact, checks both path cores and rejects residual loop clearance. If the source survey changes, regenerate and inspect the outputs before updating the input checks in Farm3ESurface and BoathouseCrops.

All 2,693 POINT and 6,616 BEND segments use the existing generated corn and cotton variants in batches. The noon review recorded 43,024 corn and 119,073 cotton plants. For comparison, look along the rows beyond 32 m, enter the landing, turn and look toward the shop. The accelerated route 3 missed-turn ride passed on the revised contact data before the final path finish. Final verification covered 11 rider views and a byte-identical rebake. Real-time field performance and controller review remain open.

## Reproduce the control

Use UE 5.9 Win64 Development Editor. This test needs the owner's existing Land11 Yard07, Land12 Turn, LandingSurfaces0 profile and separate sibling MotoSim_ArtLab project. A clean checkout alone cannot run it.

```powershell
./Tools/VerifyFireTowerM5.ps1 -Stage Build
./Tools/MapC/RidePaddles.ps1 -CheckOnly -SurfaceSkin Saved/Land12/Turn/Landing.bin
./Tools/MapC/RideArtLab.ps1
./Tools/MapC/RideArtLab.ps1 -CheckOnly
```

The generator checks the exact Surface.json and its file hashes, the accepted Landing.bin, material packages, lab map, compiled module, audio bank, launcher hashes, graphics seed and all three link destinations. It creates missing links and refuses unexpected existing ones. Preserve the seed for the entire comparison. For a different seed or launcher revision, archive the experiment intact before provisioning a fresh one. Do not reuse a prior ride's writable profile.

Open one shortcut at a time in `Saved/ArtLab01/Rides`. A is the previous **Land12 cleanup B**, not the older Land08 control. B adds only `-BoathouseCropTrial` to the same ride. Both use the same Editor game executable, FlintBend, ManualRide, Motor Works departure, 1080p fullscreen, live mirrors, personal V2 audio and normal controller bindings. The console-free helper verifies the manifest digest and each copied file. Each session stores its own settings under `Saved/ArtLab01/Sessions`. Start at fixed noon. Normal time controls still work during that ride. Exit and relaunch to reset settings. No additional time or quick-look links.

## Where to look

Cross Landing Road from Workshop Drive, follow the paved left bend to GRAVEL / NO OUTLET and take the right. After the wooded dip and red barn, look left across the pale grass. Near Farm Lane station 540–552 m, look for dark wedges at the heads of the cotton rows in A. In B look for a broken green line with small bright tips. At the turn look slightly right through the far gate for corn. Turn on the public pad before the private tracks. Look right on the way back.

The fields are set back. Cotton reads more readily than the corn partly obscured by gate posts and trees. Most of the change is a narrow strip at 1080p. Inspect native pixels and use the four field camera views to judge shape. Those are camera positions only. They do not grant access, set recovery anchors or move any field. No farm, gate, road, grade or landscaping was relocated for visibility.

## Trial boundaries

`BoathouseCrops.inl` is compiled for Development Editor only. It checks the opt-in flag, pilot, showcase, parking and margin flags, and CRCs of the field paths, Paddles data and road skin. A different bake needs a fresh survey. These checks complement the launcher generator's SHA-256 manifest checks. They are not a general GIS classifier.

| Field · code | Row heads | Replaced segments | Instances | Digest | Selected band bounds in east and south metres |
| --- | ---: | ---: | ---: | --- | --- |
| BEND cotton · 1 | 22 | 132 | 2,376 | `9d046a39` | −6319.32 … −6222.97, 6435.24 … 6506.61 |
| POINT corn · 2 | 26 | 131 | 2,050 | `0575e422` | −6172.23 … −6079.04, 6194.82 … 6247.90 |

Bounds describe source segments, excluding horizontal leaf spread. Select short frontages by row origin, walk whole segments up to 32 m in, and keep all other ribs intact. Stagger three cotton or two corn drills across each band with a private stream seeded from crop and local millimetres. Probe each root against Ground. Hash the resulting root, variant, yaw and scale. Per-crop coverage is committed only after successful placement. Bad ground or art retains the original for that crop. Three original mesh variants per species use the existing two-sided foliage path. No new collision, tire surface, navigation, shadow casters or changes to the physics clock. The existing foliage fade uses nominal 440–640 m distances with quality scaling. At extreme distances the trial samples fade out, without a second overlapping strip. The original bands behind and beside each sample are still visible from some inspection angles.

## One optional corn mesh

For a **local** trial only, append `-BoathouseCornMesh=/Game/Folder/Name.Name` alongside the trial flag. This resolves in MotorcycleSimulator, never across projects. Use a single static plant with valid materials, centimetres, +Z up, +X forward, root pivot at bottom centre, no embedded soil or interaction logic. The adapter recentres the XY bounds, sets minimum Z 2 cm into the bed, fits axes independently to 105 × 105 × 210 cm, then applies the usual per-plant variation. Review nonuniform scaling and LODs. The replacement uses its own materials and LODs, without the procedural leaf fade contract. Inspect roots, animation bounds, cutouts and cost before acceptance. Do not import marketplace art into this repository without an approved destination and license review.

Exit, change the extra argument in an isolated test command and restart. Removing the mesh argument restores the original trial plants. Removing the trial flag restores all strips. No launchers need to change. The lab's private first-import guide covers dependencies, Git checks and a separate test migration.

## Reproduce the evidence

Use separate, fresh labels for repeats. Run one Unreal process at a time. The `verify.ps1` harness copies personal audio settings and graphics under private per-test directories. All labels below are under `Saved/SaddleGap01/Checks` and `Saved/SaddleGap01/Runs`. In the latter, look for `run.log`, `Saved/Screenshots/WindowsEditor`, device.csv and `Saved/MapCLap_4_*.csv`. This is an Editor comparison, not a cooked release.

```powershell
$run='./Tools/SaddleGap/verify.ps1'
$p=@{Personal=$true; Data='Saved/Land11/Yard07'}
$a='-DisablePython -PaddlesParking -PaddlesMargins -RoadSkin="'+(Resolve-Path Saved/Land12/Turn/Landing.bin).Path+'"'
$b=$a+' -BoathouseCropTrial'
& $run @p -Runs Check4-12-Down -Extra "$a -MapCCheck" -Label RepeatCheckA
& $run @p -Runs Check4-12-Down -Extra "$b -MapCCheck -CarryCheck -WaterCheck -PaddlesCheck -PaddlesLock" -Label RepeatCheck
foreach ($v in 'A','B') {
    $flags=if ($v -eq 'A') {$a} else {$b}
    foreach ($hr in 12,18,22) {
        & $run @p -Runs "Views4-$hr-Down" -Extra "$flags -CropViews" -Label "RepeatLow$hr$v"
        & $run @p -Runs "Views4-$hr-Down" -Extra "$flags -CropViews -CropHigh" -Label "RepeatHigh$hr$v"
    }
    & $run @p -Runs Check4-18-Down -Extra "$flags -MapCDrive -MapCRoute=5" -Label "RepeatBack$v"
    & $run @p -Runs Check4-12-Down -Extra "$flags -MapCDrive -MapCRoute=4 -MapCShots -RiverPass" -Label "RepeatFilm$v"
}
& $run @p -Runs Views4-12-Down -Extra "$b -CropViews -BoathouseCornMesh=/Engine/BasicShapes/Sphere.Sphere" -Label RepeatMesh
& $run @p -Runs Views4-12-Down -Extra "$b -CropViews -BoathouseCornMesh=/Game/Local/Absent.Absent" -Label RepeatMissing
foreach ($id in 'A00','B00','A01','B01','B02','A02','A03','B03') {
    $flags=if ($id.StartsWith('A')) {$a} else {$b}
    & $run @p -Runs Check4-12-Down -Extra "$flags -MapCDrive -MapCRoute=4 -MapCReal" -Label "Repeat$id"
}
python -B -m unittest discover -s Tools/SaddleGap -p 'test_*pacing.py'
python -B Tools/SaddleGap/artlab_pacing.py --prefix Repeat --output Saved/ArtLab01/Repeat.json
```

The Route 4 auditor reuses frame_pacing's percentile and simulation accounting code. It does not relax the Route 3 checker. Verify all six signed legs, station continuity through the pad, return to the start, matching CSV and sample count, normal rendering, personal audio, identical settings, no diagnostic flags, successful process and test, stable trial placements and complete step ledger. A timing miss is still a miss if navigation succeeded. Check the JSON issues array per run.

## Verification on the review PC

Base `c400c8a`, timing and camera tests `03c4ec2`, simulator source `44cb0a4`, launcher workflow `896cf7d`. UE 5.9 Development Editor Win64, D3D12, RTX 3070. Final incremental build ran four actions including C++ compile and DLL link. The installed compiler was not the preferred version and Unreal flagged the bundled Fab ToolsetRegistry dependency. No third-party software or assets were added.

- The first build rejected pointer inference from a static mesh TObjectPtr. An explicit static mesh pointer fixed it. The initial ALNoonA view test requested recovery in the turn exclusion. For the turn only, the test now stages a parked camera witness on the actual surveyed surface without requesting that recovery. Both production recovery and ordinary poses keep their normal rules. The failed run is excluded and retained.
- All three links launched individually, reached responsive windows and exited normally. Repeated B then A after the final build. Same 145 cm manual helmet, 90° FOV, start position, personal Audio V2 with 20 loops, 576 × 176 live mirrors at 30 Hz and fixed noon. The A launch arguments match the existing Motor Works Land12 link after normalizing quoting, independent UserDir and explicit 1080p. Both used 9,538 crop vertices, 9,522 rendered margin cuts and 488 Kickstand faces. Original Land12 links validated read-only. No write to that profile was needed.
- ALCheckA passed 21,128 checks. ALCheck passed 31,352 with four recoveries, two crossings, shoulder, junction and three releases, both carry passes, 1,650 public width probes, 2,401 lane probes, 4,292 trailer poses, 248,936 support probes and both steering locks. Zero failures. ALFarm B passed 48,263 checks on the powered 3,005.43 m six-leg route with the public turn and return. ALBack and ALBackA each passed 73,521 on the alternate 4,332.95 m twelve-leg golden-hour loop. Powered checks require both contact patches, no grass, no fall or stall and the engine running.
- ALDay, ALSunHigh, ALGold, ALGoldHigh, ALNight and ALHigh each have A/B suffixes. All 12 sets passed 243 checks each, 14 matched 1080p views per set with mirrors. ALMesh and ALMissing each passed 243 more. The sphere appeared in place of the corn with identical root digest. Missing art restored the triangular corn silhouettes while preserving the cotton. New groups appeared only for opted-in crops. Repeated B produced the same counts and digests. A restored the old path.
- ALFilmA and ALFilmB each passed 53,921 checks with 2,359 frames across approach, turn and return (715, 899 and 745). All logged sample times, road stations, directions, speeds, helmet positions, yaw and head values matched at log precision. Live mirror update frames can differ. Inspected selected moving pairs and native still details. No obvious new holes, floating roots, obstructed signs, abrupt crop change or strip overlap in that sample. The strips outside the test stay stylized. Night primarily tests gates and headlight sightlines. Subtle shimmer and subjective readability remain for a controller ride. Captured and accelerated runs have no timing score.
- The eight Python pacing tests passed, including rejection of wrong routes and incomplete accounting. Launch validation checks the existing profile and V2 session. Powered runs confirmed the recorded layer active. A physical controller, subjective audio, different GPUs, future Fab assets and cooked distribution were outside automated validation.

## Route 4 real-time results

Two warmups (00), then AB, BA, AB. Every ride passed the log and CSV audit, with 3,005.43 m completed, six legs, public pad and return, real=1, shots=0, no failed checks and reconciled ledgers. No captures, extra frame profiler or traces in the scores. Values are nearest-rank wall intervals in milliseconds. Discards are initialization / warm / driving at 120 Hz, with the original eight-step cap. Initialization discards precede the timed ride. Memory is peak process physical MiB and separately sampled whole-device GPU MiB. Warnings are shadow / streaming counts.

| Label | Intervals | p95 | p99 | Max | >16.67 | >100 | Discards | Process | GPU | Warnings |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| ALA00 | 48,363 | 11.317 | 12.568 | 17.253 | 1 | 0 | 40/0/0 | 3859.3 | 3928 | 0/0 |
| ALB00 | 48,094 | 11.199 | 12.350 | 20.699 | 2 | 0 | 47/0/0 | 3866.0 | 3764 | 0/0 |
| ALA01 | 48,032 | 11.249 | 12.261 | 30.715 | 2 | 0 | 40/0/0 | 3849.7 | 3947 | 0/0 |
| ALB01 | 48,402 | 10.849 | 11.921 | 16.894 | 1 | 0 | 41/0/0 | 3883.6 | 3955 | 0/0 |
| ALB02 | 48,241 | 11.103 | 12.272 | 24.525 | 4 | 0 | 39/0/0 | 3880.9 | 3955 | 0/0 |
| ALA02 | 48,285 | 11.376 | 12.508 | 23.094 | 1 | 0 | 39/0/0 | 3878.7 | 3763 | 0/0 |
| ALA03 | 48,234 | 11.522 | 12.627 | 22.939 | 10 | 0 | 44/0/0 | 3833.6 | 3923 | 0/0 |
| ALB03 | 48,516 | 10.971 | 12.060 | 16.624 | 0 | 0 | 40/0/0 | 3855.5 | 3924 | 0/0 |

All six scored p99 values were below 16.67 ms. Across 289,710 scored intervals, 18 exceeded 16.67 ms, none exceeded 100 ms and none cost a driving step. The median of the three ride p99s was 12.508 ms in A and 12.060 ms in B. No material regression detected on this PC. This small sample cannot establish a speedup or predict the cost of imported meshes. Local per-run evidence and ledgers are in `Saved/ArtLab01/Pacing.json`. No change to review scope or roadmap.
