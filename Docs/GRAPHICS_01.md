# Graphics 01 | Flint County

## Review scope

Tyler reviews this reversible Phase 4.2 experiment on the Landing and Fields ride at `d08574b`. The design check favors road cues and readable instruments in motion, keeps the farm, access and canopy transitions recognizable in both directions, and stops at the developed district. No changes to handling, collision, land use, original placements, audio or roadmap. Use the existing owner's joined yard and material inputs. Neither private inputs nor captures ship in this branch.

## Canoe Landing stability follow-up

Tyler still saw pronounced flicker in the first revision, looking straight through the turnaround at the trail. Treat the earlier return-only test below as diagnostic. It missed the rider's worst view.

The running clock previously enabled both shade stabilization and the wider near shadow cascade. Fixed light disabled both, although the rider was still moving. In Graphics 01 development rides the fixed clock now retains both protections. The two-cascade 512 m setup puts the first split at about 44.5 m instead of 22.3 m. The title stays excluded. Native TAA at 100% replaces TSR at 80% for Ultra, with no change to sharpening, foliage, mirror resolution or clock. Existing exact named Ultra profiles follow the new pair in memory. Custom profiles remain untouched. To compare the previous AA, select TSR at 80% manually. A keeps the entire legacy path. Epic describes [temporal aliasing in motion](https://dev.epicgames.com/documentation/unreal-engine/temporal-super-resolution-in-unreal-engine). A thin-geometry TSR study with longer history ran slower and spiked on a different pose. It was excluded.

For a focused regression use a fresh guarded Graphics 01 B **test** directory and `-CountyTest -GoldenHour -GraphicsRideCap -P021ShadeCheck -P021Samples=72 -P021Live` at 1920 × 1080. Use offscreen game mode with the regular Ultra ride flags. This probe saves poses and scalar statistics only. Never include readbacks in a timing run.

| Check | Extra arguments | Pixel RMS | 8×8 RMS | Peak | Events |
| --- | --- | ---: | ---: | ---: | ---: |
| trail | `-P021Start=63 -P021At=145 -P021Left=480 -P021Top=128` | 0.119 | 0.016 | 0.28 | 0 |
| approach | `-P021Start=63 -P021At=119 -P021Left=480 -P021Top=130 -P021Slow -P021ShortApproach -SaddleCheck -MapCDrive -MapCRoute=11 -MapCReal -VergeSettle -PaceSingle -VergeRoad=63 -VergeFrom=119` | 1.001 | 0.108 | 7.74 | 1 |
| return | `-P021Start=-63 -P021At=108 -P021Left=0 -P021Top=130` | 0.136 | 0.020 | 0.47 | 0 |

Run `python -B Tools/MapC/graphics01_flicker.py trail <check-folder>` for each case, changing the view argument accordingly. RMS uses the smaller excursion on either side of each peak or trough, zero otherwise. The previous trail sample at the same pose gave 0.453 pixel RMS, 0.084 block RMS and 5.2 peak. The live approach samples vary in start pose and travel, so compare only as a trend. Reject the original 82 m leg close to the dead end and avoid powered starts on the gravel cap, which fails the asphalt assertion. The short approach flag permits a shorter test leg only where at least 12 m remains. No ride surface or wheel checks changed.

UE 5.9 Win64 Development Editor, local incremental build. FC-0022 from 90 m, copy of previous B preferences at fixed golden hour, 60 cap, no recording. 59.99 FPS, P99 17.27 ms, worst 17.62 ms, GPU 12.85 ms, no frames over 33.3 ms or dropped steps. Short samples cannot exclude intermittent flashes or cockpit trails. Confirm in motion on the rider display. No packaging or full regression.

### Earlier return diagnostic, before fixed-light and Ultra changes

Retest against `434a69c`. With the camera and clock locked, the previous Saddle cockpit override kept only 18% of the prior distance-field ambient occlusion (DFAO) estimate while Unreal rotated four sample positions. Disabling DFAO stopped the large flashes but lost canopy depth. Native resolution, disabling screen-space AO or disabling reflections did not solve it. Graphics 01 now uses UE 5.9's 85% history weight in the ride world. A keeps 18%. Neither setting is saved. The change leaves the rotating samples, exposure, shadows, vegetation and anti-aliasing intact.

Use B Ultra at 1080p, 60 Hz simulation capture, `-P021Start=-63 -P021At=108 -P021Capture -P021Samples=72 -P021Top=130 -P021Left=0` with `-GoldenHour -P021Lock`. For the moving pair use the route 11 slow roll with `-P021Slow -AfterDarkHour=18.6 -PaceClock -VergeRoad=-63 -VergeFrom=108` instead of the lock and fixed hour. Confirm identical poses and solar angles between versions. In each 960 × 360 crop count 8 × 8 block means whose luma (0.21 R + 0.72 G + 0.07 B) reverses by more than six codes on both sides of one frame. These are block events, not whole-screen flashes.

| Check | Original | Corrected |
| --- | ---: | ---: |
| Fixed 18:00, all blocks | 275 | 0 |
| Fixed, canopy [0,720) × [0,200) | 196 | 0 |
| Fixed, shaded ground [0,200) × [224,320) | 11 | 0 |
| Moving, running clock, all blocks | 128 | 31 |

Mean fixed canopy and shaded-ground luma changed by less than 0.05 codes each. Motion also moves real edges through blocks. Check residual shimmer and possible history trails around the mirror and cockpit in a personal ride before closing. The earlier review media and performance tables below predate this correction.

## Original Graphics 01 reproduction and measurements (before follow-up)

Build MotorcycleSimulatorEditor Win64 Development for UE 5.9. Start all three comparisons from **Landing and Fields B**, never the older frontage-only A. Keep DX12/SM6, 1920 × 1080, no ray tracing, the same seed, day cycle, manual MT-07, V06, Lighting 01, Performance 01/02/02.1 with Canopy, Steady, Travel and Dusk, plus Materials 01 and LandingFields01. Use separate profile directories.

* A retains the original command line, TAA 100%, 0.35 sharpening, 16× filtering and 576 × 176 rear feed.
* For B/C append `-Graphics01 -GraphicsPreset=2` / `-Graphics01 -GraphicsPreset=3`. Keep both Lumen Allow overrides off, omit legacy command overrides for sharpening, AF, sync and cap. The preset flag seeds a new profile. Saved v2 settings take precedence. On launch after saving omit the initial hour override to respect the saved clock choice.
* Use Pause → Display & Graphics or F5. Tab or LB changes F5 pages. Enter/A applies, Esc/B cancels. Window changes need confirmation within 15 s. Desktop borderless follows desktop size. Resolution chooses supported window sizes. The separate v2 file imports the old camera, clock, comfort and lighting values, leaving the original file untouched. Roll back by choosing A or removing the two new flags and returning to the original profile.

## Runtime audit

The project default AA method is overridden at runtime. The control actually uses TAA, no dynamic resolution, two conventional directional maps with 2048 maximum resolution, 512 m reach and a moving-sun split exponent of 10.5. VSM and Nanite are off on the approved raster fallback path. HZB instance occlusion is on. Lighting 01 uses authored sky, sun, local lamp and exposure curves with automatic exposure off. The scene overrides SSR quality to 78 and intensity to 95. The control's startup scalability 8× AF becomes 16× after launcher execution. Cloud, fog, bloom, rear view and periphery must be checked in gameplay, independently of the project defaults.

The control and candidate use a single persistent, deferred rear capture. Two glass meshes sample different UV regions. The camera retains 70° horizontal field, 360 m reach, 2.5 LOD factor, the day/night fill and the original cadence scheduler. The controls adjust target size at the original 36:11 aspect and refresh independently. Readback checksums sample disjoint 112 × 64 interiors at the same relative centers at every size, including frames with no request. They verify fresh images bound to both glass materials at submission, not monitor scanout.

The post-tonemap shade history stays in display coordinates. The velocity input supplies the primary depth rect. Reconstructed pixels map back to the jittered depth grid. The nearest of the surrounding four taps protects the cockpit boundary from landscape history. Native TAA retains the original lookup. Camera cuts, changed method, broken continuity or a changed primary size invalidate history. Non-temporal AA and unknown layouts bypass stabilization. Mirrors never reuse the rider's history.

## Measurement protocol

Use the guarded storage runner with one game at a time. For the real-time route add `-CountyTest -CountyReloadGraphics -LiveTest -SaddleLayer=4 -MapCLand -MapCRegion -SaddleCheck -MapCDrive -MapCRoute=11 -MapCReal -VergeSettle -LightingPace -PaceMetrics -AfterDarkHour=18`. No images during timing. This drives FC-0022 from 70 m and 90 m and FC-0202 from 143 m. Replace LightingPace with `-PaceSingle -VergeRoad=202 -VergeFrom=440` at noon for the field pass. Add `-P2Delivery` separately for mirror readbacks. The diagnostic build uses the existing 120 Hz ledger, station checks and original route validity thresholds.

For isolated variants on one explicit single segment use `-StudySequence=aa:1~aa:1+scale:90` and an explicit hour. Pass zero is the launch configuration. Subsequent variants start from that same reference, re-stage, reset the hour and warm again. For matched fixed poses use the same sequence with `-StudyViews` and one copy of the same pose per configuration in the existing StandViews input. Never pool timings across different study settings. The `-Study_<field>=<integer>` overrides are test-only. Use `-ExperienceTest -CountyTest -Graphics01 -GraphicsSettingsTest` on a clean isolated profile and add `-CountyReloadGraphics` on the second process for persistence.

Run `python -B Tools/MapC/graphics01_metrics.py --json <check folders>`. Discard the first five seconds **of each leg** for percentiles, keep all simulation steps. Use nearest ranks, reciprocal mean frame time, and the reciprocal of the mean slowest 1% and 0.1% of frames, rounded up to whole frames. CPU, GPU and render times overlap. GPU memory samples are device-wide. A first-pass spike after changing a setting is distinct from a warmed hitch. Use `python -B Tools/MapC/graphics01_review.py <private manifest>` for the local viewer.

## From blades to the treeline

The original light blades faded over 21–58.8 m with an 82 m streaming radius. The generation strip itself tapered from 14 to 37 m laterally. Extending the rendering range by itself helped along the road but left an obvious smooth field beyond it. The final Graphics 01 world combines three scales.

* Keep all 834,406 Roadside 01 placements. Keep the 46-root near layer. Ultra extends the lighter 23-root fade to 31.5–88.2 m and Cinematic to 37.8–105.84 m. The 118 m page radius includes travel between updates. Performance and Balanced retain 58.8 m. The range setting applies live.
* Keep long seed heads off the immediate shoulder. Use a separate seed and jittered grid for 16-triangle clumps, 239,087 placements across the district. Cull within the existing detail pages at 160 m on standard grass and 190.4 m on extended grass. Exclude steep ground, reserved openings, occupied surfaces and edges with insufficient clearance. Use the existing clipped blade shader, no added shadows or physical bodies. This gives parallax and breakup without covering every hectare with dense near blades.
* Continue the perceived cut into the far field on the original ground triangles. Reuse the local #02 grass color and normal at a larger footprint, blend world-anchored swaths, variable moisture and dry patches before the original road seam function. Fade the high frequencies at grazing angles. Preserve #07 litter and the original soil and crop treatment. The initial shader alone lacked depth. The first tufts were too bright. Shorter, less straw-colored tips and a broader green and dry mix reduce the visible band. At grazing angles the most distant ground remains a shaded surface. There is no displacement, changed terrain or new physical grass.

For a licensed local checkout with Materials 01 and its original inputs already staged, run the existing CreateCountyArt commandlet with `-Materials01Only -Roadside01 -DistanceFieldGrass` and rendering enabled. This creates only `/Game/ArtLab/Materials01/M_FieldDistance`. Keep this generated asset local. Without it the candidate falls back to M_Field with a warning. Look for the selected field path, three blade bands and the field clump count in the launch log. Use Workshop Drive looking toward the workshop with identical sunlight to judge continuity. No GIS edits. The original lane and parking graphs and unflagged rides keep their bindings.

## Rendering decisions

Use B first. The B shortcut seeds 60 FPS, VSync off. C is an uncapped visual reference. All four presets use both live 30 Hz panes, the established tree visibility, 16× AF and the same seasonal light, audio, crop placements, roads and simulation. Image presets leave the rider's cap, VSync, display mode, exposure, motion comfort and clock choices alone.

| Setting | Performance | Balanced | Ultra | Cinematic |
| --- | --- | --- | --- | --- |
| AA and internal scale | TAA 75% | TSR 75% | TSR 80% | TSR 100% |
| Primary pixels | 1440 × 810 | 1440 × 810 | 1536 × 864 | 1920 × 1080 |
| History, sharpening | standard, .15 | standard, .10 | standard, .10 | TSR 200%, .10 |
| Shadow atlas limit and range | 1536, 512 m | 2048, 512 m | 2048, 512 m | 4096, 600 m |
| AO, screen reflections | off | low | low | highest |
| Fog | existing | existing | existing | volumetric |
| Static mesh LOD scale and mip bias | 1, 0 | 1, 0 | 1, 0 | .8, −.35 |
| Rear render target | 576 × 176 | 648 × 198 | 720 × 220 | 864 × 264 |
| Fine grass fade end | 58.8 m | 58.8 m | 88.2 m | 105.84 m |

The initial maximum trial gave 48.9 FPS, p99 24.68 ms and 20.54 ms GPU. Its high sample count and fog are useful for judging small detail, expensive for play. Preserve the cool shadows and warmer sky. Keep the manual exposure, lighting curves, restrained bloom, peripheral speed choice and readable instrument focus. There is no automatic lens focus, motion blur requirement, color LUT, artificial sharpening of foliage, altered sun path or new light. Screen reflections are independent of the motorcycle's rear view. No HDR, VRR, frame generation, DLSS or Reflex claim. No new plugins, OS settings or control panel changes. The existing SDR path was evaluated offscreen, so sync tearing, display latency and HDR output need a monitor test.

### What changed frame cost

These are exploratory differences of median GPU milliseconds on FC-0022 at 90 m, with captures off and five seconds discarded per variant. Tests preceded the later pasture treatment. Compare each to the reference in its own sequence. They do not add linearly. Repeated controls drifted by up to 0.72 ms in the AA series and 0.04 ms in the feature series. Small differences are directional only.

| Choice | Observed cost | Visual decision |
| --- | --- | --- |
| Native TSR vs TAA, normal history | +1.57 ms | Better branch definition, too little margin at 100% |
| TSR quality 3, 200% history at native | +3.41 ms vs TAA | Reserve for C |
| TSR 75 vs 80 vs 85 | 9.88, 10.50, 10.98 ms | 80 preserves more fine edges than 75 with budget for the rear view |
| TAA 115% vs 100% | +2.05 ms | Poor return for extra pixel cost |
| FXAA vs TAA | +0.34 ms | No temporal stability for moving daylight shadows. Optional only |
| 4096 shadow maps | +0.76 ms and one 62.56 ms warmed frame | Keep 2048 and stabilized splits on Ultra |
| AO and SSR | Turning each off saved 0.28 and 0.15 ms | Keep lower settings for contact and depth. No reliable improvement from the GTAO and screen GI requests |
| 576 or 864 vs 720 mirrors | −0.08 or −0.01 ms | Small relative to noise. Use 720 on Ultra for readable detail. This is the marginal resolution cost, not the cost of all rear rendering |
| Mip bias and sharpening together | +0.18 ms | Restrict negative bias to C. Sharpening alone was not isolated and likely below run noise |
| Volumetric atmosphere | +1.24 ms | Retain the lighter original atmosphere for B |
| Bloom off | −0.20 ms | Keep restrained highlight roll-off |
| 88 vs 59 m fine blades | +0.20 to +0.37 ms at the farm | Keep the extra coverage. 106 m cost +0.45 ms over 59 m |

The lighting and AA runs include active reprojection at 1536 × 864 feeding 1920 × 1080. Native TAA uses the earlier path. SSGI was a diagnostic request on the existing deferred renderer. No proof of an independent indirect pass was established. Lumen and hardware ray tracing remained off. No unsupported vendor control was exposed. Subpixel leaf shimmer and very thin silhouettes can remain in motion.

## Verification on the RTX 3070 desktop

UE 5.9 MotorcycleSimulatorEditor Win64 Development, Ryzen 7 5700G, 32 GB, RTX 3070 8 GB, D3D12 SM6. Measured on local development binaries at 1920 × 1080, with two mirrors and no capture in timing runs. C++ and shader implementation through `f6a3795`. The final incremental build ran four actions. The following comparison uses the first final circuit per preset, 3 × 82 m from rest under a moving evening sun. Total warmed observation about 27 s per preset. GPU and thread numbers are medians, memory peaks are sampled. A is the approved combined control. Fresh image rates come from separate runs at the 90 m start. Each changed both panes on 252 of 252 requested frames with no unmatched changes. Short count windows produce fractional Hz around 30.

| Metric | Baseline | Performance | Balanced | Ultra | Cinematic |
| --- | ---: | ---: | ---: | ---: | ---: |
| Average FPS | 77.98 | 85.02 | 84.49 | 79.65 | 49.12 |
| 1% low FPS | 55.99 | 59.85 | 54.28 | 56.96 | 38.44 |
| 0.1% low FPS | 48.64 | 55.95 | 44.16 | 50.49 | 37.47 |
| Median ms | 12.07 | 10.86 | 11.46 | 11.90 | 21.54 |
| P95 ms | 16.12 | 15.25 | 14.92 | 15.76 | 24.03 |
| P99 ms | 16.86 | 16.11 | 16.62 | 16.65 | 25.45 |
| Worst ms | 24.32 | 18.51 | 27.11 | 21.36 | 26.74 |
| GPU ms | 11.60 | 10.29 | 10.47 | 11.23 | 20.30 |
| Game ms | 4.06 | 3.97 | 4.44 | 4.38 | 4.15 |
| Render ms | 12.06 | 10.86 | 11.46 | 11.89 | 21.54 |
| RHI ms | 2.66 | 2.55 | 2.97 | 2.88 | 3.28 |
| Draw calls | 1096.00 | 1042.00 | 1083.00 | 1091.00 | 1484.00 |
| Peak device MiB | 3928 | 3889 | 3993 | 4068 | 4668 |
| Peak process MiB | 4168.10 | 4232.05 | 4221.71 | 4236.15 | 4241.88 |
| Frames >16.67 ms | 36 | 10 | 21 | 21 | 1128 |
| Frames >33.33 ms | 0 | 0 | 0 | 0 | 0 |
| Left fresh Hz | 30.06 | 30.06 | 30.04 | 30.04 | 29.98 |
| Right fresh Hz | 30.06 | 30.06 | 30.04 | 30.04 | 29.98 |
| Lost steps | 0 | 0 | 0 | 0 | 0 |

| Run | Worst frame at station | Slowest sliding second | P99 ms |
| --- | --- | --- | ---: |
| A | FC-0022 119.5 m | 73 FPS, FC-0022 113–121 m | 16.86 |
| Performance | Farm 214.4 m | 81 FPS, Farm 207–214 m | 16.11 |
| Balanced | FC-0022 146.4 m | 76 FPS, FC-0022 139–147 m | 16.62 |
| Ultra | FC-0022 86.3 m | 75 FPS, FC-0022 149–157 m | 16.65 |
| Cinematic | FC-0022 136.4 m | 45 FPS, FC-0022 129–136 m | 25.45 |
| Ultra repeat | Farm 176.8 m | 76 FPS, FC-0022 108–115 m | 16.97 |

Ultra → A → Cinematic → Performance → Balanced → Ultra. Final uncapped repeat averaged 79.18 FPS, p95 15.99 ms, 1% low 55.73, 0.1% low 51.47 and worst 19.84 ms. Earlier alternating control passes gave 77.52 and 78.71 FPS. Earlier Ultra at 82.61 and 79.86 FPS preceded the distant treatment. Do not treat small differences as guaranteed gains. The more demanding combined A matters. At noon on Farm Lane from 440 m, frontage only gave 83.57 FPS, 15.88 ms p99 and 10.11 ms GPU. Full crops gave 75.53, 18.02 and 11.19. Final Ultra with full crops and grass gave 78.48, 17.02 and 10.96. All final profiles kept 10,557 tree replacements without fallback and 162,097 crop plants. Crop impostors or reducing vegetation were not used.

**60 FPS ride.** On B, 1,625 warm frames averaged 59.99 FPS, median 16.666 ms, p95 16.92, p99 17.13 and worst 17.57 ms. 1% and 0.1% lows were 58.00 and 56.98. No frames above 33.33 ms, all 5,050 physics steps executed. Limiter waiting counts in these wall times. The 783 slight excursions over 16.67 ms totaled 87.7 ms excess. Median render thread 7.88 ms and GPU 11.96 ms. A nominal cap does not guarantee a 16.67 ms deadline.

**Limits.** Ultra clears average and median goals with about 4.8 ms of median margin. P95 misses 15 ms. P99 passes narrowly in the first pooled pass but misses on the repeat, the first wooded leg and the crop route. The frame budget is substantially tighter in those tails. The wooded evening approach was the slowest sustained primary segment. Worst frame at 142–146 m was 17.01 ms on Ultra and 17.04 ms on repeat. Balanced had a 27.11 ms spike just beyond it. No reported texture overflows, measured candidate peak over-budget bytes zero. The control has log checks only. The graphics workload dominates the game thread. Increasing internal pixels, fog sampling, history and shadow cost has a measurable effect. Draw calls and GPU timing suggest reduced pixel work is useful. Hardware overdraw, shader bandwidth, individual GPU passes and presentation latency were not directly measured. Device memory stayed far below 8 GB. A faster GPU is the more promising upgrade for native quality and volumetrics. Extra VRAM alone has no demonstrated benefit here. Treat sparse streaming and foliage aliasing as independent future profiling work.

## Reproduction limits and rider checks

* 11 identical positions, camera orientations, clocks and beam settings across the five configurations, including the workshop, shop, road canopy, turn, gravel, corn, cotton, low and high beam. Still cameras are scripted rider-height views. No claim of controller testing from those captures. Fine leaves and the dithered grass transition are more apparent in C. Corn and cotton silhouettes and the distant hill profiles reflect the current world, including its simpler geometry.
* The original control was checked before the new field art. The opt-in material and clumps are absent from A in the current build. The native scan, soil and occupancy inputs stay private. Earlier exploratory screenshots have their own labels. The over-length initial view list was replaced with 11 valid poses. The first material command wrapper failed parsing before writing the graph. Quoting its option fixed the invocation.
* ExperienceTest with an isolated custom profile passed 33 checks and four restart checks, including state isolation, preset and custom controls, saving and simulated display cancellation, rejection and expiry. Reviewed pause and F5 renders. Real display confirmation, mouse and Xbox hardware interaction, frame presentation and longer personal rides are pending. No packaged build or public release. A game instance can be started from the isolated shortcuts after the current guarded test.

* Motion review uses 72 samples at 60 Hz (1.2 s, 960 × 360 native crops). Check frame numbers, clock, sun angles, position and camera pose before export. A, early B, final B and C share the slow-roll sequence near the trees. A and final B share the noon pavement sequence. All 432 lossless RGB images compared equal to the original samples, maximum paired camera position and time deltas zero. The central green-channel mean absolute change between consecutive frames after settling was 2.08 / 2.24 / 2.87 for A / Ultra / Cinematic under the canopy, 2.34 / 2.24 for A / Ultra over pavement. Includes real camera motion and newly resolved detail. No claim that foliage shimmer is gone.
* On Ultra, both panes changed together at 29.93 Hz with the 60 cap, look sweep and brake pulse, 29.93 Hz at 22:00 and 29.91 Hz beside the fields. Zero mismatches. The short Workshop Drive morning acceleration probe at station 240 m peaked at 13.23 m/s with maximum line error 0.125 m. 106.77 FPS and 15.75 ms p99. This bounded straight does not clear the separate faster route 4 automation issue. Fixed daylight reported cycle off and split bias 22, VSync 1 and limit 90 with 89.95 FPS offscreen.
* Dawn look sweep and partial braking at default render queue vs one-frame lag disabled yielded 76.65 vs 75.39 FPS, p99 17.60 vs 19.50 ms. The measured synthetic input sample to camera update medians were 0.77 vs 0.59 ms. Keep defaults. These CPU timestamps exclude device polling, GPU and display latency. No steady idling freshness proof, full panic stop, maximum lean, sustained high-speed test, long streaming soak or physical validation. The moving checks do not establish those cases.
* For personal review compare the Workshop Drive pasture looking toward the doors, then the field rows and the shaded bend leaving Paddles & Bait around 18:00. Look behind while braking, check stationary and slow-moving crowns as the light advances, switch beams at night, and verify the cap and display on the physical monitor. Reassess leg-level tails before raising global quality or committing additional GPU budget.

## Local storage closeout

Starting capacity 1,022,918,389,760 bytes, starting free 274,304,036,864. Graphics01 Overnight charged 5,261,431,167 bytes across 69 reservations (67 completed, the two setup failures above). Kept the original measurements. After checking native viewer references, closed logs, generated file paths, output hashes, independent lossless conversion and dependencies, retired six private scratch buffers and 48 superseded private stills (752,815,634 bytes) in a separate assignment-specific review. These private check folders are outside the generic recording remover. No automatic sweep. The ledger records original producer sizes and recovered zero **additional** bytes. Net tracked output 4,508,615,533 bytes, including private profiles, logs and 605,663,742 bytes of protected comparisons. Free space at End 268,850,331,648 bytes. Free-space changes also include activity outside the test ledger.

Closed true. No open outputs, uncertain media, unreviewed recordings, pending decisions, errors or broken viewer links. Rechecked 531 unique local PNGs in the full review and all 12 in the grass viewer after retirement. Keep both pages local. The branch contains neither private caches nor copies of third-party art.
