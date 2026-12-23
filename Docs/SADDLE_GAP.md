# Ultimate Flint County · Saddle Gap

Local Development Editor experiment for the Manual MT-07. Tyler is the human reviewer. The data is the fictional Map C local grid. This is an engineering experiment for controller playtesting. It has no real-world training or validation claim.

## First ride

Double-click **Ultimate Flint County - Saddle Gap** in the project root. Allow Unreal to initialize. The shortcut starts the game directly, full screen, in a separate user directory. It uses the copied Fire Tower E sound banks, rider settings and graphics preferences. No extra menu, road guidance or progression is installed. The former rides still use their own data and shortcuts.

Start at station 2,400 m facing increasing station. The two-way gravel road is 4.20 m wide overall. Look for the first return around 2,635 m, the sharper change of curvature around 3,206 m, the stacked road legs around 3,724 m and a transition between fill and rock around 4,458 m. Continue over the saddle and round the descending return at 6,621 m. The regular test finishes at 7,300 m, with another 300 m of runout. Turn around before the gravel ends. Home restores the original launch. Normal recovery uses the most recent eligible lane pose. To compare directions in a separate test session add `-FireTowerDown`; a station override in metres is available with `-SaddleStart=6610`.

Try a slow stop and restart on R03, both directions through R04 and R05, a shoulder departure on the open stretch before the first return, a recovery and a change from daylight to night. Check the mirrors and low/high beam, especially on tight downhill entries. Pay attention to frame pacing at speed, small steering kicks, visible cuts or trees appearing suddenly. This is a limited corridor with natural ends. The full county network, other roads, junctions and navigation are outside this experiment.

## Reproduce locally

Use the isolated feature branch, UE 5.9 and the QGIS Python distribution with GDAL, NumPy, SciPy and Shapely. Run from the project root with an unused local folder. All outputs below live under ignored Saved or LocalBuilds. Keep the supplied archive, generated geometry, screenshots and rider profiles local. For a single preparation command, run `./Tools/SaddleGap/prepare.ps1 -Python $qgisPython -Section R07`, where `$qgisPython` is the local path to python-qgis-ltr.bat. This verifies the source manifest, runs county.py and generates and checks a fresh cache. Use `-CacheName` for an independent replay. The equivalent individual steps below assume the manifest has already passed. Skip the Python preparation steps if using the one-command wrapper.

```powershell
$source = 'Saved/SaddleGap01/Flint County'
$output = 'Saved/SaddleGap01/SaddleR07'
# In a QGIS Python shell, or substitute the installed python-qgis-ltr.bat for python
python -B "$source/Build/county.py"
python -B Tools/SaddleGap/bake.py $source $output --end 7600 --ride-end 7300
python -B Tools/SaddleGap/roadtests.py $source $output
python -B Tools/SaddleGap/woods.py --source $source --data $output
python -B Tools/SaddleGap/woods.py --source $source --data $output --verify
python -B Tools/SaddleGap/check_woods.py --data $output
./Tools/VerifyFireTowerM5.ps1 -Stage Build
./Tools/SaddleGap/verify.ps1 -Data $output -Runs Check,Traverse,Views
./Tools/SaddleGap/verify.ps1 -Data $output -Runs Pace4-12-3120,Pace4-6.4-4367-Down,Pace4-18-4543,Pace4-22-3142-Down
python -B Tools/SaddleGap/report.py
./Tools/SaddleGap/launcher.ps1 -Data $output
```

The default bake without extension flags uses the shorter 2,050–5,450 m corridor with a 2,400–5,000 m review window. Keep separate output directories. Rebuild the entire set together with Unreal stopped. The launcher script requires the private M6 control shortcut and refuses to overwrite an existing launcher or profile. For a developer without that profile, the verification runs need neither recordings nor a shortcut. Independent gameplay requires the built editor with the project and these arguments, substituting the two absolute paths.

```text
/Game/Maps/FlintBend -game -NoLiveCoding -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -SkipTitle -dx12 -noraytracing -SaddleGap="<data directory>" -UserDir="<fresh test profile>"
```

## Engineering boundaries

- The offline importer reads original indexed faces, shared road edge, lip, four apron strips and corrected terrain. A constrained outer ring welds the apron to nested 1–40 m terrain sampling. The axis supplies station, orientation and identity. No extra spline smoothing, noise or coincident collision road is applied. The adapter rejects unsupported sections, such as junctions and open bridge gaps.
- Source metres are east, north, absolute elevation. The bake negates north and reverses winding. Grid.txt and Limits.txt define the grid and ride extents. Visits.txt contains ordered, possibly repeated cells. Surface.bin holds the double-precision axis, vertices and indexed triangles. Address.bin supplies station and lateral position. Wheels use the immutable six-metre face index and actual signed height difference across their contact points. Gravel has nominal grip 0.66 before the existing loose-surface multiplier. Earth uses 0.40. Only the lane is eligible for recovery. Legacy gravity, wheel, crash and audio tuning are unchanged.
- Unreal keeps a pinned strip and horizon in memory. Terrain components are partitioned into local 160 m patches. Materials use repeating local coordinates to prevent precision streaks. Optional wear bands subdivide only within the original triangle planes. Road and apron visibility queries activate at 180 m and retire at 240 m. Tire and crash surface queries do not depend on visibility. The static trunk obstacles and rail contacts stay resident for this corridor.
- Woods.bin stores stand-selected canopy, understory and supplemental brush. The near forest uses the existing county tree models. Matte low-poly limestone, litter, moss, downed wood, exposed roots and frond groups are temporary procedural assets. There are no new downloaded art assets. Timber follows the supplied runs. Bank classes control material and exposure on the existing grade. There is no second vertical wall or independent bank collider.
- Distant silhouettes and recipes stay resident. Detailed foliage instances enter by 125 m patches at 205 m and retire at 254 m, beyond the scaled fades. Small groundcover, brush and crown distance bands use the existing quality controls. Only selected nearby groups cast detailed shadows. Movement updates check distance every eight metres or on ownership change. This is bounded corridor streaming, with neither county-wide actors nor asynchronous disk paging for the whole world.
- Verify one Unreal process at a time. Check surveys cooked contact with all road patches initially available, then exercises the moving window, six crossings and six recoveries. Traverse advances normal coupled fixed steps in accelerated batches, with a full stop/restart and two shoulder departures. Views captures real helmet images. Pace uses real-time steps without screenshots. A label such as Pace4-6.4-4367-Down selects layer, decimal hour, station and direction. Layers 0–4 add terrain, road and timber, vegetation, shadows and fine detail cumulatively. Layer 0 omits the corridor visually while retaining the invisible CPU tire surface for matched movement. The seam checks and bend coordinates are acceptance fixtures specific to FC-0079.
- The report separates the first two timed seconds from the warm distribution. Startup, asset creation and shader cache time are separate. GPU, game and render timings can overlap. Render time can include waiting for the GPU. Device memory from nvidia-smi includes other applications. Tests use fresh profiles, sound disabled, uncapped offscreen 1920×1080 DX12, TAA 100%, graphics level 2 and 30 Hz mirrors. These runs do not certify audio, physical hardware, peak riding speeds or sustained performance in every direction.

## What was measured · 22 December 2026

On the target Ryzen 7 5700G, 32 GB RAM and RTX 3070 8 GB, the original Fire Tower D control ran before any implementation. The recorded M6 DDrive passed 74,738 checks. For DPace warm rounds 1–3, QT recorded 641 frames averaging 16.82 ms with p95 23.58 ms. WO recorded 751 frames averaging 15.89 ms with p95 22.63 ms. Local evidence is under Saved/FireTowerM6/SaddleGapBaseline01. These are hardware controls on another road.

The preflight verified 849 SHA-256 entries. The supplied GDAL validator passed all 576 cells, including neighbor borders. Two extended builds in separate folders (SaddleR07 and ReplayR07) matched byte-for-byte on all ten generated files. Surface.bin covers 34.85 km² with 270,195 vertices and 539,794 triangles. The lane and shoulder coordinates match the source, with all 33,316 stitch edges checked. The maximum lane triangle grade was 7.96%. At R03 the local radius is 7.13 m at 1 m sampling and 15.46 m at 5 m. That authored kink remains in place.

Within the initial review window, ownership passes from 19_13 to 19_14, back to 19_13 and back to 19_14 at 3,130.810, 4,354.737 and 4,553.659 m. Runs 48452 using the short bake passed 43,846 survey and ride checks and 291,851 traverse checks before extension. Runs 35716 using the extended bake passed 43,846 and 535,091. On the latter:

- All six seam approaches and six recoveries passed. The 929 survey rays differed from the CPU mesh by at most 0.0167 mm and 14 moving window comparisons by at most 0.019 mm. These are local numeric agreement checks, not absolute survey accuracy.
- The tire sweep covered 10,285 pairs with 892 mixed-surface samples. The largest sampled height change was 3.179 mm over a 2 cm lateral and 4 cm longitudinal increment. Both departures reached full earth contact, then rejoined. The accelerated fixed-step runs took 356,702 steps including both full directions. They stopped and restarted near 3,205.6 and 3,205.1 m. Maximum consecutive actor pitch change was 0.02437°. Test speeds peaked at 3.763 m/s. Neither steering feel nor camera comfort at riding speed is certified.
- The 186,627 placement records included 108,805 trees, 37,319 brush and 40,503 detail sites. All had surface support and none were rooted in lane or shoulder. There are 13,262 solid trunks and 52,314 additional ground tufts. The offline canopy disk coverage estimate was 96.08% for the sampled area. The proxy sight-line test intercepted 1,047 of 1,388 rays. These are geometry proxies, not measured pixel coverage. The extended traverse added 380,982 and retired 356,680 detail instances over repeated visits, peaking at 44,591 live.

### Frame budget

Before optimization the same noon station 3,120 m on the short bake gave these cumulative samples in run group 1636.

| Enabled layers | Mean frame ms | Mean GPU ms |
| --- | ---: | ---: |
| Terrain | 8.67 | 6.23 |
| Add road and timber | 9.11 | 6.83 |
| Add woods | 19.90 | 19.04 |
| Enable shadows | 26.57 | 25.69 |
| Add ground details | 26.31 | 25.37 |

The small negative final delta is within run variability. The expensive steps were foliage and shadow rendering. With detail activation and distance bands tuned, group 48452 on the same short bake recorded 60.71 FPS at noon, 68.89 at wooded dawn, 51.62 at Golden Hour and 109.63 at night. The first R07 extension at c701c3f (35716) fell to 51.41, 61.03, 42.76 and 106.54 FPS respectively. The extended bake forced a second look at the cost of trees beside distant portions of the same road.

### Review build 0716002

The editor rebuilt with eight actions (Build-20261222-213926-50392, Win64 Development, nonpreferred MSVC warning). The game module SHA-256 begins 322790BA19FE. Trees on distant road legs now use branches up close, capped by camera distance. Inner silhouettes begin at 180 m, before even the lowest tree preset starts fading the detailed stand. At standard range the detailed stand fades from 400 to 580 m. Close geometry and placement counts were unchanged. The extra silhouette layer increased the number of resident instances and is a time versus memory tradeoff.

The final Check at noon and Check4-22 at night both passed 43,846 checks, including both directions over all three crossings. Traverse4-18 passed 535,091 checks and repeated the full route and shoulder results at low sun. These accelerated checks verify coupled motion. The separate paced runs below use 14 seconds of rendered movement each, with a 2 second settling interval. Time of day and location vary together, so avoid attributing the entire difference to the sky.

| Run group and start | Warm FPS | Mean / p95 ms | Game / render / GPU ms | Max near crossing ms | Process / device peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| 19512 noon 3120 + | 57.95 | 17.26 / 22.36 | 4.60 / 17.25 / 16.44 | 22.87 | 3722 / 4757 |
| 19512 Golden Hour 4543 + | 48.49 | 20.62 / 24.61 | 4.53 / 20.62 / 19.37 | 24.37 | 3744 / 4552 |
| 21648 dawn 4367 − | 65.92 | 15.17 / 19.67 | 4.53 / 15.17 / 14.34 | 19.34 | 3727 / 4507 |
| 21648 night 3142 − | 109.16 | 9.16 / 12.07 | 4.33 / 9.16 / 8.20 | 10.91 | 3670 / 3861 |

Each run saw one recorded ownership transition and zero dropped steps. Crossing maximum includes two frames either side of the change. The highest frame in the first two timed seconds was 37.30 ms. Scene construction alone took 1.396–1.604 s during these runs, separate from editor launch and initial shader loading. The CSV retains three rejected earlier diagnostics in group 24544 where seeking a time had left a daylight sky active. The runner now selects and verifies the preset and clock explicitly.

Do not expand county-wide yet. The short tests do not meet a sustained 16.67 ms budget. Low sun needs roughly 4 ms off the mean and 8 ms off p95. Unreal reported a virtual shadow map non-Nanite marking queue overflow in four of the eight final processes, including the low-sun timed run. Next isolate shadow casters by foliage tier, measure page invalidation and compare clustered shadow proxies at the same density. Then test faster, longer rides both ways with mirrors, audio and the rider's saved settings before deciding the next performance gate. A full network still needs asynchronous terrain and obstacle residency, junction and bridge import and floating-point precision tests beyond the corridor.

The local gallery shows 15 final daylight helmet views and five additional light comparisons from the preceding build, all rendered by Unreal. No exposed seam or lifted lane was apparent in the inspected frames. At 3,194 m heading uphill, the low beam lights the bank and rail but leaves very little lane light. Removing fine detail did not resolve it. The road climbs approximately 7% there and the measured lane normals all point upward. The same material lit normally at 2,400 m and at 4,600 m in reverse. The exact cause remains open. Keep the existing motorcycle optics for this test and compare the R03 approach in motion with both beam settings. Continuous visual popping, head motion, steering feel, sustained slides, controller and listening approval remain personal checks.

Startup is a separate issue. Before paced measurement the engine's init counters reported 59–75 discarded fixed steps and maximum frame deltas of 346–392 ms across the four processes. The zero-drop result applies only to the timed rides. Keep the catch-up cap. Profile startup asset creation and initial shadow requests before broadening residency.

### Existing rides

On 0716002 the original Fire Tower comparisons ran through Tools/VerifyFireTowerM6.ps1 with trial SaddleGapPost01. DDrive passed 74,738 checks with six movements and three recoveries. EDrive passed 76,069 with six movements and five recoveries. The targeted Tools/VerifyFireTowerM5.ps1 -Stage Regression suites County60 and Pitch both passed at c701c3f and 0716002. The final results file under Saved/Automation/Regression/20261223-034741-177-10368 records 25 warnings per suite. Full regression, packaging and public release work were not requested or run. The development build uses the existing game shell, editor binaries and a separate profile.

The separate full-screen development shortcut was launched with sound enabled. The runtime log showed the manual MT-07 in cell 19_13, 18:00 fixed light from the copied profile, gamepad selection, local recording loaded, V2 recorded layer active, 20 loops, six impact layers without fallback and stereo environment active. The original profiles and shortcuts remain separate. This confirms runtime selection, not listening approval.
