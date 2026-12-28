# Flint County engineering report · Materials 01, Canoe Landing and Farm Lane

**Phase 4.2 maintenance · Local review branch `codex/landing-field-finish` · Reviewer Tyler Clark**

## Decision summary

The combined development ride is ready for personal review. Materials 01 improves the distinction between pavement, gravel, soil and concrete. The follow-up ends the asphalt at the Canoe Landing entrance, connects the paths directly to the gravel and replaces the folded field strips with individual crops. The original rides remain available.

**Recommendation.** Keep the combined version opt-in until Tyler rides it and a short Farm Lane comparison measures the cost of the full fields. Materials 01 averaged 83.35 FPS against 85.74 FPS for the original F ride in the warmed test. Those figures predate the increase from 4,426 to 162,097 plants. No combined-build FPS claim is supported yet.

| Review stage | A | B | Evidence |
| --- | --- | --- | --- |
| Materials 01 · `dfda35b` and `75266a9` | Performance 02.1 F at `ab0c60e` | New materials with original landing and field frontages | 17 matched still pairs, two motion pairs, paired contact replay and measured frame times |
| Landing and fields · `9e1ed2e` | Materials 01 B | Materials 01 plus corrected landing, paths and full fields | Eight matched still pairs, three additional path views, accelerated turnaround ride and repeat generation |

Use the two local viewers in that order. The first viewer's B is the second viewer's A. Both comparisons use the manual MT-07. The public source requires the owner's local assets and generated Map C data. No packaging, release or phase advancement is part of this work.

## Canoe Landing and Farm Lane

**Turnaround.** The centerline reached the middle of the 26 m turning circle, so its final lane faces rendered and rode as asphalt. The [generator](../Tools/MapC/landing_fields.py) locates the existing cross section nearest the surveyed rim and changes 52 triangles over the last 12.93 m of FC-0063 to gravel. The [surface finish](../Tools/MapC/landing_skin.py) uses the same boundary. The tire model, road heights, recovery ownership and turning diameter stay intact. Riders now encounter loose grip earlier, at the visible entrance.

**Walking access.** Narrowing the original loop still left a ring around the turnaround. The final layout brings the shop walk and western canoe carry into opposite edges of the gravel. Grass replaces the ring behind the sign and around the racks, with a short worn patch for handling boats. A second close inspection found a green strip at the joins. The final finish carries wear across both edges. The generator checks the direct connection, clearance from the road and sign, and removal of perimeter clearance. The timber crossing and GIS originals remain intact.

**Fields.** The triangular silhouettes were fallback geometry. The earlier trial planted selected row heads for up to 32 m. The [crop generator](../Source/MotorcycleSimulator/BoathouseCrops.inl) now batches the existing three variants per crop across all surveyed segments. Each root is checked against ground. The original equipment gaps and crop assignments remain. No new Fab crop was imported.

| Field | Materials 01 planted segments | Combined planted segments | Original plants | Combined plants |
| --- | ---: | ---: | ---: | ---: |
| POINT corn | 131 | 2,693 | 2,050 | 43,024 |
| BEND cotton | 132 | 6,616 | 2,376 | 119,073 |

### Verification and limits

- The revised turnaround passed 67,135 checks over 3,323.34 m on accelerated route 3 with a missed turn, two stops and a successful return. The visitor section recorded zero unsupported steps and a maximum wheel-height increment of 3.686 mm. The route dropped zero simulation steps.
- That ride preceded the final footpath finish. The tested and final builds have identical hashes for Surface.bin, FaceInfo.bin and FieldRows.txt. The final build changed ground cover and edge appearance. The full drive was not repeated after that visual change.
- The final Win64 Development editor build succeeded. The 11 noon views passed 55 checks and included both path entrances. All eight paired poses matched. Runtime logs confirmed M_Lane, M_Field, M_Strip, 10,405 rendered turning-area triangles, all 10,557 Vegetation 06 replacements without fallback, and both full plant counts. A second generation reproduced the skin, face materials and both cover files byte for byte.
- Review `Saved/LandingCorn01/Review.html` and launch **B - Landing and fields** under `Saved/LandingCorn01/Ride`. For rollback, choose **A - Materials 01**. The [rebuild procedure](BOATHOUSE_ARTLAB.md#canoe-landing-and-full-fields--materials-01-follow-up) keeps the revised yard separate. The five managed runs closed with 484,188,509 bytes charged and retained, zero recovered, zero pending outputs and zero viewer failures. Intermediate views remain on hold for owner review.

### Next decision

Ride past the field gates in both directions and turn at Canoe Landing. Check distant row continuity, the new gravel transition and both trail entrances. Then compare the two field versions over the same warmed farm approach with mirrors on and capture off. Report p99, worst frame, missed frame budgets, GPU time and lost simulation steps against the 60 FPS objective. Keep the faster-route driver issue below separate from this decision.

## Materials 01 evidence

The remaining sections describe the original F versus Materials 01 comparison on `codex/materials-01`. They use the original landing and frontage-only crops.

### Ride and review

Open `Saved/Materials01/Review.html` locally. Start with Workshop Drive, Farm Lane by the mailbox and the parking strip at Paddles & Bait. Drag across the road, select 1:1 detail or open either full frame. Compare both directions through the Canoe Landing terminus. On the motorcycle, watch how the shoulder reads past an entrance, how dry the road looks in the sun and whether the wheel paths are too strong.

The two Windows shortcuts in `Saved/Materials01/Ride` start the manual MT-07 at noon with independent copies of the same private profile. Use **A - Original F** or **B - Materials 01**, one at a time. Exit B and launch A for immediate rollback. No settings migration or asset deletion is needed. Neither shortcut is a packaged release.

The rider needs to read changes in traction before arriving at them. That ruled out simulated holes and deep damage. Canoe Landing visitor gravel and its parking strip must look distinct from the working approaches to Motor Works. The existing district, surveyed openings and land use remain authoritative. No new route, phase change or placement edits.

### What changed

The [input audit](MATERIALS_01_ASSETS.md) covers the 74-record search, procurement evidence, file checks, physical footprints, channels, alternate candidates and restrictions. The currently loaded road finish in F comes from the Roadside graph. Editing only the older County asphalt would have missed these roads.

| Source | F use | B use and decision |
| --- | --- | --- |
| #08 Rough Asphalt | Two orientations | Keep the high resolution grain. Add independently oriented County Asphalt 04, repeated over 4 m, with less conspicuous long cracks. Vary stone exposure and finish separately. |
| Asphalt 02 | Other County paths and parameter default | Rejected in the alternate lane trial. A recognizable diagonal fracture recurred on the landing approach. |
| #01 Gravel Dirt Road | Dusty body at 1.56 × 3.12 m | Restore the 2 × 4 m footprint, carry it through both sides of the boundary and expose more fines in compressed tracks. |
| Gravel Ground 01 | Concrete edge and County surfaces | Use at 3 m on travel faces for pale aggregate. Subtract measured XY normal bias (+.443, −.440) before mixing relief. |
| #02 Wild Grass and #03 Soil Ground | Field and verges | Match both sides of shared margins. Vary exposure in yards and at the loose shoulder without extending the paved face. |
| #07 Fallen Oak Leaves | Understory | Weight litter and humus by shelter. Retain mowing and existing County grass, forest and rock layers. |
| #09 Curbside Weeds | Existing planting assets | No new instances. Plant atlases would repeat conspicuously as ground cover. |
| #11 Road Gravel Dirt | Archive | Pack color and coverage at 1024 × 256 for intermittent grit at edges and on concrete. Replace the initial stripe-producing repeat with a clamped distance across the deposit. |
| #12 Asphalt Patch | Archive | Pack color and coverage at 1024 × 512. Hash 6.8 m world cells for orientation, scale, offset and omissions. Limit the repair to established seal. No extra decal draw or depth offset. |
| #13 Coarse Road Debris | Archive | Excluded. Sparse dark stones suggested hazards and added a sampler without helping the compacted lane. |
| Rough Concrete | Parking grain over 2.7 m | Restore 1.25 m grain. Keep the joints and turning arcs, add weathering, localized edge dust and a drier finish. |

[Preparation](../Tools/MapC/materials01_prepare.py) verifies the two new source archives. [The material generator](../Tools/MapC/materials01_art.py) uses sRGB color with linear coverage, a 512² linear RGB weather mask, shared wrap samplers, ordinary mips and the existing normal and roughness imports. The lane has 22 sample expressions against 15 in F before compiler optimization. Two samples of one periodic mask at 13 and 138 m give variation without multiple procedural noise octaves per layer. Common position coordinates and rotated normal components keep detail fixed through bends. The seal uses the surveyed lateral and signed transition values plus bounded chip variation and derivative smoothing. This is a shallow visual approximation around a fixed physical boundary. There is no new collision, displacement, geometry pass, change to tire classification or update loop.

The finish now has more variation than F's roughly 0.90 asphalt roughness. A 0.71 central value with a .57 floor, tire polish and restrained normal relief leaves dry aggregate readable in shade. Shared root shading and the existing occlusion treatment were retained. No extra AO pass, parallax, distance switch, procedural potholes or free-floating decals. They would risk double darkening, sliding at grazing incidence, popping or misleading the rider. Graph counts describe authoring complexity. No compiled instruction count or shader-only timing was collected.

### Reproduction

1. Use the approved F setup from [Performance 02.1](PERFORMANCE_021.md) with the licensed Batch01 textures, County scans, Roadside 01, Landing skin, Paddles margins and parking, Vegetation 06, Lighting 01 and the same performance flags. The editor context probe found no open matching editor. Runtime scene construction and native helmet frames were used for verification.
2. Run `python -B Tools/MapC/materials01_prepare.py ../MotoSim_Fab/Incoming` from the checkout with the existing Pillow and NumPy environment. Keep those inputs and /Game/ArtLab private. Use the existing Unreal 5.9 Python commandlet for `Tools/CreateCountyArt.py` with `-Materials01Only -Roadside01 -AllowCommandletRendering`. It builds M_Lane, M_Field and M_Strip in /Game/ArtLab/Materials01. Existing private inputs are reused. If changing a source, explicitly reimport its matching texture first. The experimental `-Chip02` option replaces the candidate lane graph on disk. Regenerate without it before riding.
3. Build MotorcycleSimulatorEditor Win64 Development. Add only `-Materials01` to F for B. Check the log for `Materials01 active=1` and all three package names. Incomplete top-level sets retain F. Verify texture dependencies separately with `-FarmInventory`. No replacement is attempted in the older rides.
4. Use the managed workflow for any repeats. Owner pose rows are in `Saved/Materials01/All.txt` and `Saved/Materials01/Detail.txt`. Use `-SaddleViews -FarmViews -StandViews -LightingViews -SurfaceViews -FarmInventory` with the rows copied to the private profile's Saved/Automation/StandViews.txt. A 150-frame settle replaced 45 for this study after a blurred early capture. The comparison uses 17 paired 1920 × 1080 originals with matching poses, hours, beams, module and graphics inputs.
5. Run [metrics](../Tools/MapC/materials01_metrics.py) on the two timing folders and pass the separate mirror folders via `--delivery`. The [viewer builder](../Tools/MapC/materials01_review.py) takes the local review JSON with relative paths. Neither utility needs an editor or additional software.

### Measured performance

Development game, Ryzen 7 5700G and RTX 3070, DX12, native 1080p, 100% TAA, both live 576 × 176 mirrors, 16× AF. Uncapped, no vsync, no image capture during timing. Route 11 with `-MapCReal -VergeSettle -LightingPace -PaceMetrics -AfterDarkHour=18` starts FC-0022 at 70 and 90 m then FC-0202 at 143 m. The sun advanced to about 18.10. Exclude the first five seconds per leg for rendering statistics. Count lost steps across entire legs. The initial pre-change F run averaged 81.74 FPS with p99 16.84 ms. Its first leg reached p99 19.72 ms. For a tighter comparison the table uses F on the same rebuilt module as B. Differences use unrounded observations.

| Warmed metric | F | Materials 01 | Change |
| --- | ---: | ---: | ---: |
| Average FPS | 85.74 | 83.35 | −2.39 |
| 1% low FPS, slowest percentile mean time inverted | 58.49 | 56.44 | −2.06 |
| Median ms | 11.34 | 11.69 | +0.34 |
| p95 ms | 14.62 | 15.06 | +0.44 |
| p99 ms | 15.76 | 16.07 | +0.31 |
| Worst frame ms | 19.51 | 27.10 | +7.58 |
| Game thread median ms | 4.38 | 4.51 | +0.12 |
| Render thread median ms | 11.35 | 11.69 | +0.35 |
| GPU median ms | 10.33 | 10.81 | +0.48 |
| Median draws | 1089 | 1090 | +1 |
| Sampled peak device MiB | 4085 | 4454 | +369 |
| Frames over 16.67 ms | 13 | 13 | 0 |
| Frames over 33.33 ms | 0 | 0 | 0 |
| Lost 120 Hz steps | 0 | 0 | 0 |
| Left fresh Hz | 29.96 | 30.00 | +0.05 |
| Right fresh Hz | 29.96 | 30.00 | +0.05 |

B had 2,253 warmed frames and executed all 5,045 requested steps including warmup. Its three legs averaged 80.30, 79.82 and 88.84 FPS with p99 of 16.02, 15.98 and 16.21 ms. The two slowest one-second windows were about 78 FPS at 95–103 m and 107–115 m on FC-0022. The earlier 142–146 m problem area peaked at 16.73 and 16.70 ms. A few frames exceeded budget on both builds. The results support sustained 60 on this sample with occasional misses. They cannot guarantee every frame or every route.

Separate `-P2Delivery` readbacks confirmed both panes changed on 810 of 810 requests in F and 812 of 812 in B with no mismatches or read warnings. No pool warnings in the timed pair with a reported 1000 MiB pool. Total board memory was sampled periodically and includes other applications. Differences between runs cannot isolate material allocation. The 8× B alternative measured 80.22 FPS, 16.76 ms p99, 11.08 ms median GPU and 4084 MiB peak device use. No consistent speed benefit was established. Retain F's 16× override.

### What the ride checks established

- The Win64 Development editor build ran 14 actions. The toolchain preference and existing Fab dependency warnings remain. Final private graph generation reported no errors or warnings. The checks resolved both shortcut targets, verified the seed and used their launch arguments with isolated automation profiles. No physical controller test, packaging or production release.
- Both still runs confirmed 10,557 V06 replacements with zero fallback. Across 13 road owners and 21 sites both used 11 seams, 1,211 junction, 24,868 private and 535,559 ground faces, 9,522 landing cuts and a 488-face 43.2 m² parking strip. B logged M_Lane on 56 procedural instances, M_Field on 757 and M_Strip on one, including 15, 31 and one recently rendered at the last inspection. Bound texture lists included T_Grit, T_Repair and T_Weather. These are binding observations, not a claim that every material input contributed to every pixel.
- On the same 3,005.43 m route 4 replay with `-FarmWitness`, both builds passed 49,472 checks each. All 96,524 contact records matched byte for byte including face, Z, normal, class, grip, audio surface and commands. SHA-256 of the two CSVs was `2a67e5d2e33c6d246c4b301feaf24a69023a98cf363394fb9b3f6e80a20f14df`. The B route 3 `-PaddlesVisit` covered 3,122.84 m, 62,411 checks, two stops, 5,448 visitor steps, zero unsupported, rejoined, max wheel error 2.115 mm and no step loss. Both scenarios were accelerated checks, excluded from FPS statistics.
- With the launcher settings and no timing overrides, the same route 11 trial gave F/B 80.66/79.90 FPS, 16.72/16.79 ms p99, 22/24 frames over budget, 24.34/22.45 ms worst, 11.11/11.15 ms median GPU, no frames above 33.33 ms and no lost steps. The slowest whole seconds rounded to 75 FPS in both. Both narrowly missed p99. A separate B `-P2Hands -PaceSingle` run gave 1,070 frames, yaw from −40.2 to +40.8 degrees, front brake to .24 and zero step loss. This exercised braking and fast head motion without a visual recording.
- The selected noon clips use `-P021Capture -P021Samples=120 -P021Left=480 -P021Top=345` at fixed 60 Hz with matching route 11 road and start overrides, FC-0022 at 94 m and FC-0202 at 138 m with `-P021Slow`. All 120 consecutive poses per pair including sun, camera rotation and position matched exactly as logged. Two seconds of native 960 × 360 detail per side at mean camera speeds of 4.03 and 2.18 m/s. All 480 retained frames decoded to the source RGB values. Use the slider for precise comparisons since browser playback speed depends on decoding.
- The 8× and 16× motion controls differed by just 0.32 green levels out of 255 on average in the distant pavement sample (x 400–559, y 40–99). Horizontal difference standard deviation increased from 2.13 to 2.16, while mean absolute frame difference moved from 3.063 to 3.066. The nearer sample (x 385–574, y 110–224) differed by 0.13. This is small evidence for retaining 16×. Motion and moving shadows also affect these figures. They cannot isolate shimmer.

### Visual judgment and limits

Farm Lane has the clearest change, from a broad tan surface to pale stone interrupted by compressed tracks, particularly by the mailbox. The tracks remain quite regular on long straights. Paddles retains the joint layout, turning marks and a distinct concrete strip. The localized repair is visible right of center before the shop. Its silhouette comes from a single mask. Width and orientation vary but it can still recur. Some field transitions remain subdued under dense planting. I saw no conspicuous transverse grit bands, moving repair edges, large mip jumps, falsely wet gloss or open seams in the sampled final frames. This does not rule out occasional fine shimmer or moving canopy instability over a longer ride.

At golden hour the central road patch in the wooded return view averaged 48.56 against 37.43 in F (8-bit grayscale, x 810–1109 and y 478–589). At 22:00 both beams leave much of the nearby pavement dark. The same patch was 5.79/5.60 in B against 5.00/4.82 in F on Canoe Approach and 5.81/5.69 against 7.03/6.90 on Workshop Drive. These are display codes, not light measurements. An independent lighting review should check beam aim with the engine running before changing either material or light. Daylight and stationary rider views including the downward helmet angle were inspected at native resolution. No dedicated full-down look sweep, long high-speed film or exhaustive terrain survey.

For Materials 02, first consider a local pale compacted limestone scan to separate dry fines from loose stones without tinting two sources. Next consider a second worn chip seal for long exposed straightaways. A third priority is a thin sealed crack mask only if the single repair silhouette becomes recognizable over repeated rides. No purchases, new downloads or changes to asset holds.

#### Faster route limitation

The paired daylight route 4 probes with `-MapCReal -PaceFast -PaceClock -PaceMetrics` both stopped after 694.49 m. At 15.178 m/s the driver exceeded its 2.25 m lateral tolerance on FC-0201. F recorded 2.258 m at station 231.956 and B recorded 2.252 m at 231.930. Both retained valid surfaces and zero dropped steps. This reproduces the [prior faster path failure](PERFORMANCE_02.md) independently of the material selection. Neither faster lap passed. Keep the evidence and review the test driver's line in a separate vehicle test assignment before claiming full faster-route coverage. No handling or threshold edits.

### Storage and handoff

The Overnight assignment Materials01 closed with all 29 reservations accounted for, zero open outputs, zero unreviewed or uncertain recordings and zero viewer failures. The two initial launcher attempts produced no usable measurements. The first selected the wrong profile name and the next lost its extra arguments. Both were corrected before measuring. The first settled control's ledger entry was reconciled as interrupted during a process visibility check. Its closed log, 70 successful checks, matched poses and complete originals were verified independently.

| Measure | Bytes |
| --- | ---: |
| Starting free space | 280,216,391,680 |
| Overnight cap | 16,106,127,360 |
| Conservative charge | 3,006,007,382 |
| Measured managed output before retirement | 2,910,353,660 |
| Additional local preparation, review support and private packages | 3,835,290 |
| Total enumerated development output | 2,914,188,950 |
| Superseded and converted private test media retired | 907,294,154 |
| Total retained in those locations | 2,006,894,796 |
| Of that, 514 selected review images | 355,742,770 |
| Free at closure | 275,124,690,944 |

The charge includes a conservative 209,715,200 bytes for the reconciled control, measured at 114,061,478. Totals use unique guarded locations, the rest of Saved/Materials01 and Content/ArtLab/Materials01. They exclude compiled engine output, caches, Git and unrelated system writes. Drive free space is an independent observation. The raw accounting field for retained bytes at producer completion predates subsequent retirement.

The exact private manifest covers 22 superseded stills and five 120-frame raw buffers. Four were converted and decoded against the originals. The separate AF8 probe was analyzed and archived numerically. These recordings lived in private check profiles outside the generic deletion allowlist. They received individual dependency, closure, hash and protection checks before targeted removal. End performed the final independent inventory and removed no additional files. The HTML directly references 34 full-resolution stills and 480 motion frames, all held through Tyler's comparison review. All source assets, audio, earlier baselines, private drafts, launchers and failed faster-run logs stay local. The branch contains code and documentation only.
