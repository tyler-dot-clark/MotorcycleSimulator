# Hymnal Lane · Living Landscape 01

Local Phase 3 comparison for **Tyler** on `codex/hymnal-living-landscape`. Based on governance `aea095f` above the approved [Edges ride](HYMNAL_RIDE_QUALITY.md) at `3335d47`. Review the implementation at `895abbf` (includes `cfff505`). No product sprint, release or phase change.

## Ride it

Open `Saved/Land04`. Double-click **A - Hymnal Lane - Before (Edges)**, close it, then double-click **B - Hymnal Lane - After (Living Landscape)**. These are direct fullscreen UE 5.9 Development Editor game shortcuts. Both use the same local manual MT-07 and share one copy of the approved HymnalQuality settings and audio under `LocalBuilds/HymnalLiving`. A setting changed in one carries to the other. Leave settings alone between rides. The older launcher's `-Original` option starts H5 and is unsuitable for this comparison.

Try the first lap with the HUD off. Turn right from Bellflower after about 155 m at the no-outlet sign. Follow the chip seal to the wooded bulb and back. Do you know where to turn around before reaching the gravel? Where does the lane stop feeling residential? Can you place the Bellflower junction by what you see on the return? After riding, open the local `Saved/Land04/Review.html` for the helmet views, short moving sequences and overhead plan. It reads the original, local PNGs from the test runs. Keep those directories together.

## Decision record

Both owner drafts were available. See [shared direction](WORLD_DIRECTION.md) and the [county roadmap](FLINT_COUNTY_ROADMAP.md).

- **Design Philosophy.** Make the road's purpose and the turn decision legible from the bike. Preserve the advance sign and through view of the public chip seal. Let wheel wear, hay, shed and gate identify the private link. Use the oak as the return cue. The sightline and clearance checks below support this choice. Recognition belongs to Tyler.
- **World Bible, Mill Creek First Baptist.** Show different generations of upkeep without assigning a history to a specific family. Keep the close cottage, long bungalow lawn, brick ranch and set-back house. Use the existing AC-18 through AC-21 overrides for age and shade, even when lot hints differ. The first three receive exposed roots. The young tree has a smaller floor patch. Preserve porch views.
- **Roadmap, Where we are, The ordinary roads of Flint County and Living Landscape.** The Phase 2 access review is planning evidence only. Use the existing [R2 study](BELLFLOWER_R2.md), four home drives, six farm links and two active gates. Keep all eight other proposals disabled. Prove a local, repeatable landscape on TR-07 before considering reuse. No new rights, roads, buildings, bridges, church, river district, utilities, handling changes, global rendering edits or county bake.

## How it works

- [hymnal.py](../Tools/MapC/hymnal.py) adds `--living` only to active `--crown --protect --edges`. The variant bypasses the former fixed woods rectangle and station-based fringe. Default bakes keep their original behavior.
- [living_landscape.py](../Tools/MapC/living_landscape.py) uses the 5 m land-use atlas as context. Exact vector masks protect the drives, tracks, gate discs, yard, shed, hay and turn. The house frontage, crown size, drive axis, signed lawn edge and stable lot noise control mowing and roadside wear. Returning fields develop cedar cohorts with gaps. Mature cover layers hardwoods, bramble and duff. Unclaimed open ground remains open. Fine cover follows the road, plus isolated pockets around homes and under trees. Existing stems take priority over infill. An explicit local exception keeps **new** tall plants clear of the existing return view into field A. It never cuts an opening in the source woods.
- A world-anchored grid and a keyed draw per candidate avoid random-sequence drift after rejection. The R2 coordinate frame, active lane, sign marker, surface pin, study boundary and field viewpoint remain adapter-specific. New maps need their own survey, constraints and acceptance fixtures.
- [MapCIndex.inl](../Source/MotorcycleSimulator/MapCIndex.inl), [Saddle.h](../Source/MotorcycleSimulator/Saddle.h) and [SaddleScene.inl](../Source/MotorcycleSimulator/SaddleScene.inl) load optional `Living.bin` on MapC03. Little-endian `LLCOVER2` has vertex and shade-tree counts, four bytes per vertex (linear RGB and litter weight, zero weight preserves Edges), then float32 XY pairs for the open-grown trees. Only ground and apron rendering sample it. `Cover.bin` and contact data stay frozen.
- [SaddleWoods.inl](../Source/MotorcycleSimulator/SaddleWoods.inl) reuses local instancing, crown transitions, rooted trunk collision and materials. Stand 64 suppresses the second automatic fringe. Codes 56 and 57 represent tapered green and straw grasses. The four open-grown models are scaled to the authored envelope. The near-trunk set follows the forest, so an off-road crash can encounter different trees. Road collision and the motorcycle simulation stay unchanged.
- [MapCChecks.inl](../Source/MotorcycleSimulator/MapCChecks.inl) adds `-LivingViews` for repeatable head poses with fixed bike and headlight aim. [MapCDrive.inl](../Source/MotorcycleSimulator/MapCDrive.inl) adds `-LivingPass` for three route 7 capture windows, sampled every three 60 Hz updates. The real-time runs exclude screenshots. [RideLivingLandscape.ps1](../Tools/MapC/RideLivingLandscape.ps1) verifies both exports and the personal prerequisites, then creates the two local links on request. Run preflight again if data changes. Direct links skip the script at launch.

## Reproduction

Use PowerShell from the project root with the existing QGIS LTR Python environment and local input folders. Only generate into **fresh** output paths. The following describes the original creation. On this checkout the bakes already exist. Skip generation and use `-CheckOnly` before a ride. Build and run one Unreal process at a time.

~~~powershell
$q = 'python-qgis-ltr.bat'  # resolve from the installed QGIS bin directory
$p = 'Saved/Land02/Flint-County-Working-Land-R2'
$d = 'Saved/SaddleGap01/Flint County'
$a = 'Saved/Land03/Edges'
$b = 'Saved/Land04/Landscape'
& $q -B Tools/MapC/hymnal.py $p $d $b --crown --protect --edges --living
& $q -B Tools/MapC/hymnal.py $p $d "${b}Shuffle" --crown --protect --edges --living --shuffle
& $q -B Tools/MapC/test_living.py $p $d $a $b --regenerate
& $q -B Tools/MapC/test_hymnal.py $p $d Saved/Land01 $b Saved/Land03/EdgesHold "${b}Shuffle"
& $q -B Tools/MapC/test_hymnal_places.py $p $b
& ./Tools/VerifyFireTowerM5.ps1 -Stage Build
& ./Tools/MapC/RideLivingLandscape.ps1 -CheckOnly
& ./Tools/MapC/RideLivingLandscape.ps1 -Shortcuts
~~~

Run `Tools/SaddleGap/verify.ps1 -Data $b` with the following arguments. Repeat with `$a` as control. Use a distinct `-Label` per run and the resulting folders under `Saved/SaddleGap01/Runs`. Paths to the local review and performance CSVs are relative to `Saved/Land04`.

| Purpose | Arguments |
| --- | --- |
| Contact and recovery | `-Runs Check4-12 -Extra '-MapCCheck'` |
| Helmet views | `-Runs Views4-12 -Personal -Extra '-LivingViews'`, then Views4-18 and Views4-22 |
| Headlight | `-Runs Film4-22 -Personal -Extra '-SaddleNight'`, then `Tools/SaddleGap/night_metric.py <Surface.bin> <run> <csv> --poses 6` with QGIS Python |
| Moving | `-Runs Check4-12 -Personal -Extra '-MapCDrive -MapCRoute=7 -MapCShots -LivingPass'` |
| Timing | `-Runs Check4-12 -Personal -Extra '-MapCDrive -MapCRoute=7 -MapCReal'`, then 8 and 9. Analyze with `Tools/MapC/ride_trace.py <bake> <runs-glob> --csv <csv> --require-quality` |

## Evidence

- **Source and negative controls.** R2 check_trial, pattern and verify passed. The access suite rejected 30 bad cases and the pilot passed. Existing H5, Edges, Edges shuffled and hold exports reproduced byte for byte. R2 and site checks passed, including individual field disconnection and restoration. The legacy ride-quality gate rejected H5 and Both as expected and passed Edges. Archived H5 ride traces failed the quality gate as intended. Archived Edges passed. Local details in `Checks/log.txt`.
- **Final B.** [test_living.py](../Tools/MapC/test_living.py) confirmed 19 unchanged files and pinned `Surface.bin` SHA-256 `6c2c57a8ba167c1e06fee9ce89f4000c2a76af9d0da72b2e04020fac45212132`. Only Woods and its metadata differ among the original files. The new sidecar and manifest bring B to 23 files. 104,336 vertices marked and 23,665 total plant records. Changed plant records and affected triangles stayed in cell 2309. A disposable 5 m bungalow lawn inset changed 697 plant records by symmetric difference and 2,950 vertex values within 12 m of that lawn. Clean repeat, shuffled export and restored input each matched every file.
- **Support.** The unchanged H5 gate intentionally freezes Woods. The new test runs its geometry, end support, approaches, material and wheel-chord functions on B with the stricter Edges surface pin. 302,499 faces, 6,404 supported T pairs and 3,752 at the bulb. Zero mismatches in 201,204 edge probes. Peak fixed-track residual 0.0417 mm. Runtime MapC checks passed with four recovery cases and 50,159 checks. No claimed physical validation.
- **Access.** 17 footprint checks cleared. A deliberately obstructed cottage entrance failed and the untouched bake passed again. Gates retain 8.4 and 7.2 m openings. Eight sign rays at 5–100 m cleared with a minimum 1.193 m envelope gap. These are planning discs and sampled views, not exhaustive 3D branch sweeps. The four authored tree records stayed identical, with heights 19, 16, 13 and 6 m. Open-grown stock hardwoods stand in for exact oak, pecan, red maple and dogwood specimens.
- **Iteration.** Early studies exposed a host-side spill, coarse grass silhouettes, missed foundation pockets and a reversed lawn containment test. Fixed and retested. The first camera build needed explicit pointer access. A mistaken local runner dispatch to route 1 was excluded and rerun with the intended view flags. Final Win64 Development Editor link succeeded in eight actions, with existing MSVC 14.52 preference and Fab dependency warnings.
- **Appearance.** Checked 14 matched helmet poses at noon, low sun and night. Eye, aim, station, direction and hour matched across all 42 pairs. The cottage lawn opens across from woodland. The bend is more enclosed and the return porch stays visible. Field A appears to the right at 490 m, particularly with the 29° glance. The sign, private gravel and public seal remain separate. Nighttime cues beyond the lamp are much less distinct. Both six-pose headlight checks passed 18/18 unchanged bands (`ALight.csv`, `FinalLight.csv`).
- **Motion.** 52, 74 and 57 consecutive frames per ride match in station, direction, elapsed time and speed near the cottage, on approach to the farm and returning past the hay. Checked samples and the largest visible changes, including the 2,078-instance detail release near 503 m. No obvious abrupt tree or shadow loss or duplicate cockpit in the inspected frames. Mirror update age reached two render frames on A and one on B. These short sampled passes cannot exclude all transient artifacts.

## Real-time comparison

RTX 3070, DX12, 1920 × 1080, fresh UE 5.9 game processes, same personal graphics settings with the clock fixed at noon, recorded audio active. Routes 7 and 8 enter from opposite directions, traverse the whole lane and return through the T. Route 9 stays on Bellflower. The same powered driver runs both at around 8.89 m/s on open stretches. The initial A timings precede the build. The helmet comparisons and repeat timings use the new binary for both. No screenshot runs included.

Wall times are in milliseconds. The last two columns show peak process memory and peak **whole-device** GPU memory in MiB. GPU memory includes other applications.

| Ride | Route | Median | p95 | p99 | Max | Over 16.67 / samples | Process | Device |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| A Edges | 7 | 8.88 | 13.65 | 15.49 | 46.65 | 87 / 20,856 | 3,381.9 | 4,821 |
| B Landscape | 7 | 8.95 | 12.21 | 13.76 | 64.47 | 18 / 21,442 | 3,427.3 | 4,636 |
| A Edges | 8 | 8.87 | 13.26 | 15.04 | 39.54 | 49 / 20,876 | 3,427.2 | 4,956 |
| B Landscape | 8 | 8.86 | 12.54 | 14.28 | 46.75 | 42 / 21,338 | 3,427.7 | 4,720 |
| A Edges | 9 | 8.92 | 13.05 | 14.83 | 18.38 | 3 / 3,574 | 3,414.9 | 4,939 |
| B Landscape | 9 | 9.18 | 12.73 | 14.24 | 18.94 | 7 / 3,537 | 3,452.6 | 4,718 |
| B repeat | 7 | 8.92 | 12.26 | 13.76 | 38.93 | 20 / 21,405 | 3,405.8 | 4,726 |
| A repeat | 7 | 8.73 | 12.17 | 13.63 | 43.42 | 23 / 21,719 | 3,407.2 | 4,726 |
| B repeat | 9 | 9.12 | 12.43 | 14.07 | 22.46 | 4 / 3,584 | 3,436.2 | 4,758 |
| A repeat | 9 | 8.48 | 12.44 | 13.91 | 19.74 | 5 / 3,726 | 3,427.4 | 4,659 |

Across the initial three routes, A measured 8.88 / 13.42 / 15.22 ms and B 8.93 / 12.41 / 14.07 ms (median / p95 / p99). Counts over 16.67 ms were 139 and 67 respectively. The same machine was also used for offline work, so these are comparisons on this setup only. Both had zero dropped timed steps, zero tire contact or reach losses and maximum tire-to-triangle discrepancy below 0.000006 mm across 102,432 and 102,426 probes. Peak interior support residuals were 0.02667 and 0.02670 mm. See `A.csv` and `Final.csv`. The renderer accepted 405 and 408 solid trunks respectively with no rejected placements. The log checker found no VSM marking or page pool overflow warnings.

The 64.47 ms frame on route 7 and the higher count over budget on the short route prompted repeats in reverse order. Both observations failed to repeat. Large game-thread spikes occurred around 60, 121 and 182 seconds on both full rides. Their cause is unconfirmed. B's median stayed slightly higher on Bellflower, up 0.64 ms on the repeat. The repeat p99 difference was at most 0.16 ms and neither route showed a consistent increase in over-budget frames. All four reruns passed the same tire and step checks (`RepeatB.csv`, `RepeatA.csv`). This supports comparable pacing with occasional visible hitches.

## Personal review handoff

Preflight passed before and after creating the links. Verified 41 copied file hashes and launched the two actual shortcuts sequentially. Both loaded MapC03, 17 sites, 5,085 hay vertices, Golden Hour at the existing settings, local engine recording and V2 with 20 loops. Only B loaded the landscape sidecar. Both windows responded and exited normally. The approved source profile retained its hashes. The powered tests activated the recorded layer. The shortcut checks stopped at startup. No manual controller ride, listening review, unrelated full project regression or packaged release was performed.

Tyler decides whether this reads naturally from the bike, especially the return tree, the distinction between the public turn and private track at night and how much hay is visible without a deliberate glance. **Proposed follow-up only** after that decision and separate approval, test the same property and access rules at Boathouse against its own gates, views and existing ride. No expansion authorized by this result.
