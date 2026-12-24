# Hymnal Lane · Woodland continuity and sealed margins

## Ride card for Tyler

Open one shortcut at a time under `Saved/Land07` in this checkout. These are local fullscreen UE game launches with the manual MT-07, personal Audio V2 and one shared comparison profile. Leave the sidecar beside the shortcuts. The older rides are independent.

- **D** — `D - Hymnal Lane - Dogwood control.lnk`
- **E** — `E - Hymnal Lane - Woodland and road edges.lnk`

1. Use the same light for each ride. Inspect the No Outlet sign and the flared shoulder from Bellflower and again after turning in.
2. Approach at about 20 mph in helmet view. Watch the space under the trees before the last mailbox, stop there briefly and roll forward. Look for a sudden wall of shrubs or an obscured sign.
3. Take the public turnaround, check the widening from both sides and return past the hay opening. Check the separation from the gate and the feel of the original deck. Repeat in the other version.

This review decides whether to retain the treatment for future authoring. It does not authorize a rollout or a traction change. The contact exceptions below still require a separate decision.

## Design decision check

Tyler reviews this local Phase 3 experiment against [D](HYMNAL_DOGWOOD.md) at 8895851. Both private drafts were available.

- Design Philosophy, Give every road a reason to exist. Check the public turn from the mailbox through the return. Keep the gate distinct from the public way.
- World Bible, Mill Creek First Baptist. Keep the maintained lawn, farm access, return hay opening and cottage oak. Carry the wooded interior through the approach without filling genuine gaps.
- [Roadmap](FLINT_COUNTY_ROADMAP.md), Where we are and Phase 3 Living Landscape. TR-07 only. Preserve the held access proposals, [accepted deck](HYMNAL_RIDE_QUALITY.md), [woodland](LIVING_LANDSCAPE_02.md), graphics and ride. No expansion, asset acquisition, global settings, changed tire tags or phase advancement.
- Acceptance requires a stable lower storey in motion, clean flare and turnaround edges from low views, repeatable contact, unchanged terrain data and comparable frame pacing. Provide matched personal D and opt-in E launches for a rider decision.

## Why the trunks showed through

The first Golden Hour repro used D, the original -HymnalDogwood on Saved/Land05/Woodland. On a 20 Hz fixed-step capture the fraction of green-looking pixels in a tracked 8 × 2.2 m window rose **44.82 percentage points** in one second at 445.30 m. The warm repeat rose 43.85 points. Gate visibility, grass and shadows can affect this proxy. Check the crops and movie as well.

The 34 stand 65 plants in the brief survived placement. There are 21 WoodThorn, 12 OakWoodCore and one SumacGapWoodCore. A temporary instrumented build logged each transformed root, half-extents (0.870–2.327, 0.874–2.303, 0.308–1.311 m), shadow flag (off), 125 m page (−20,92), and the expected 96–147 or 112–150 m band at tree preset 2. In MDGold that page entered at frame 252, well before the mailbox at 588.

| Outbound m | Beyond / fading / full from the logged eye | Difference from the planning estimate |
| --- | --- | --- |
| 430.19 | 30 / 4 / 0 | Same |
| 445.745 | 2 / 32 / 0 | Two further out, sampled distances reach 150.14 m |
| 486.21 | 0 / 15 / 19 | Same |
| 526.03 | 0 / 0 / 34 | Same |

These are horizontal root estimates. UE bounds, occlusion and pixel coverage matter. In CreateCountyArt.py the atlas mask uses one screen-space threshold per pixel. Overlapping leaves at the same fade do not independently fill holes. For example, two opaque atlas samples at 25% fade pass the same 25% of pixels, versus 43.75% for two independent thresholds. Mean estimated root weight at the mailbox was 0.191. Preserving a few complete leaf clusters allows solid foreground and holes to coexist without changing the shader.

### Isolation and choice

A temporary test patch pinned the local brush pages, then held their clumps at full weight. No pin, sector coordinate or special fade override ships in E. See Saved/Land07/Probe.patch for the instrumentation, and Stand/*.csv for the local logs. At 445.745 m we held the ride clock at 81.1833 s and the helmet at (−2545.859, 11461.626, 231.619) for 60 render frames. We resumed and captured every 1/60 s simulation step through this interval. This is a stationary hold in the drive harness rather than a timing measurement or a pause-menu test.

| Golden Hour, 391 frames per sequence | Mailbox green % | Largest one-second gain, points | Adjacent gain | Stationary, first → last % |
| --- | ---: | ---: | ---: | ---: |
| MDMail, D | 30.80 | 52.84 | 33.99 | 29.35 → 40.18 |
| MDPin, resident brush | 30.80 | 51.29 | 33.84 | 29.35 → 40.40 |
| MDFull, resident and full | 82.03 | 17.99 | 4.35 | 81.81 → 81.25 |
| MEMail, E brush | 82.48 | 16.68 | 6.91 | 82.70 → 80.02 |

At 430 m the static control measured 14.43%. Holding only lower crowns at full weight gave 36.71%, litter 14.71%, tree fill 14.43%. Omitting tree shadows left the bare trunks visible and altered the lighting, so green percentages across that comparison would be misleading. Pinning alone was ineffective. The lighter frame approached the full-detail appearance without extending all triangles. At 526 m stills measured 86.79% and 86.68%.

For interior brush only (stands 64/65, unshadowed, at least 15 m from a road), partition each species into a spatially distributed subset of complete sprays and the remaining detail. The frame uses up to half rounded up, capped at 12. The 9,936 partitions add no plants or duplicate triangles. The original envelope owns crash interaction once, fill owns shade, and existing shadow casters retain their bands. All 34 sampled frames were at full weight by the mailbox, with the original detail weights unchanged. Their larger page (−3,11) emitted no change event in the sampled interval. Visibility was checked in the images. That log alone cannot date its initial admission.

The frame fades over 242–346 m scaled by 0.51, 0.78, 1 or 1.19. Even 411.74 m plus the 8 m update stride leaves 30.26 m inside 450 m admission. The maximum detail end is 188.02 m plus 8 m inside 205 m. These bounds are engineering checks. Render comparisons used tree preset 2.

## Diagnosing the road ends

The regular mitered constraints in hymnal.py stop short of the first 15 m and within 24 m of the turn. Whole-face classification there follows triangle centers. A separate problem occurs on sealed faces. The first writer in each section assigns UV1 from deck offset and nominal half-width. CreateCountyArt.py applies grit outside that travel band, even inside the offset turning head. MDDust extended the shader width on pad vertices only, preserving geometry. The tan stripe disappeared in both directions, while the T still had teeth. Width also influences wear. The local Dust.patch records that experiment.

### Visible cuts without a second road

The isolated E launcher opts into both changes. The sidecar in [road_skin.py](../Tools/MapC/road_skin.py) sweeps the actual axis, iterates the flare width in the host frame, and unions the inset turning reservation with the offset disk. It derives an irregular shoulder from the lane. The survey adapter selects the two end regions. The sweep, polygon intersection and barycentric subdivision need no knowledge of the sign or the test camera.

The first proposed border would have suggested gravel traction on 54.07 m² of grass around the pad. I replaced that with worn turf and feathered the clay into its outer edge after reviewing noon frames. The change to imperfect ground at the start of the widening is still visible. A narrow rim of dust is intentional. The nominal grit model in [hymnal_seams.py](../Tools/MapC/hymnal_seams.py) estimates the area over half dust weight on the T fell from 2.16 to 0.13 m². At the pad it fell from 54.45 to 0.61 m², now within about 9 cm of a sampled edge. That model does not simulate per-pixel texture noise.

SaddleScene checks the two source checksums, payload, face ordering, material IDs, weights, winding and area before using the cuts. No overlay. Each split face disappears from the visible original section. The hidden query section keeps the original corridor vertices, indices and collision, while new visible sections have collision disabled. A missing or corrupt file logs an error and keeps the original materials. The frame and detail split can be tested independently without an external bake by using the brush checkpoint.

An offline rebuild produced identical bytes. All 24 source files were unchanged. 9,019 parent faces yielded 11,362 pieces. Worst per-parent symmetric difference was 5.42 × 10⁻⁸ of original area, with peak reconstructed plane deviation below 4 × 10⁻¹⁴ m in the offline calculation. This precision describes the math before GPU conversion. Edges Surface.bin remains `6c2c57a8ba167c1e06fee9ce89f4000c2a76af9d0da72b2e04020fac45212132`.

### Physical exceptions awaiting Tyler

Unchanged contact tags can disagree with the new visible surface. The following sampled points are in survey east/north metres. Four runtime probes agreed with both expected tire types and grip values. The depths are offline estimates from the design outline, sampled on 2.5 cm and 4 cm grids respectively.

| Area | East | North | Physical grip | Approximate discrepancy |
| --- | ---: | ---: | --- | --- |
| Flare | −2557.655373 | −11032.877477 | Gravel 0.66 | 0.462 m inside seal |
| Flare | −2556.758011 | −11033.445691 | Firm 1.00 | 0.600 m outside seal |
| Pad | −2502.114022 | −11539.554018 | Gravel 0.66 | 0.002 m inside seal |
| Pad | −2486.536147 | −11557.505068 | Firm 1.00 | 0.019 m outside seal |

Local maps and full sample CSVs in Saved/Land07/Seams also show gravel finish over grass and vice versa (T 2.05 / 0.71 m², pad 0.08 / 0.11 m²). The estimates include the outer shoulder. Proposed follow-up only with separate approval during Phase 3 would be to reconcile tags against the swept seal, recheck these points, the graded verge, private access and repeat all ride comparisons before accepting any new physical bake.

## Reproduce on the owner checkout

Use the original R2, Edges, Landscape and Woodland folders. Run Python under QGIS with NumPy, SciPy, Pillow and Shapely 2.1+. The baker refuses an existing output. The D/E pair shares one new profile seeded once from the existing D profile. Older shortcuts stay unchanged. The shortcuts use UE 5.9 Development Editor in game mode and require the reviewed binary and the sidecar. They do not package or distribute any recordings.

```powershell
$r2='Saved/Land02/Flint-County-Working-Land-R2'
$data='Saved/Land05/Woodland'
$skin='Saved/Land07/RoadSkin.bin'
New-Item -ItemType Directory -Force Saved/Land07
python -B Tools/MapC/road_skin.py $r2 $data $skin
python -B Tools/MapC/test_road_skin.py $r2 $data $skin
python -B Tools/MapC/hymnal_seams.py --skin $skin
python -B Tools/MapC/test_woodland.py $r2 'Saved/SaddleGap01/Flint County' Saved/Land03/Edges Saved/Land04/Landscape $data
./Tools/VerifyFireTowerM5.ps1 -Stage Build
./Tools/MapC/RideWoodland.ps1 -MarginsPair
```

Run one instance at a time using `./Tools/SaddleGap/verify.ps1 -Personal -Data $data -Label NAME -Runs MODE -Extra FLAGS`. Append `-HymnalDogwood` for both. E also uses `-HymnalMargins -RoadSkin="ABSOLUTE_PATH_TO_SIDECAR"`. Change labels for repeats. Use [hymnal_stand.py](../Tools/MapC/hymnal_stand.py) with matched label suffixes. The temporary probe modes are intentionally absent in the final source.

| Mode | Additional flags |
| --- | --- |
| Check4-18 and Check4-12 | -MapCDrive -MapCRoute=7 -MapCShots -WoodPass, then repeat with -WoodRepeat |
| Check4-18 | Same fresh flags plus -MailboxPass |
| Views4-18 | -LivingViews -StandViews |
| Views4-18 and Views4-12 | -LivingViews -MarginViews |
| Check4-12 | -MapCCheck -MarginWitness |
| Film4-22 | -SaddleNight |
| Check4-12 | -MapCDrive -MapCRoute=N -MapCReal for 7, 8, 9 separately |

Local evidence sits under Saved/Land07, with raw frames under Saved/SaddleGap01/Runs. D controls MDGold, MDGoldWarm and MDNoonWarm used the base executable. MDNoon was recaptured with D flags after I excluded an earlier archive without the switch. The first full E comparison used MEGoldFinal, MEGoldWarm, MENoon and MENoonWarm. All four replacement counts were checked (fork 56, limb 48, sapling 58, upright 60). The build used Development Editor Win64. UBT warned about the newer MSVC toolchain and the Fab plugin dependency.

### Surface checks

Both MDCheck and MEContact passed 50,167 checks each. There were 22,872 pairs, 28 owner splits, 1,764 initial rays including the witnesses, 1,923 rays including private surfaces and four recoveries. The peak initial ray discrepancy was 0.0097 mm. No duplicate collision was reported. All 14 end-inspection poses matched exactly at noon and Golden Hour. Thirteen are dedicated survey camera poses, one is the helmet. The bike parked in the distance is the test motorcycle. The original clearance suite passed, including the sign, all 17 envelopes, return hay opening and oak sightlines.

### Playback and repeatability

Brush checkpoint 595192a isolates the first fix. 72e8fde includes both fixes and the playable pair. The mailbox isolation clips include temporary diagnostics before the road change. The table below covers both treatments before the shadow correction. The final section covers the recaptures on 7ceab5a. D keeps the original switches and files.

Each paired 71.55 s pass has 1,431 matched frames at 20 Hz from 310.88 m through the turn at 556.53 m and back to 308.67 m. Checked the route, speed, head and camera poses, graphics and 15 page transitions. The first mirror capture could be up to three render frames old during pre-roll. Subsequent samples refreshed. The local movies show the upper 648 rows of each 1080p view at normal speed, D above E, without audio. Timing came from separate live runs.

| Sky / pass | Largest one-second rise, D → E (percentage points) | Adjacent window, D → E |
| --- | --- | --- |
| Golden Hour / fresh | 44.82 → 19.79 | 28.41 → 19.21 |
| Golden Hour / repeat | 43.85 → 18.70 | 29.03 → 18.25 |
| Noon / fresh | 25.54 → 8.93 | 25.52 → 5.65 |
| Noon / repeat | 23.67 → 9.28 | 24.49 → 6.22 |

At 445.745 m in the fresh Golden Hour pass, the D window was 24.33% green and E was 83.15%. At 526 m they were within 0.02 points. In motion I could see ground and trunks between clumps in E, with woodland visible earlier and no mass arrival at the mailbox. Individual leaves and shadows still change. One Golden Hour frame pair at 404.88–405.32 m actually had a bigger positive jump in E (12.71 points, versus a D maximum of 3.97). The narrow projected window moves across individual branches and background. The largest sustained E change was 441.30–450.19 m. Review both intervals in Residual.png. These green fractions are visual diagnostics and depend on illumination, pose and sample rate.

Use `python -B Tools/MapC/hymnal_stand.py MDGold MDGoldWarm MEGoldFinal MEGoldWarm` and repeat with `MDNoon MDNoonWarm MENoon MENoonWarm`. Saved/Land07 contains Gold.txt and Day.txt, GoldenHour.mp4, Noon.mp4, Mailbox.mp4 (60 Hz including the hold), Woods.png, Entrance.png, Turn.png and the Seams folder. The movies were decoded at playback speed and sampled at large image changes. The full-rate clip checks local motion, not wall-clock performance.

For both MDNight and MENight the night harness passed 43 checks and `python -B Tools/SaddleGap/night_metric.py $data/Surface.bin RUN_DIRECTORY OUTPUT.csv --poses 6` passed all 18 near, middle and far bands per version. The headlight, tree shadow settings and cockpit rendering path remain unchanged.

### Shadow regression caught during testing

The first material build (72e8fde) failed the rendering gate twice on route 8. METime8 and MERepeat8 each logged one VSM non-Nanite marking overflow near the T at global station 658.02 and 655.41 m. No page-pool exhaustion. No coincident vegetation page event. The D runs were clean. The initial E run had 120 frames above 16.67 ms, the reverse-order E repeat 23. The rendering failure repeated independently of that timing variation. The frame counter in the shadow recorder includes level start, unlike the measured lap.

Of the split faces on original ground, 2,156 pieces were turf, 326 gravel and 10 sealed. Adding these material sections to a shadow caster submits the whole patch bounds repeatedly at the junction. At **7ceab5a** the original ground component casts once in the existing relief window, hidden from the camera. The visible split finishes only receive shadows and have no collision. Tree coverage, shadow quality and queue settings remain intact. Exact GPU workgroup membership is unknown. All three corrected runs through the problem turn were clean, including one before the corresponding control. No marking or page pool warning on any final timing route.

### Frame pacing and contact

UE 5.9 Development Editor, RTX 3070, DX12, fullscreen 1920 × 1080, noon, TAA 100%, grass / trees / shadows 2, mirrors 30 Hz, personal audio. Real-time runs only, one instance at a time, without capture or encoding. D is the unmodified control path. E below uses 7ceab5a. Frame times in ms from MapCLap wall intervals. Memory columns show process peak and sampled whole-device peak in MiB. Device samples include other applications.

| Run | Frames | Median | p95 | p99 | Worst | >16.67 | Drops | Process | Device |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| MDTime7 | 20622 | 9.45 | 12.47 | 13.86 | 42.01 | 16 | 0 | 3451 | 5025 |
| MEFix7 | 20322 | 9.57 | 12.61 | 14.14 | 78.97 | 41 | **2** | 3491 | 4811 |
| MERetest7 | 19963 | 9.73 | 12.81 | 14.31 | 40.40 | 44 | 0 | 3515 | 5024 |
| MDRetest7 | 20711 | 9.39 | 12.25 | 13.74 | 40.33 | 13 | 0 | 3464 | 4797 |
| MDTime8 | 19901 | 9.80 | 12.68 | 14.22 | 39.05 | 18 | 0 | 3448 | 4885 |
| MEFix8 | 20356 | 9.44 | 12.82 | 14.46 | 40.30 | 40 | 0 | 3457 | 4906 |
| MDRepeat8 | 20734 | 9.45 | 12.13 | 13.55 | 46.45 | 12 | 0 | 3474 | 4799 |
| MEConfirm8 | 20436 | 9.39 | 12.65 | 14.22 | 38.60 | 33 | 0 | 3511 | 4910 |
| MEReverse8 | 20186 | 9.59 | 12.77 | 14.24 | 45.06 | 27 | 0 | 3485 | 4798 |
| MDReverse8 | 21543 | 8.89 | 12.19 | 13.51 | 38.90 | 5 | 0 | 3449 | 4798 |
| MDTime9 | 3612 | 9.00 | 12.50 | 14.27 | 23.77 | 7 | 0 | 3500 | 4929 |
| MEFix9 | 3509 | 9.37 | 12.34 | 13.89 | 23.16 | 4 | 0 | 3520 | 4911 |

Pooled across the five TR-07 passes on each side, including the stall, median / p95 / p99 moved from 9.42 / 12.36 / 13.80 to 9.54 / 12.74 / 14.28. Above 16.67 ms rose from 64 of 103,511 (0.062%) to 185 of 101,263 (0.183%). There is a small cost. Route 9, which stays on Bellflower, is separate.

MEFix7 failed the strict dropped-step check. At 182.047 s on the return, road 2 at 21.06 m, game time reached 78.97 ms with GPU 8.44 ms and render 13.50 ms. Both variants had periodic slower frames around 60, 121 and 182 seconds. MDTime7 reached 42.01 ms at 21.52 m. The E then D repeats peaked at 40.40 and 40.33 ms without drops. No loss of support even on the failed run. The stall cause remains unproven. If it recurs, profile that interval with CPU tracing before changing rendering or the catch-up policy.

Run `python -B Tools/MapC/ride_trace.py $data RUN_GLOBS --require-quality --csv OUTPUT.csv` for the labels above. Saved/Land07/Tires.csv retains the failed run and earlier trials. TiresVerified.csv covers the 11 clean runs in this table including the replacement pass. Across those, 220,281 simulation steps and 440,540 patch probes, zero lost or unreachable contacts or drops. Maximum mesh discrepancy 0.00000512 mm. Worst interior support peak 0.02693 mm and chord peak 0.001102°. These are internal consistency checks. No hardware or rider validation is implied.

## Final review build

7ceab5a, Win64 Development Editor, Build-20261223-235515-26276, four actions. Module SHA-256 `07e6da9d4b018994c5071e23abcb877ca925c8ba5d1ffc6e6d5a2a1cfcf878ed`. D and E were both opened directly from the shortcuts, checked for responsive windows, then closed normally. Both loaded Golden Hour, the four correct Dogwood counts, identical graphics, recorded MT-07 Audio V2 with 20 loops and stereo environment. Only E reported the partitions and cuts. Earlier launches and profiles were left in place.

After the caster change, MEFinishCheck passed 50,167 checks again. MEFinishNight passed 43 checks and 18/18 headlight bands. MEFinish and MEFinishDay matched all 14 D poses in each sky. The worst full-image mean absolute channel difference versus the previous E stills was 0.98 on a 0–255 scale. The No Outlet edge remained continuous and the tan cross-pad strip stayed gone. MEFinishGold and MEFinishNoon each passed 26,920 harness checks with 1,431 matched D frames, 15 page events and identical camera and route samples. All six final capture/check logs passed the VSM gate.

| Fresh approach | Stand gain D → E, points per second | Adjacent gain D → E | E green at the mailbox |
| --- | --- | --- | --- |
| Golden Hour | 44.82 → 19.46 | 28.41 → 19.28 | 83.26% |
| Noon | 25.54 → 9.60 | 25.52 → 5.48 | 87.95% |

Use **RideGolden.mp4**, **RideDay.mp4**, **WoodsFinal.png**, **BellflowerFinal.png**, **TurnFinal.png** and **ResidualFinal.png** in Saved/Land07 for this revision. FinalGold.txt and FinalDay.txt contain the traces. The largest Golden Hour rise is still around the mailbox (440.86–449.75 m) and the isolated one-frame rise at 404.88 m is 13.30 points. The tiny window is sensitive to a single gap. I did not see the former wall of brush entering there. Warm repeats and the 60 Hz stationary comparison precede the final shadow correction.

The wheel contact, recovery, rendering and settings checks are automated. Personal controller feel and visual approval remain with Tyler. Testing covers this survey and graphics profile only. Reuse the stand partition, sweep and edge audit on a new district only after authoring its own survey adapter, checking its contact boundary and repeating the frame and shadow tests.
