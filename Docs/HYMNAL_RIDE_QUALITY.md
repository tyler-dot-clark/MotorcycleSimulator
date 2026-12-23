# Hymnal Lane • pavement and rider comparison

Tyler is the reviewer. Local MapC03 experiment on `codex/saddle-gap-rendering`, using [the accepted H5 ride](BELLFLOWER_R2.md) at `3cc0ade`. No change to the default ride or the active sprint.

## Try the two rides

From the project root with UE 5.9 Development Editor built, run one at a time.

~~~powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File Tools/MapC/RideHymnalQuality.ps1 -Original
powershell.exe -NoProfile -ExecutionPolicy Bypass -File Tools/MapC/RideHymnalQuality.ps1
~~~

The first command selects A (H5), the second B (Edges). Add `-CheckOnly` to verify inputs without launching. Both compare the manual MT-07 with the **same** separate LocalBuilds/HymnalQuality profile, seeded once from HymnalLaneR2 or, on a fresh setup, MotorWorksC1. The first H5 launcher and profile stay intact. Local A/B shortcuts and Review.html live under Saved/Land03. Existing settings, recordings and evidence stay on the machine.

Turn right off Bellflower at the no-outlet sign about 155 m after spawning. Try a steady indicated 20 mph on the straighter part of the lane. In each ride, pass the second driveway on the right, then follow the middle of the open bend beyond the third house. Compare the farm entrance on the return after turning in the public bulb. Watch for a small pitch kick and a rapid series of bumps. Keep your speed and line similar. The two experiments use the original height profile, so natural rise, crossfall and rider motion remain.

The direct script launch loaded the revised manual ride, all 17 sites, local engine recording and V2, and six impact layers without fallback. The first hidden PowerShell shortcut attempt did not start Unreal. The two local links now target UnrealEditor.exe directly. I verified the saved target, arguments and window style against the live launch, changing only the data directory for A and omitting the one-time log name for both. They skip the script preflight and session guard. Close one ride before starting the other. The final shortcuts were not independently double-clicked during the live ride.

## What changed

* H5 had samples on either side of the crown. Some triangles bridged its apex. Separately, a private grading pass extended into the chip seal. A third issue was the faceted seal boundary. Even with the two height fixes, 1 cm inside/outside probes could still find the wrong material.
* The optional generator splits each surveyed chord into quarters, keeping the knots. The two edge lines intersect neighboring offsets at the specified 2.65 m half-width. The ordinary cross section ends before the T flare and turning bulb. Near each new line the stitcher clears a narrow strip, retriangulates locally and keeps unchanged diagonals. The bake rejects missing or one-sided spans. There are 2,148 crown spans and 2,064 spans per side. The active and held bakes receive the same topology.
* Private grading now uses the saved public section coordinates. Its influence starts at zero at the seal and increases smoothly to full over 2 m. Existing gravel, shoulder and public identity rules still apply. Only the generated surface and derived data changed. The renderer, collision and tire lookup still consume the same deck. Rider motion, camera, suspension, wheelbase and commands are unchanged in gameplay.
* The *Design philosophy* section **Give every road a reason to exist** informed the decision to retain the public turn before private tracks. The *World Bible* section **Mill Creek First Baptist** informed the household access checks. The cottage, old oak and later homes keep their original spacing, silhouettes and locations. No new route or crossing was opened.

## Reproduce the export

Use QGIS Python with NumPy, SciPy, GDAL and Shapely 2. Work in fresh output directories. Use the owner's Groundwork and Working Land R2 trees. The R2 package and the supplied Hymnal-Ride-Quality diagnostic remain local. No changes to the supplied reference.

~~~powershell
$q='python-qgis-ltr.bat'
$d='Saved/SaddleGap01/Flint County'
$p='Saved/Land02/Flint-County-Working-Land-R2'
$a='Saved/Land02/H5'
$r='Saved/Land03'
$probe="$r/Hymnal-Ride-Quality/HymnalRideCheck.py"
foreach ($task in 'check_trial','pattern','verify') { & $q -B "$p/Source/$task.py" }
& $q -B Tools/MapC/hymnal.py $p $d "$r/Default"
& $q -B Tools/MapC/hymnal.py $p $d "$r/Crown" --crown
& $q -B Tools/MapC/hymnal.py $p $d "$r/Protect" --protect
& $q -B Tools/MapC/hymnal.py $p $d "$r/Both" --crown --protect
& $q -B Tools/MapC/hymnal.py $p $d "$r/Edges" --crown --protect --edges
& $q -B Tools/MapC/hymnal.py $p $d "$r/EdgesHold" --crown --protect --edges --off
& $q -B Tools/MapC/hymnal.py $p $d "$r/EdgesShuffle" --crown --protect --edges --shuffle
& $q -B $probe $a "$r/Edges"
& $q -B $probe "$r/Crown" "$r/Protect"
& $q -B $probe "$r/Both"
& $q -B Tools/MapC/test_hymnal.py $p $d Saved/Land01 "$r/Edges" "$r/EdgesHold" "$r/EdgesShuffle"
& $q -B Tools/MapC/test_hymnal_places.py $p "$r/Edges"
& $q -B Tools/MapC/test_pilot.py Saved/Land01/Flint-County-Codex Saved/Land01/Control Saved/Land01/P7 Saved/Land01/R7 Saved/Land01/Repeat7 Saved/Land01/Shuffle7 Saved/Land01/Wide7
& $q -B Tools/MapC/test_ride_quality.py $a "$r/Edges"
& $q -B Tools/MapC/ride_surface.py "$r/Edges" --segment TR-07 --start 24 --end 527 --crossfall .016 --material 4
~~~

H5 surface SHA-256 `976b74ddf12334f125f96aea2949f20bc4701cb735e2c83f78706f8cedb16ea1`. Candidate `6c2c57a8ba167c1e06fee9ce89f4000c2a76af9d0da72b2e04020fac45212132`. A different triangulator may choose different diagonals. Reverify before changing the launcher pins.

## Export evidence

The supplied checker measured 25,151 stations at 2 cm spacing over the ordinary lane (24–527 m from the T), 15 tracks and a 1.40 m horizontal tangent chord. Outer entries are maxima across tracks with offsets from 0.60 through 2.10 m on either side. Values are absolute. The experimental predictions reproduced on Windows H5, including −3.983 mm at 318.38 m. Values printed as 0.000 mm are below the displayed precision.

| Surface | Center peak / p95 mm | Outer peak / worst p95 mm | Center bend peak mm | Second drive at +1.25 m, peak mm |
|---|---:|---:|---:|---:|
| Original H5 | 5.621 / 4.262 | 19.924 / 2.124 | 5.046 | 10.121 |
| Crown only | 0.040 / 0.000 | 19.924 / 2.124 | 0.000 | 10.121 |
| Protect only | 5.500 / 4.250 | 0.088 / 0.011 | 5.046 | 0.009 |
| Both | 0.000 / 0.000 | 0.039 / 0.011 | 0.000 | 0.009 |
| Edges | 0.000 / 0.000 | 0.039 / 0.011 | 0.000 | 0.009 |

Center chord peak / p95 fell from 0.20843° / 0.13341° to 0.00001° / 0.00000°. Worst outer peak / p95 fell from 0.60908° / 0.14510° to 0.00157° / 0.00063°.

**Reusable check.** Supply a segment key without the `segment:` prefix, local start/end, fractional crossfall, material ID, optionally `--wheelbase` and `--offsets` to ride_surface.py. It reads Roads.txt and SegmentKeys.txt and samples the exported faces without rebuilding them. For a simple symmetric crowned lane it checks the actual ridge breakpoints, mirrored lines and a sinusoidal crossing. Use separate fixtures for special profiles, tapers, junctions and turnarounds. The study limits are 0.001 mm on the surveyed ridge, 0.5/0.1 mm peak/p95 across tracks, 0.025/0.005° chord error and 0.60 mm peak error in rise over one wheelbase. They test fidelity to the design, not rider comfort.

**Local regression.** test_ride_quality.py with H5 as both arguments failed as required. The two-fix Both export still failed edge and apron checks. Edges passed. On 18 lines including ±2.50 m and a ±1.25 m weave, the worst line peak fell from 23.2614 to 0.0417 mm, and the worst wheel-span rise error from 18.3522 to 0.0413 mm. At actual triangle cuts the original maximum center dip was 5.73053 mm, slightly above the discrete sweep. All 7,709 candidate cut samples were within 0.001 mm. Material mismatches 1 cm either side of both edges fell from 1,269 to zero in 201,204 probes.

* T and bulb separately retained 6,404 and 3,752 supported wheel pairs. Peak path grades were 1.446% and 2.003%. The entire candidate has 151,415 vertices, 302,499 faces, no winding reversal, minimum area 0.0002338 m², minimum edge 3.46 mm and maximum longest-edge/altitude ratio 91.66 (H5 211.19). Maximum public slope stayed 4.914%.
* Three approaches at each of four drives and the farm gate reached 3.85 m beyond the seal. Peak grade was 6.58%, largest grade change 3.783 percentage points over one sample. All 15 showed a net 14.76–22.40 mm outward drop over the shoulder. HY1 retains a short local reverse grade up to 0.122%. These are geometric checks. Water flow and full private driving maneuvers were not simulated.
* Groundwork and source checks, R2 spatial and pattern checks, pilot replay, site fixtures, holds, ordering, visibility and access passed. The default bake reproduced all 21 H5 files and the shuffled candidate reproduced all 21 active files. Held sites stayed absent with matching XY and faces. 2,372 Bellflower strip faces, all surveyed axes, signs, rows, woodland placements and authority records stayed fixed. Distant triangle coordinates, materials, address data and cover matched H5 outside cell 2309. The held comparison still isolates each field leg. The local grading changes affect derived apron grade reports.

## Live test method

The incremental MotorcycleSimulatorEditor Win64 Development build executed four actions under UE 5.9 (compiler preference warning, succeeded). Only development verification code observes the motorcycle. MapCDrive uses the existing manual recorder at 120 Hz. The entering pose gives the patch positions, with the 1.40 m span projected using incoming pitch. Loads, wheel heave and relative pitch are the integrated state. Chassis and helmet transforms are read once per real frame after UpdateView. Separate buffers write RideSteps and RideFrames after the timed drive. MapCLap supplies wall intervals. The first two stationary contact-establishment steps are outside timing and the first recorded step has no recorded entering pose. All later patches are checked directly against the exported triangles.

The analyzer projects actual XY onto the finite TR-07 chords. This avoids a misleading interpolated address at the offset turnaround. The patch/approach label remains useful for route identity. Use the intended camber at actual wheel positions, including yaw and lean-induced line changes. No time filter or change to riding input was introduced. The optional `-MapCLine` only changes the automated test driver's target line.

~~~powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File Tools/VerifyFireTowerM5.ps1 -Stage Build
$test='Tools/SaddleGap/verify.ps1'
$folder='Saved/SaddleGap01/Runs'
# Use fresh labels and matching globs when repeating a set.
foreach ($tag in 'Before','After') {
    $data=if ($tag -eq 'Before') {$a} else {"$r/Edges"}
    foreach ($n in 7,8,9) {
        & $test -Data $data -Runs Check4-12 -Extra "-MapCDrive -MapCRoute=$n -MapCReal" -Label "Hymnal$n$tag" -Personal
    }
    & $test -Data $data -Runs Check4-12 -Extra '-MapCDrive -MapCRoute=7 -MapCReal -MapCLine' -Label "Hymnal7Cross$tag" -Personal
}
& $q -B Tools/MapC/ride_trace.py $a "$folder/*-Hymnal*Before" --csv "$r/Before.csv"
& $q -B Tools/MapC/ride_trace.py "$r/Edges" "$folder/*-Hymnal*After" --csv "$r/After.csv" --require-quality
& $test -Data "$r/Edges" -Runs Check4-12 -Extra '-MapCCheck' -Label QualityProbe
& $test -Data "$r/Edges" -Runs Check4-12 -Extra '-MapCDrive -MapCRoute=10' -Label QualityWest
& $test -Data "$r/EdgesHold" -Runs Check4-12 -Extra '-MapCDrive -MapCRoute=9 -MapCReal' -Label QualityHold -Personal
& $test -Data "$r/Edges" -Runs Views4-18 -Label QualityViews -Personal
& $test -Data "$r/Edges" -Runs Film4-22 -Extra '-SaddleNight' -Label QualityLight -Personal
$run=(Get-ChildItem "$folder/*-QualityLight" -Directory | Sort-Object Name | Select-Object -Last 1).FullName
& $q -B Tools/SaddleGap/night_metric.py "$r/Edges/Surface.bin" $run "$r/QualityLight.csv" --poses 6
foreach ($v in 'Control','P7','R7') {
    & $test -Data "Saved/Land01/$v" -Runs Check4-12-Down -Extra '-MapCCheck' -Label "QualityLegacy$v"
}
~~~

H5 ran 7, 8, 9, then the alternate line. The revised road ran the alternate line first, then 7, 8, 9. Tests ran one at a time. The powered comparisons used the same copied personal automation settings, DX12, 1920 × 1080, layer 4, noon, normal frame deltas and no screenshots. The 20-update batch is for untimed checks only. The menu and clock in a personal ride can differ from the fixed automation setup. A `--require-quality` run on H5 correctly failed the support and pitch limits. The analyzer also rejects missing or duplicated samples, frame misalignment and a mismatched contact mesh.

## Actual measurements

One process per drive. Wall times come from frame intervals. F/R are the min–max front and rear loads over the complete run, including launch. The route 9 control stayed on Bellflower. All measured passes used the same coupled motorcycle.

| Route | Surface | Fixed steps | Wall samples | p50 / p95 / p99 / max ms | >16.67 ms | Dropped | F / R load N |
|---|---|---:|---:|---:|---:|---:|---:|
| 7 | H5 | 23647 | 21152 | 8.62 / 13.87 / 15.67 / 52.89 | 85 | 0 | 571–1453 / 1130–2027 |
| 7 | Edges | 23647 | 22877 | 8.06 / 12.30 / 13.79 / 33.83 | 9 | 0 | 573–1454 / 1128–2025 |
| 8 | H5 | 23549 | 20578 | 8.94 / 13.84 / 15.56 / 47.23 | 71 | 0 | 651–1448 / 1126–1951 |
| 8 | Edges | 23548 | 22665 | 8.11 / 12.27 / 13.99 / 39.09 | 20 | 0 | 636–1449 / 1130–1965 |
| 7Cross | H5 | 23663 | 22035 | 8.45 / 12.65 / 14.35 / 45.69 | 25 | 0 | 566–1605 / 1031–2032 |
| 7Cross | Edges | 23663 | 23014 | 8.02 / 12.18 / 13.62 / 41.49 | 15 | 0 | 568–1455 / 1130–2030 |
| 9 | H5 | 4022 | 3661 | 8.71 / 12.66 / 14.30 / 18.35 | 7 | 0 | 565–1281 / 1317–2032 |
| 9 | Edges | 4023 | 3902 | 8.22 / 11.60 / 13.00 / 20.85 | 1 | 0 | 567–1281 / 1317–2031 |

For short motion, use the peak absolute second difference over one metre, `|f(s−0.5) − 2f(s) + f(s+0.5)|`, on a 10 cm grid. It suppresses constant grade. It still includes intended vertical curvature, lean, steering and suspension. The metric is a spatial change in the units shown, not acceleration. Frame traces keep the last view at each repeated position. All peaks below are over the named section, so peak locations can differ. Speed and line are measured medians. Positive is right outbound. Pairs read H5 → Edges.

| Pass and section | m/s | Offset m | Tire error mm | Chord error ° | Heave mm | Chassis pitch ° | Helmet mm | Helmet pitch ° |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 7 second drive out | 8.90 → 8.90 | 0.606 → 0.607 | 3.144 → 0.005 | 0.1011 → 0.0002 | 0.605 → 0.013 | 0.0469 → 0.0008 | 0.606 → 0.026 | 0.0477 → 0.0009 |
| 8 second drive out | 8.90 → 8.90 | 0.606 → 0.606 | 3.142 → 0.005 | 0.1021 → 0.0002 | 0.592 → 0.013 | 0.0490 → 0.0008 | 0.627 → 0.025 | 0.0498 → 0.0008 |
| 7 quiet out | 8.89 → 8.89 | 0.602 → 0.602 | 0.003 → 0.004 | 0.0001 → 0.0002 | 0.006 → 0.006 | 0.0004 → 0.0004 | 0.012 → 0.012 | 0.0004 → 0.0004 |
| 7 bend out | 8.89 → 8.89 | 0.586 → 0.586 | 0.022 → 0.015 | 0.0009 → 0.0006 | 0.023 → 0.022 | 0.0015 → 0.0014 | 0.020 → 0.015 | 0.0015 → 0.0014 |
| 7 farm back | 7.69 → 7.69 | -0.606 → -0.605 | 2.468 → 0.004 | 0.0809 → 0.0002 | 0.578 → 0.015 | 0.0378 → 0.0090 | 0.469 → 0.053 | 0.0379 → 0.0068 |
| 8 farm back | 7.69 → 7.69 | -0.606 → -0.605 | 2.468 → 0.004 | 0.0804 → 0.0002 | 0.582 → 0.015 | 0.0381 → 0.0090 | 0.466 → 0.054 | 0.0381 → 0.0067 |
| 7Cross second drive out | 8.90 → 8.90 | 1.358 → 1.358 | 11.430 → 0.008 | 0.3509 → 0.0003 | 1.824 → 0.010 | 0.1383 → 0.0005 | 1.788 → 0.021 | 0.1381 → 0.0006 |
| 7Cross bend out | 8.88 → 8.88 | 0.076 → 0.076 | 4.371 → 0.013 | 0.1723 → 0.0005 | 7.379 → 1.596 | 0.2253 → 0.0796 | 5.591 → 1.115 | 0.2184 → 0.0808 |
| 7Cross bend back | 8.87 → 8.88 | 0.025 → 0.025 | 3.751 → 0.014 | 0.1458 → 0.0006 | 6.030 → 1.417 | 0.1726 → 0.0673 | 5.118 → 0.863 | 0.1729 → 0.0668 |
| 7Cross farm back | 7.71 → 7.71 | -1.400 → -1.400 | 7.459 → 0.004 | 0.2426 → 0.0002 | 2.421 → 0.014 | 0.1239 → 0.0088 | 1.629 → 0.063 | 0.1243 → 0.0066 |

Across 299,508 checked patches in eight timed runs, maximum discrepancy between logged tire height and the actual exported triangle was below 0.000006 mm. No tire lost contact or reach. No timed simulation steps dropped. The standing catch-up warning before timing still appears at startup. Isolated long frames remain. H5 and Edges used fresh processes without cache flushing. Other work on the machine, including offline validation, can affect frame times. These measurements do not establish an FPS improvement.

The two standard passes located the same outgoing disturbance at 210.99–211.01 m by the second drive. The returning line found the farm defect at 513.37–513.38 m. The control stretch was 245–265 m. At the bend (318–370 m), riding about 0.59 m off center largely missed the defect. The alternate line crossed the crown three times there in each direction. Its outbound helmet height change peaked at 358.9 m on H5 and 358.7 m on Edges. On Edges the ground change at 358.8 m agreed with the designed crossfall to the displayed precision (1.9181 mm). Measured and design chord changes peaked at 358.2 m (0.0819° and 0.0821°). A deliberate crown crossing should still move the bike. The test did not reproduce Tyler's exact unknown route or measure subjective comfort.

The local CSV files contain both directions, p95 values and peak stations. The interactive plots in Review.html show actual ground under the center of the bike and spatial changes in the helmet view. The table above uses both tire patches for support error. Different sample locations can have different peaks.

## Other regression evidence and limits

* QualityProbe passed 50,159 checks. There were 22,872 paired support samples, 28 across cell splits, 1,760 road collision rays (maximum discrepancy 0.0097 mm), 1,919 total rays including private approaches, 20,713 private faces with no public recovery rights, four recoveries and a successful Home return. The powered stop/restart and untimed westbound host run passed.
* The inactive route 9 control completed 263.36 m with no dropped steps, p50/p95/p99 of 8.16/11.64/13.16 ms. It stayed on the original single host road. The active split-road control completed both host legs.
* QualityViews passed 14 low-sun captures. I inspected the T from both sides, the oblique views of the four entrances and farm track, the oak, mailboxes, farm warning, shaded turn and return. No new deck openings or raised lips were apparent. Some driveway mouths are partly obscured from these parked views. The polygonal outline at the turning pad remains visible. The 15 oblique and perpendicular geometric sweeps cover the first metres quantitatively. QualityLight passed 43 runtime checks and all 18 road mask bands from six high/low/off triplets at 22:00, 1080p.
* The original C1, P7 and R7 MapCCheck scenarios on the instrumented build passed 6,250, 21,236 and 21,128 checks respectively. No full-project regression, private package modification, full county drive or physical validation. The review ride requires Tyler's controller feedback.
* Next, keep the existing bridge gate. Verify collision and tire support from above and below W14 and powered recovery at both ends before W04 or the longer ride. No bridge or other neighborhood changes here.
