# Saddle Gap R07 rendering review

Local Development Editor experiment. Human reviewer — Tyler. Base `37fdad4`, same ride code as `0716002`. The existing fullscreen shortcut, R07 bake, settings and recordings were left in place. No changes to the controller, camera tuning, road, collision, grip, headlight optics or shared display defaults.

## How to reproduce

Use one Unreal process at a time. Run the following at project root in PowerShell with the existing local R07 data. Evidence stays under `Saved/SaddleGap01/Runs` in timestamped folders. Keep those folders private. Personal mode copies local audio, tuning and preferences. Its expected sky here is specific to the reviewed profile.

```powershell
$verify = './Tools/SaddleGap/verify.ps1'
$paths = 'Pace4-18-4543','Pace4-12-3120','Pace4-6.4-4367-Down','Pace4-22-3142-Down'
& $verify -Runs ($paths * 3) -Seconds 14 -Label Repeat
& $verify -Runs Check,Check4-22,Traverse4-18
& $verify -Runs Film4-12-3120
& $verify -Runs Film4-22-3194 -Extra '-SaddleBeam'
& $verify -Runs Check4-18 -Personal -Extra '-SaddleFast -SaddleMirrorTrace'
python -B Tools/SaddleGap/report.py Saved/SaddleGap01/Runs '*-Repeat'
python -B Tools/SaddleGap/ride_report.py
python -B Tools/SaddleGap/mirrors.py
```

Pace is the original closed-loop manual launch from rest, approximately 3–4 m/s. The faster proof uses normal manual simulation with automated throttle, brake, clutch and steering, adapting speed and steering preview to the loose surface. The harness parks the pawn for staging, uses normal pawn tick during pause and recovery and otherwise advances the live ride once per frame. Its Start presses are simulated. It does not establish human controller feel.

## Baseline and isolation

Windows, UE 5.9 Development Editor game, RTX 3070, DX12 SM6. Baseline module SHA-256 starts `322790BA19FE`. Matching 1920×1080 offscreen runs, uncapped, no sound, TAA 100%, grass/trees/shadows 2, mirrors 30 Hz, layer 4. The first two seconds are excluded from the 14 s sample. Times below are milliseconds. Device memory is peak total usage sampled approximately once a second via nvidia-smi, including other apps. A crossing maximum includes two frames either side of a change in surface owner.

| Before · series 53480 | FPS | Mean | p95 | p99 | GPU | Game | Seam | Mark warning |
|---|---:|---:|---:|---:|---:|---:|---:|---|
| 4543 golden |49.74|20.10|24.17|28.69|18.66|4.87|24.31|start|
| 4543 noon |67.78|14.75|19.25|20.36|13.93|5.13|18.17|start|
| 3120 golden |45.94|21.77|27.75|30.33|20.44|4.78|24.24|start|
| 3120 noon |59.79|16.73|21.56|22.61|15.96|4.54|19.51|none|

Three of four logged marking overflow on frame zero, none logged a new line after staging. The previous personal ride also logged it during play. UE latches messages and holds a screen warning for ten seconds after the latest event. A single line cannot count affected frames. UE's VSM CSV flags also missed the earliest startup messages. Both sources were checked. No evidence of physical page pool exhaustion.

On the extended bake at 4543 golden, layers 0 through 4 averaged 9.73 / 9.09 / 10.17 / 20.70 / 20.10 wall and 6.25 / 6.40 / 9.43 / 19.39 / 18.66 GPU. Marking warnings began with layer 3. With `-CsvFrames 300 -Extra '-SaddleBounds'` and page area diagnostics, the all-caster shadow depth pass averaged 9.75 ms. Separate omissions in the same view yielded the following.

| Omission | Shadow depth ms | Mark log |
|---|---:|---|
| Both detailed tree bands |1.38|yes|
| Near trees |3.19|yes|
| Outer trees |7.89|yes|
| Brush |9.50|yes|
| Terrain |9.53|no|
| Gravel corridor |9.59|yes|
| Rail batches |9.35|no|
| Bike projector |9.18|yes|
| Non-Nanite coarse inclusion off |9.60|yes|

The canopy silhouettes and ground litter already had casting disabled. Both headlight projectors were non-shadowing. Caster visualization, tagged local bounds and page diagnostics showed large overlap on trees on nearby legs, including 222 for a loblolly in that probe. Batch membership matters. A later jump to 3082.81 triggered the warning again with localized terrain. Omitting trees, timber or terrain individually cleared that jump. No single plant type or lamp explains all failures.

Use `-Commands 'r.Shadow.Virtual.NonNanite.NumPageAreaDiagSlots 12,r.Shadow.Virtual.NonNanite.LargeInstancePageAreaThreshold 8'` with CSV and bounds, then `python -B Tools/SaddleGap/shadows.py '*Probe*'`. Original caster omissions are development diagnostics. To compare against the original all-patch range use `-SaddleOmit=Window`. Use `-SaddleOmit=Cache` to test invalidation independently. CSV finalization itself caused stalls exactly at the end of captures. No profiler or motion capture was used for final timings.

## Final implementation

* `SaddleScene.inl` keeps the long ground and road surfaces as receivers. The lane, shoulders and apron no longer cast. Near ground and bank patches enter shadow work when the closest point of the 160 m patch box is within 84 m and retire beyond 114 m. The pre-existing 8 m movement check avoids constant toggling. This bounds relief casting but can miss a distant ridge's long cast shadow at grazing sun. The original visible and collision sections remain intact.
* `SaddleWoods.inl` streams detailed crowns in 500 m blocks and keeps brush and floor in 125 m blocks. A fixed-seed permutation per tree model within each block disperses heavy adjacent instances across VSM workgroups. Placements, support queries, crash registrations and cull distances are unchanged. There are still 3,594 near, 11,366 middle and 93,845 far trees, 13,262 solid trunks, 37,319 brush, 40,503 detail and 52,314 fringe placements. Larger blocks can retain more off-camera transforms. No permanent thinning or shadow proxy remains.
* Rigid shadow invalidation lets UE reuse foliage depths through small material wind motions. Real instance changes and moving sun still invalidate them. Leaves retain their visible motion. The finest shadows can lag individual twigs. A smaller hidden-mesh experiment barely helped after caching (15.65 vs 15.77 p95 in separate instrumented runs), so it was removed. The build retains the full boughs. No warning switches, pool changes or queue changes.
* Stationary and moving steering sweeps at noon, 3120 m, showed a dark stippled residual on newly uncovered gravel at the grip. The pattern persisted with mirror captures disabled or frozen, with FXAA at native resolution, without motion blur and with previous steering transforms supplied explicitly. Motion vectors followed steering and the camera, with disocclusions visible around thin edges. The raw rear target was sharp relative to its size. Both glass panes sample a shared deferred capture. This was a separate issue from capture timing.
* Setting `r.AOUseHistory 0` removed the stipple in the diagnostic. The dedicated R07 game world instead uses a tagged 0.18 distance-field occlusion history weight (engine default 0.85) and removes it on cleanup. This can expose some fine shadow noise. It never writes a global project default, changes TAA or runs in an editor viewport. Head motion, speed effects and camera transforms are unchanged.
* `SaddleRear.inl` advances the next mirror deadline by the requested period, skipping missed time on hitches. It refreshes on reset, rigid exit, jump and rate changes, at most once per rendered frame. Matched instrumented passes without screenshots at 4543 golden measured 27.08 to 30.03 Hz, p95 interval 43.64 to 36.64 ms and no duplicate captures. Diagnostics use `-SaddleMirrorTrace` with or without `-SaddleOldMirror`. Use `-SaddleMirrorRaw` separately for readback. The interim timing comparison preceded the final tree order change.

## Fullscreen ride and inspection

Win64 Development game module `6FCC54EB3800`, revision `f30afb8`. Build-20261222-224350-38708 linked after four incremental actions. Toolchain warning about newer MSVC 14.52 and the bundled Fab plugin dependency warning remain. No packaging, project-wide configuration changes or publishing.

The isolated 55824 Personal course ran 80.3 seconds at 18:00 fixed, TAA 100%, level 2, mirrors 30 Hz, fullscreen with a copy of the local preferences and audio. Audio output opened and the engine reported a recorded V2 layer active. Controller Start paused and resumed at 4313.809 m after 3 s with unchanged pose and executed steps. The harness used six real crash/recovery transitions. The startup and all six reset frames had an immediate capture and no duplicate. Pause deliberately interrupts the rear-camera cadence. No marking warnings at startup, before pause, during pause or after resume, no pool warning, no additional dropped steps. All 36,171 checks passed.

| Crossing | Forward m/s | Reverse m/s | Forward peak ms | Reverse peak ms |
|---|---:|---:|---:|---:|
|3130.810|7.323|7.776|16.33|15.95|
|4354.737|7.166|7.879|15.99|15.49|
|4553.659|7.072|7.901|13.80|13.39|

Peak uses ±2 moving frames around the first tire straddle. With mirror tracing, the 4,315 moving frames at ≥2 m/s averaged 77.69 FPS and 12.87 ms. p95 was **17.81 ms**, p99 32.48 and peak 50.10. Slow frames clustered during the first staging transition. At 4532.9 m the outlier coincided with 51.16 ms game time and 10.17 ms GPU. This does not identify a specific subsystem as its cause.

Earlier fast trials with the low-speed direct-bar fixture lost balance on gravel. A short assisted steering preview then overcorrected into the shoulder. Extending the automated preview fixed the test without changing simulation, contact checks or rider controls. An intermediate build passed the support checks but still triggered a marking warning on staging and in the accelerated traversal. Those failures were retained locally.

## Uninstrumented timed passes

Series 55824. Three independent starts per reference. Each passed the sky, clock, direction, station, layer, display settings, duration and single crossing checks. The first columns are per-metric medians. The last two are the worst values across repeats.

| Hour / station / direction | FPS | Mean | p95 | p99 | GPU | Game | Max seam | Peak device MiB |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
|18:00 / 4543 forward|83.78|11.94|15.04|16.91|11.06|4.54|16.08|4951.0|
|12:00 / 3120 forward|78.43|12.75|16.43|17.98|11.84|4.66|15.61|4930.0|
|06:24 / 4367 reverse|79.69|12.55|17.05|20.1|11.6|4.45|16.16|4992.0|
|22:00 / 3142 reverse|108.89|9.18|12.28|13.72|8.12|4.36|11.82|4364.0|

| Start (local) | Path | FPS | p95 | p99 | GPU | Game | Peak device MiB | Seam | Init lost | Settle lost | Warm lost | Mark / pool |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
|224914|18:00 / 4543 forward|86.2|14.66|16.85|10.83|4.54|3640|13.32|58|0|0|0 / 0|
|224950|12:00 / 3120 forward|84.68|15.3|16.89|10.92|4.74|3484|13.48|56|0|0|0 / 0|
|225026|06:24 / 4367 reverse|79.69|17.05|20.33|11.6|4.69|4001|14.12|68|0|0|0 / 0|
|225105|22:00 / 3142 reverse|105.59|12.38|16.26|8.12|4.99|3833|10.81|91|15|0|0 / 0|
|225141|18:00 / 4543 forward|77.51|16.8|20.04|11.96|4.64|4498|16.08|60|0|0|0 / 0|
|225218|12:00 / 3120 forward|77.37|16.79|17.98|12.04|4.66|4806|14.83|59|0|0|0 / 0|
|225253|06:24 / 4367 reverse|81.98|16.82|18.62|11.34|4.29|4712|14.87|63|0|0|0 / 0|
|225329|22:00 / 3142 reverse|108.89|12.07|13.03|8.19|4.36|4045|11.82|56|0|0|0 / 0|
|225404|18:00 / 4543 forward|83.78|15.04|16.91|11.06|4.38|4951|14.03|55|0|0|0 / 0|
|225440|12:00 / 3120 forward|78.43|16.43|18.12|11.84|4.58|4930|15.61|58|0|0|0 / 0|
|225515|06:24 / 4367 reverse|78.83|17.61|20.1|11.78|4.45|4992|16.16|60|0|0|0 / 0|
|225551|22:00 / 3142 reverse|110.34|12.28|13.72|8.09|4.25|4364|9.37|62|0|0|0 / 0|

Init lost comes from the engine initialization counter. Settle lost is the change from Pace start through the first 2 s. Warm lost is the remainder. The init counter may overlap settling. Do not add those counters. A 188.24 ms render-thread stall at 0.38 s in the first night run accounted for 15 settling steps while stationary.

## Verification and limits

All 23 Saddle Gap runs of the final binary (local series 29260 and 55824) passed, with no marking or pool warning lines. The accelerated `Traverse4-18` passed 535,091 checks in both directions with two shoulder departures and rejoins. Day `Check` and night `Check4-22` each passed 43,846 checks including 929 rays, worst difference 0.0167 mm against the in-game support survey. The three repeat cuts were 3130.80952, 4354.73679 and 4553.65867 m. These are simulation consistency tests, not physical validation.

At 4543 m, two instrumented runs sampled 480 frames apiece with no marking or pool bits. After excluding the first 80 profiler frames, the fixed 18:00 pass averaged 92.35 requested pages, 1.41 static and 84.67 dynamic invalidations, 775 drawn non-Nanite instances and 1.88 ms shadow depth. Cycling from 18:00 averaged 82.62, 1.13, 75.23, 721 and 1.71 ms. The comparable pre-fix probe averaged 87.68, 1.72, 82.14, 2918 and 9.75 ms. Dynamic invalidations remain substantial. Most of the saving is fewer instances redrawn per pass. In the final fixed sample the base pass took 2.26 ms, shadow projection 0.52 ms and TAA 0.24 ms. No profiler timings were substituted into the reference series.

Against the supplied warm references, median p95 went from 24.61 to 15.04 ms at golden hour, 22.36 to 16.43 at noon, 19.67 to 17.05 at dawn and 12.07 to 12.28 at night. Night was slightly slower. Dawn missed 16.67 by 0.38 ms. All 12 warm passes had zero dropped steps and zero new overflows. Worst crossing frame was 16.16 ms. These short runs cannot guarantee a locked 60 FPS.

Inspected native rendered details of the grips, lever, mirror edges and glass, the rear capture, shadow casters, velocity and reprojection. The matches now show gravel behind moving bars in place of the repeated dark spots. The 15-view golden-hour sweep retained forest depth, rail shading and irregular light on gravel. At R03 (3194 m, uphill, 22:00), low beam catches the bank and rail and high beam reaches higher into the trees. The near lane is still dim, consistent with the pre-existing low-beam screenshot. This needs separate headlight and material investigation. The local comparison is `Saved/SaddleGap01/RenderingReview.html` and requires its sibling Runs directory. Full reference measurements are in `Saved/SaddleGap01/Render.csv`.

## Regression and rider handoff

On the same f30afb8 Development Editor build, County60 and Pitch passed in 41.35 and 35.18 s respectively (25 warnings each, local report `Saved/Automation/Regression/20261223-045937-488-57768/results.json`). `Tools/VerifyFireTowerM6.ps1 -Trial SaddleRender01` passed for stages DDrive (74,738 checks, six movements and three recoveries), EDrive (76,069 checks, six movements and five recoveries) and Original (3,281 checks). These are targeted regressions. The full project suite and physical hardware validation were not run.

Use the existing project-root **Ultimate Flint County - Saddle Gap.lnk** for the personal ride. At the default golden hour, swing the bars against light gravel, then ride past dark trunks and compare the solid stalk edges with the glass. Pause, resume and recover. Check for a yellow marking warning and for abrupt relief-shadow changes on the return leg. Human controller and appearance approval are open.

Before extending the corridor, repeat the long route with game-thread tracing to isolate the 50 ms outlier and capture dawn under matching load. Aim for p95 at or below 16.67 ms without overflows or additional simulation losses, retaining the current forest and gravel. Review R03 separately against the same 22:00 camera and exposure before changing lighting.
