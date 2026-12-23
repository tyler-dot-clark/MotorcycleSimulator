# Saddle Gap R07 • Tree and gravel continuity

Branch `codex/saddle-gap-rendering`. Local development investigation against `50b939d`. Tyler is the human reviewer. This follows [the projected hillside investigation](SADDLE_SHADOW_CONTINUITY.md). The hillside selector and road bake are unchanged.

## Reproduce

Look up FC-0079 in the increasing direction at fixed Golden Hour. Start around station 5,205 m. Watch the gravel just below the crest at 5,390 m while passing 5,290–5,350 m. On the original build the orange patch steadily closes up and the small strip of sky between the crowns fills with a conspicuous stipple. The effect also occurred in an automated powered manual ride from 5,278 m using a temporary copy of the personal settings.

The original shortcut pointed at UE 5.9 Win64 Development Editor in game mode. The previous project DLL SHA-256 was `CB7F75E879CB144ADFD598780EE54DA9EC65860FDE26E2923EADB43CE703ACF6`. The R07 Surface.bin SHA-256 was `C1D42093EE5F7EDBEF59F549AAC738A96E4DB74417B834C908E21DA0C0FB70FA`. Recorded settings were 1080p, TAA at 100%, grass/trees/shadows 2, 30 Hz mirrors, light preset 1, cycling off, 18:00. Toward the sun in UE coordinates was (0.933, −0.321, 0.163).

## Isolation

All three original runs used 216 one-metre steps from 5,205 to 5,420 m. The finer sweep covered 5,275–5,390 m at half-metre steps. Secondary controls used 2.5 m spacing. The original replay moves the bike after Unreal updates the camera, so each image uses the preceding pose for the eye. The new camera record uses the actual cached view. The optional helmet replay explicitly refreshes that view after each move to keep the cockpit under the camera. It has no effect in gameplay.

`Tools/SaddleGap/crown_metric.py` resolves the road axis at (2801.0184, 7113.7628, 451.5152) m. For each visible pixel center it intersects nearby baked triangles and keeps the nearest lane hit within a 4 × 4 m patch, with mirror, bike and color exclusions. The 10 m view can be partial. The differential shadow mask counts pixels at least 24 display luma levels darker than a matched no-tree-shadow run. This is a binary image comparison, not a readback of raw VSM depth or physical irradiance. The bright-sky mask uses the top 320 rows. Overlapping projected crowns identify candidate trees, not unique ownership of individual pixels.

- The original one-metre run shaded 0%, 2%, 70%, 99% and 100% at 100, 80, 60, 40 and 20 m. Pinning the terrain casters gave 0%, 0%, 67%, 99% and 100%. Disabling tree shadows left the gravel bright.
- Omit only the closer-to-road group (Inner) and all six comparisons yield 0%. Omit Outer and the transition remains. Shift the tree detail band out by 30 m and the shaded fraction at 80 m rises from 5% to 83%. Disabling detailed-tree wind left the change intact. Shrubs, the 180 m non-casting shell threshold, camera exposure and fog were unchanged between the original and shifted tests.
- At 5,310 m the extended reference covered 1,661 more sky pixels than the old view and exposed 12. The +30 m control covered 1,479 and exposed 42. Turning off wind covered just 239 and exposed 65. The outlines overlap Woods.bin rows 95355 and 95370. Both are gum trees. The skyline measurement excludes road brightness.
- The 14 and 45 m thresholds classify roots relative to the road. At tree quality 2 the detailed tree instances actually fade at 92–145 m. Shrubs fade at 71–118 m and wind stops at 42 m. Both M_Twigs and M_Leaves contain the PerInstanceFadeAmount test from CreateCountyArt.py. The screen-coordinate threshold correlates disappearing cards within the same instance. Masked shadow depth also evaluates coverage, in a different projection. The smaller 64%-width, 87%-height stand has no shadow. Branches were supplying both the missing outline and the missing shade, even on frames with no patch change.

## Change

Only the Saddle Gap tree generator partitions the eight local species. Starting at the top, select the whole spray farthest from existing samples, repeating until 114 folded or 52 flat cards have been chosen. The thick stem facets stay with those sprays. Preserve each card's positions, normals, atlas coordinates, material class and wind. The second group adds the exact remaining facets over the old detail band. Each original triangle is drawn at most once per pass. No opaque canopy, extra shadow-only layer or change to the sun was needed.

The first trial carried this sparse frame from 176–246 m. It matched the bounded reference within one display level over the last 100 m, but further back the same gravel still transitioned from bright to dark. At 185, 145 and 125 m its shaded fraction was 0%, 48% and 100%. That trial was rejected. For the final version only the roadside group gets the longer 270–350 m frame. The outer trees keep the shorter 176–246 m frame. Both follow the rider's existing tree multiplier. The 500 m crown cells load at 450 m to cover the highest preset plus bounds and update margin, with 49 m of hysteresis. The 125 m floor cells retain their prior 205/254 m window. Additional resident transforms and an extra draw group per species are the principal costs.

Map C, the generator RNG, actual near triangle set, projected hillside logic, wind, lighting, brush, camera in gameplay, handling, controller bindings and road mesh have not changed. Collision uses the original intact species envelope once per tree and the original 13,262 solid stems. Logs still count 3,594 near, 11,366 middle and 93,845 distant trees, 37,319 brush, 40,503 ground details and 52,314 fringes. Render instance counts increase because a detailed tree now has two disjoint parts.

## Results on 7b4affe

UnrealEditor Win64 Development, five incremental build actions including FlintScene.cpp, unity module and relink. Final module SHA-256 `B0B1829BC6D7FC0B2F117D822AEEB412C59E17820366EA6A566BEE0B434C5018`. The toolchain reported that the installed MSVC version is not preferred. The original captured controls preceded all source changes. `b49cbf9` added diagnostic hooks. The final helmet comparison uses the same test camera refresh on both sides and the prior single-group renderer via the test-only switch. It is a pose replay with a stationary speed display, not a recording of a human ride.

The reference is local to this approach. It keeps the original detailed branches at 192–245 m rather than 92–145 m. The maximum range is a fade end and it does not guarantee complete coverage of every distant tree. The target and its nearby shadow contributors were well inside this band on the six helmet checks. No illumination, fog or shadow quality setting changed.

| Range m | Valid pixels | Original Y | Revised Y | Extended Y | No-tree-shadow Y | Original shaded % | Revised / extended shaded % |
|---:|---:|---:|---:|---:|---:|---:|---:|
|100|119|162.56|97.56|97.64|157.22|0|100 / 100|
|80|150|146.44|96.46|97.04|155.70|8|100 / 100|
|60|266|119.56|94.02|94.68|153.42|75.94|100 / 100|
|40|586|92.73|92.30|92.85|151.33|100|100 / 100|
|20|2,701|87.51|88.46|89.53|150.06|100|100 / 100|
|10|20,758|82.85|83.07|84.57|150.81|100|100 / 100|

- The no-tree pass keeps the revised branches visible. At this particular patch, the extended model predicts continuous shade. The edge of the road still has sunlit openings. Earlier on the straight the final mean stayed between 97.32 and 98.34 at nine 10 m checkpoints from 185 to 105 m. The first sample is only 43 pixels. Treat distant percentages as an image check.
- Across 23 matched stations from 5,275 through 5,385 m, the symmetric difference between the full-detail and test sky masks averaged 1,401 pixels before and 558 after (60.1% smaller). At 5,310 m the count fell from 1,814 to 526. Residual gaps, moving leaves and temporal sampling are visible. These comparisons do not establish that every LOD transition everywhere is imperceptible.
- Fullscreen fixed Golden Hour with a copied profile, recorded engine layer and unchanged manual model. Both 33 s powered tests drove 5,278–5,384.63 m, peak 3.654 m/s, 1,980 fixed 60 Hz input ticks, 5,943 checks each, zero dropped simulation steps. All 54 logged cameras agreed. The sunlit crest closed up in the original but remained shaded after the change. The diagnostic readback stalls the renderer by design.
- Local evidence in `Saved/SaddleGap01/Crowns` includes the 2,560 × 1,440 side-by-side clip, exact station manifest, marked patch crops, isolation.csv, wide2.csv, helmet.csv and SkyMetrics.csv. 232 poses match at fixed 18:00, 0.5 m apart, all camera records equal. 25 fps playback, 9.28 s, 232 decoded frames without drops or duplicates. Source images and logs are in the run folders, including CrownBase, CrownNoTreeShadows, CrownFixedTerrain, CAOld, CAFull, CAInner, CAOuter, CAStill, CAShift, CPBefore, C2Power, CHOld, C2Final, CHFull and C2Mask. Keep these files and the personal profiles local.

### Regression evidence

- The R07 checks at noon and 22:00 each passed 43,846 checks, six recoveries and 929 collision rays with a maximum discrepancy of 0.0167 mm. The golden-hour traversal passed 535,091 checks, 31 bends each way, stop and restart, two verge departures and two rejoins. Same road files, mixed-surface grip tests, wheel contact and solid trunk placements. Physical validation and independent controller input are outside these automation results.
- `C2Probe` repeated 17 held/released pairs, including the stops, turns and reversals. At 3,125.2, 4,358 and 4,551 m no coherent 12 × 12 tile exceeded the old threshold. Across all 17 pairs one tile reached the threshold of 8 at 4,517.6 m in leaves at (198,270). No broad shade step was seen there.
- The noon steering test at 3,120 m passed 16 captures (eight static and eight moving). Compared the moving sequence with the previous cockpit run. No new double outlines were apparent around the gauge, bars or mirrors.
- `C2Personal` was a separate fullscreen test with the profile copy and V2 recordings. 37,147 checks, six recoveries, pause and resume at 4,313.773 m, 2,234 mirror captures at 28.89 Hz including pause, no duplicates and no missed reset captures. 79.32 s wall time. Of 5,032 moving frames at or above 2 m/s, mean 11.04 ms (90.58 FPS), p95 14.74 vs 16.83 ms previously, p99 16.43 ms, three above 25 ms, worst 32.21 ms at 4,535.522 m. The worst measured moving frame had 32.30 ms game thread and 10.59 ms GPU. No cause attributed without a trace. Worst within two moving frames of the six seam crossings was 14.37 ms. The initialization catch-up cap discarded 63 steps. Zero additional losses in the trace.
- The 72-frame noon and dawn sweeps passed 74 checks each, including the decreasing approach at 4,358 m. The 182-frame cycling pass passed 184 checks including a hold at 4,358 m with the clock advancing from 17.970 to 17.990. Reviewed near foliage, road lighting and the sky in rendered samples. All 25 final C2 runs had zero marking job queue or page pool overflow messages, errors or ensures. Logging remained enabled. Editor registration warnings and startup catch-up caps remain.

### Frame pacing

Three uninstrumented 14 s runs per path, each crossing one cell boundary. Offscreen DX12, 1080p TAA, 30 Hz mirrors, no sound, uncapped. Omit the first two seconds from frame metrics. Times are milliseconds. Medians are per column except for maximum crossing and peak total device memory. Compare p95 to the previously recorded 15.48, 16.99, 17.53 and 12.26 ms. Session conditions and observed total GPU memory varied, so these are acceptance comparisons, not an isolated speedup claim. The worst warm frame was 23.76 ms at 4,357.29 m on the dawn return. Initialization discarded 48–69 steps per run. There were zero settle or warm losses.

|Path|FPS|Mean|p95|Δ p95|p99|GPU|Game|Worst crossing|Device MiB|
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
|18-4543|93.12|10.74|13.15|-2.33|13.94|10.07|4.24|13.42|3658.0|
|12-3120|87.72|11.4|14.53|-2.46|15.25|10.74|4.17|15.06|3715.0|
|6.4-4367-Down|92.75|10.78|13.02|-4.51|13.84|10.09|4.29|13.17|3699.0|
|22-3142-Down|123.28|8.11|10.42|-1.84|11.2|7.5|3.94|10.32|2939.0|

|Start|Path|FPS|p95|p99|GPU|Game|Crossing|Init|Settle|Warm lost|Mark / pool|
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
|010338|18-4543|93.12|13.25|14.1|10.07|4.04|12.58|69|0|0|0 / 0|
|010413|12-3120|87.72|14.53|15.25|10.74|4.09|15.06|62|0|0|0 / 0|
|010448|6.4-4367-Down|92.75|13.02|13.84|10.09|4.29|12.65|48|0|0|0 / 0|
|010523|22-3142-Down|123.95|10.25|10.93|7.39|4.0|9.49|60|0|0|0 / 0|
|010557|18-4543|96.24|12.61|13.54|9.7|4.33|11.79|51|0|0|0 / 0|
|010632|12-3120|90.86|13.69|14.51|10.32|4.31|13.13|55|0|0|0 / 0|
|010706|6.4-4367-Down|95.45|12.6|13.51|9.8|4.52|13.17|66|0|0|0 / 0|
|010742|22-3142-Down|123.28|10.42|11.2|7.5|3.93|9.05|50|0|0|0 / 0|
|010815|18-4543|92.62|13.15|13.94|10.13|4.24|13.42|69|0|0|0 / 0|
|010850|12-3120|86.83|14.61|15.79|10.83|4.17|14.49|60|0|0|0 / 0|
|010925|6.4-4367-Down|92.27|13.04|14.04|10.16|4.28|12.19|60|0|0|0 / 0|
|010959|22-3142-Down|120.04|10.83|11.58|7.7|3.94|10.32|51|0|0|0 / 0|

### How to repeat

Use the project root and an R07 check-out, with the same QGIS Python environment (Pillow, NumPy). Use one Unreal process at a time. The commands below are for Windows PowerShell. The personal runner requires the local shortcut, recordings and profile set to fixed golden hour. These shots use synchronous readback, so leave them out of performance comparisons.

```powershell
$test = './Tools/SaddleGap/verify.ps1'
$folder = Join-Path (Resolve-Path Saved/SaddleGap01) ('Trees-' + (Get-Date -Format yyyyMMdd-HHmmss))
New-Item -ItemType Directory -Path $folder
$warm = @('3 0 5275 1 0','3 1 5275 1 0')
$movie = foreach ($i in 0..231) { '3 {0} {1} 1 2' -f ($i+2),(5275+$i/2).ToString([cultureinfo]::InvariantCulture) }
$warm + $movie | Set-Content "$folder/ride.txt" -Encoding ascii
$warm + $movie[(0..231 | Where-Object { $_ % 10 -eq 0 })] | Set-Content "$folder/helmet.txt" -Encoding ascii
$film = "-SaddleContinuity -SaddleHelmet -SaddlePath="
$movie = $film + '"' + $folder + '/ride.txt"'
$mask = $film + '"' + $folder + '/helmet.txt"'
& $test -Personal -Runs Film4-18 -Extra "$movie -SaddleOldCrowns" -Label Before
& $test -Personal -Runs Film4-18 -Extra $movie -Label After
& $test -Personal -Runs Film4-18 -Extra "$mask -SaddleOmit=Trees" -Label Mask
& $test -Personal -Runs Film4-18 -Extra "$mask -SaddleOldCrowns -SaddleBandM=100" -Label Full
$dirs = 'Mask','Before','After','Full' | ForEach-Object {
    (Get-ChildItem "Saved/SaddleGap01/Runs/*-$_" -Directory | Sort-Object Name | Select-Object -Last 1).FullName
}
& $python -B Tools/SaddleGap/crown_metric.py "$folder/result.csv" @dirs --trees 95355 95370 --distances 100 80 60 40 20 10 --mark "$folder/crops"
& $test -Personal -Runs Pace4-18-5278 -Seconds 33 -Extra '-SaddleTrack -SaddleOldCrowns' -Label PowerOld
& $test -Personal -Runs Pace4-18-5278 -Seconds 33 -Extra '-SaddleTrack' -Label PowerNew
```

The original one-metre path and controls can be regenerated with the same film driver. Use this in the same shell as the previous commands. Drop the helmet option to reproduce the original capture. The old renderer is only available as a development test option. The reference band adjustment affects the original renderer in continuity tests only.

```powershell
$path = @('1 0 5190 1 0', '1 1 5205 1 0')
$path += @(foreach ($i in 0..215) { '1 {0} {1} 1 2' -f ($i+2),($i+5205) })
$path | Set-Content "$folder/approach.txt" -Encoding ascii
$base = '-SaddleContinuity -SaddleOldCrowns -SaddlePath="' + $folder + '/approach.txt"'
& $test -Runs Film4-18 -Extra $base -Label Original
& $test -Runs Film4-18 -Extra "$base -SaddleOmit=Trees" -Label NoTrees
& $test -Runs Film4-18 -Extra "$base -SaddlePin=5390" -Label Pinned
# Other single-variable controls on this renderer
# -SaddleOmit=Inner, -SaddleOmit=Outer, -SaddleBandM=30, -SaddleBandM=100, -SaddleStill
& $test -Runs Check,Check4-22,Traverse4-18,Film4-12-3120
& $test -Runs Check4-18 -Personal -Extra '-SaddleFast -SaddleMirrorTrace' -Label Personal
$repeat = 'Pace4-18-4543','Pace4-12-3120','Pace4-6.4-4367-Down','Pace4-22-3142-Down'
& $test -Runs ($repeat * 3) -Seconds 14 -Label Timing
& $python -B Tools/SaddleGap/report.py Saved/SaddleGap01/Runs '*-Timing'
```

For the additional held pairs and noon, dawn and cycling passes, see the [existing replay commands](SADDLE_SHADOW_CONTINUITY.md#reproduction). Leave the selection and shader warnings enabled. The normal launcher does not set any of these development options.

### Human review

Use **Ultimate Flint County - Saddle Gap** with the existing manual MT-07 and Golden Hour. Follow FC-0079 uphill through the tree tunnel, watch the strip of sky above the crest, then look at the left edge of the gravel. Repeat after turning back and at a different speed. The engineering tests use a scripted rider. Acceptance with Tyler's controller, other quality presets, other GPUs and every possible sun angle remains open. For a later county-scale pass, repeat the same masked approach and frame-time tests on a streaming boundary with additional species. This isolated result does not establish a county-wide performance budget.
