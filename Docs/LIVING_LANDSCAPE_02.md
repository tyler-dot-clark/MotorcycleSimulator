# Hymnal Lane · Living Landscape 02

Local Map C comparison on the 556.53 m TR-07 branch. Base `8f65f2d3be2c101dea6e3c8ad46da036503ef4e2` on `codex/hymnal-living-landscape`. The review branch is `codex/hymnal-woodland-continuity`. Tyler Clark reviews the diff and decides whether the ride works.

## Decision check

Both owner drafts were available. See [shared guidance](WORLD_DIRECTION.md) for the contributor workflow.

- Design Philosophy, sections on road purpose and practice in the county. Let the shade break and reveal the transition to working land outbound. Keep the public turn legible past the drives and make the cottage oak recognizable on return.
- World Bible, Mill Creek First Baptist. A maintained lawn at an established house, a clearing reverting to cedar, and a mature hardwood stand should each have a different lower storey. Use maintained footprints and actual farm access to decide where the forest stops.
- [Roadmap](FLINT_COUNTY_ROADMAP.md), Where we are, Phase 2 and Phase 3 Living Landscape. The bounded access review supplied planning evidence. Keep the eight other R2 links on hold. Test one lane on its accepted [surface](HYMNAL_RIDE_QUALITY.md), [Living 01 cover](LIVING_LANDSCAPE.md) and [Saddle Gap rendering](SADDLE_TREE_TRANSITIONS.md). No new roads, district, Boathouse work, equipment, global rendering changes, sprint or phase advancement.

Success means seeing overlapping woody layers through the approach with fewer views of distant ground, a clear lawn and return glimpse, no abrupt brush front, and comparable frame pacing and contact. Passing the tests enables Tyler's comparison ride. It does not authorize applying this to another road.

## Ride card

Use the two direct fullscreen game shortcuts in `Saved/Land05`, closing each ride before opening the next. B uses `Saved/Land04/Landscape`. C uses `Saved/Land05/Woodland`. A remains in `Saved/Land03/Edges`. Use the same clock and graphics settings in both. They share a private comparison profile seeded once from the Living 01 ride. Press H if needed to hide the HUD.

1. Turn onto Hymnal Lane. Compare the bungalow lawn to the returning cedar opposite it. Watch individual shrubs on the inside of the bend near 320 m.
2. At the long driveway around 404 m, look right about 38°. Look left of the house through the trunks. Keep riding and watch the lowest leaf clusters resolve.
3. Read the advance sign and use the public chip-seal turnaround past the farm entrances. On return, look about 29° right near 490 m for a short view across hay. Find the big oak by the cottage before the T.

## Diagnosis

The three distances were independent. The B brush generator thins its additions to zero by **67 m from the lane**, retains eligible existing plants beyond it and grows canopy to 168 m. Edges also added a rectangular woodland cohort and an offset shrub per new stem. In the 5–35° sector right of the 404 m eye, between 71 and 145 m, A/B had 145/55 tree records and 71/61 understory records over 1.2 m. B had lost much more upper structure than shrub count alone suggested.

For the local isolation experiment I pinned the 125 m pages carrying brush inside the test stand (UE metres, X −2600 to −2520, Y 11455 to 11590). I then pinned those same pages and gave just their selected brush separate uncapped instance groups. The temporary overrides are absent from the ride. The comparison patch and stills stay in the ignored study directory.

- The affected pages (−21,91) and (−21,92) received instances at render frames 201 and 243 on the baseline forward pass, 201.99 m and 204.21 m from the block edge. Motion starts on frame 284. Both remained until after the return capture. Holding them from startup changed no pixel by over 12/255 in the 321 × 20 sample at (488,315) at 404 m. Removing the brush fade there did change 58% of pixels by that amount, yet the ground between trunks was still clear. A release around 503 m in an earlier trace does not establish visible unloading. This baseline had no change on frames 1275–1279 on return.
- All three traced B plants use code 35. They stand 54.9, 20.8 and 48.6 m off the nearest road. Near young plants select dogwood within 24 m. Farther ones use the generic scrub palette. All three are beyond the 15 m shadow tier. The active personal tree setting 2 gives a 1.00 multiplier. In B the shader compares per-instance fade to a fixed pixel threshold, thinning the whole plant from 71 to 118 m **from the camera**. Grass uses 57–85 m. Young trees in the shrub group share this transition. Holding pages did not remove it. The closely synchronized increase in visible brush in motion was consistent with that threshold and a missing middle storey.

| B root XY in UE metres | Height | At station 350 | 380 | 404 | 425 | 450 |
|---|---:|---:|---:|---:|---:|---:|
| −2573.41, 11520.00 | 2.46 | 145.3 | 116.2 | 94.7 | 78.1 | 62.2 |
| −2543.01, 11504.30 | 1.88 | 136.3 | 106.1 | 82.3 | 62.1 | 38.9 |
| −2549.45, 11548.13 | 2.16 | 176.9 | 146.9 | 123.9 | 104.6 | 82.9 |

Distances are horizontal root to logged helmet, rounded in metres. Radius, per-pixel coverage and occlusion make these approximate guides to visible coverage.

## How C works

The opt-in generator adds stand 65 to the completed B records. A shared field of irregular gaps links overwood, understory forks, tangles and litter. Each layer draws its own world-anchored sites. Tree spacing, mowing, returning cover, working ground and distance from access shape the groups. Each size passes the existing footprint, sight, crown and sign masks. The inspection stations never seed plants. Only the pre-existing hay reservation uses a fixed sightline.

A 12-byte marker pins the variant and population. The C nursery uses the existing folded leaf atlas, branch builder, soft brush registration and trunk collision path. The separate near shapes follow root distance to the road, so a single plant never swaps models when approached. The near and outer groups have distinct keys to keep the cast-shadow policy stable. Distances in metres are 129–158 for forks, 121–155 for low limbs, 116–153 for young trees, 112–150 for core shrubs, 96–147 for thorn and 101–143 for the edge. The longest end at the 1.19 preset is 188.02 m. Subtract the 8 m update stride from the 205 m load distance and there is still about 9 m for bounds. The stable county's 195–305 m range would extend across page creation here. The 49 m release hysteresis, crown partitioning, lighting and shadow budgets stay intact.

## Reproduction

Use the existing QGIS Python environment with `-B`, the original R2 and Groundwork folders, and an empty output folder. Keep old bakes. The local paths below are relative to this checkout.

```powershell
$r2 = 'Saved/Land02/Flint-County-Working-Land-R2'
$ground = 'Saved/SaddleGap01/Flint County'
$a = 'Saved/Land03/Edges'
$b = 'Saved/Land04/Landscape'
$c = 'Saved/Land05/Woodland'
python -B Tools/MapC/hymnal.py $r2 $ground $c --crown --protect --edges --living --woodland
python -B Tools/MapC/test_woodland.py $r2 $ground $a $b $c --regenerate --access Saved/Land01 Saved/Land03/EdgesHold
./Tools/VerifyFireTowerM5.ps1 -Stage Build
./Tools/MapC/RideWoodland.ps1 -Shortcuts
```

Run [verify.ps1](../Tools/SaddleGap/verify.ps1) one game at a time with `-Data` pointing at the chosen bake and a distinct `-Label`. Use `-Personal` for all visual and timed comparisons. Check runs use `Check4-12` unless noted.

| Extra flags | Purpose |
| --- | --- |
| `-MapCCheck` | Network contact and recovery |
| `-LivingViews` | 14 helmet views for each of `Views4-12`, `Views4-18` and `Views4-22` |
| `-LivingViews -WoodViews` | Forward, 30°, 38°, 46° and nearby stations in `Views4-12` |
| `-SaddleNight` | `Film4-22`, then [night_metric.py](../Tools/SaddleGap/night_metric.py) with `--poses 6` |
| `-MapCDrive -MapCRoute=7 -MapCShots -WoodPass` | Timed still sequence, full powered approach and return. Add `-WoodGlance` for the 38° approach, optionally `-WoodRepeat` for a complete powered traversal before the capture in the same process. |
| `-MapCDrive -MapCRoute=7 -MapCReal` | Real-time pace, repeat with routes 8 and 9. Run [ride_trace.py](../Tools/MapC/ride_trace.py) on those three logs with `--require-quality`. |

Run [woodland_views.py](../Tools/MapC/woodland_views.py) with `stills` and the three noon LivingViews run directories, or `motion` and two matching WoodPass directories. The latter checks settings, station, speed, timing, mirror, head angle, camera and frame sequence. Motion frames are full-resolution JPEG at 20 Hz of simulation time. Wall time during capture is unrelated to ride performance.

## Local evidence

On Win64 Development Editor, Unreal 5.9 game mode. The final vegetation and comparison code is at `2a6453f`. The C editor build executed five incremental actions. The build warned about the newer MSVC toolchain and Fab dependency metadata. The first diagnostic pose list attempted to stage at 538 m inside the turn. That spawn failed as expected for a non-recovery spot. The corrected list stages at 531 m and the powered capture traverses the actual cap.

- [Generation and negative checks](../Tools/MapC/test_woodland.py). The 26 control invocations produced their expected results, including rejection of known rough controls. A, held A, H5 and shuffled B reproduced their files. C preserved all 23,665 B records and added 1,439 trees, 3,364 lower crowns, 5,732 thicket plants and 326 litter sites. Unreal accepted 34,526 placements with no rejected roots. The 24 files reproduced exactly on clean generation and reordered restoration. A disposable 5 m inset to one lawn changed 704 plants (seven new cohort) and 2,950 paint vertices, all within 12 m. Only cell 2309 differs from the held access experiment.
- Edges `Surface.bin` SHA-256 `6c2c57a8ba167c1e06fee9ce89f4000c2a76af9d0da72b2e04020fac45212132`. B ground cover, AC-18 through AC-21, four drives, six links, gates, shed, margins, signs and turn stayed fixed. Seventeen opening checks, eight sign rays, the blocked-drive negative, field isolation and restoration passed. Minimum sign ray clearance 1.193 m. Nearest new tall envelopes cleared the house, hay and oak sightlines by 1.764, 0.582 and 7.959 m.
- B and C each passed 50,159 network checks including four recovery cases and 18/18 night bands over six poses. The 14 original helmet poses passed for C at noon, 18:00 and 22:00. The 27 comparison images reuse the original A/B captures at the three requested stations. All corresponding logged eye and aim values matched.

| Daylight sample | A Edges | B Living 01 | First trial | C Woodland 02 |
| --- | ---: | ---: | ---: | ---: |
| 404 m wooded background | 15.74% | 44.71% | 13.70% | 15.38% |
| 404 m open lawn | 87.60% | 88.37% | 87.26% | 87.71% |
| 526 m beyond turn | 10.32% | 43.36% | 0.43% | 1.70% |

The repeatable 1080p sample counts bright warm ground-like pixels below the crowns, outside sky and the intended openings. Its boxes and color test are in the view checker. Shadows, bright leaves and bark affect this proxy. Independently, the plan rays cross on average 1.68 / 1.35 / 4.23 distinct 10 m depth bands of understory at 404 m and 3.97 / 3.39 / 8.77 at 526 m (A / B / C). The first trial hid the ground but produced stiff upright fans and too much uniform screening near the rider. C opens that front rank, breaks up the stems and uses smaller, spreading leaf clusters. Compare `Forms.jpg` at 512 m on return and `Foliage.jpg` in the local evidence folder.

## Motion and assets

The matched route 7 driver held about 8.89 m/s (19.9 mph) on open stretches, slowed for the public turn and returned. The clocks read noon, the helmet HUD was off and the engine ran under power. In the diagnostic batch, the clump at (−2543.01, 11504.30) was ValleyShrubDogwood and the other two were ValleyShrubOak. The −21,92 page again arrived at frame 243 in C and left at 1747. It was present for all 1,431 forward frames. Direct still comparisons on the alternate pose list scored 47.41% bright ground in B, 47.40% pinned, 40.65% pinned with no fade and 16.39% in C. Minor sampling differences between the two pose lists reflect their different approaches and settling histories.

- `Saved/Land05/Glance.mp4` shows the second powered approach after a full traversal in each process. Top is B and bottom C. Both fresh and repeat captures span 310.879–461.304 m at 38° (340 frames, 17 s). The recorded pose, yaw, station and speed agree at every logged frame. On the repeated shot the largest local brightness changes near 391, 404 and 440 m follow the foreground trunk, sapling and mailbox. The saved `Steps.jpg` shows adjacent frames. The exposed ground of B resolves into individual shrub silhouettes late on approach. C already has a dark lower canopy behind the resolving detail.
- `Forward.mp4` uses the same arrangement, 310.879 m through the full 556.534 m turn to 308.665 m on return. All 1,431 frames (71.55 s) match, with 12 B and 15 C render frames reporting vegetation page changes. The preroll can start the sequence with a mirror one or two render frames old. The mirror refreshed on every subsequent captured frame. The files show the top 648 rows of each 1920-wide frame, without interpolation or sound. Full frames including the cluster and controls are retained under `Saved/SaddleGap01/Runs` with the WBforward and WCforward suffixes.

Both encoded clips were decoded at normal playback speed for frame difference scans. I checked adjacent source frames around the largest local changes. In the forward clip, a small tree crossing the bright lawn near 395 m outbound and foreground foliage passing the clearing near 347 m inbound explain the peaks in the long-drive windows. See `ForwardSteps.jpg`. I saw no whole layer switch, sudden shadow change or obvious cockpit trail in the sampled sequences, including the release of 3,323 instances near 496 m. The sampled frames and page events are separate checks.

**Asset recommendation.** Keep the current library for stand depth and the middle distance. More residency alone did almost nothing, and full-detail brush left rows of bright, exposed trunks. Combining existing materials with varied stem height, a lower storey and staggered transitions recovered the occlusion of Edges while keeping the lawn. Close to the verge, some existing leaf sprays still read as broad fans, with repeated silhouettes and high contrast under backlighting. The smallest useful future trial would compare a single locally characteristic, multi-stem understory form such as flowering dogwood with finer branching at identical near-edge roots, especially at 320 and 512 m. Compare the same passes, silhouette, shadow cost and frame tail before considering a library change. This is a proposed follow-up only.

## Frame pacing

RTX 3070, DX12, 1920 × 1080, one fresh Development game process per run, manual MT-07 with V2 recorded layer, personal settings and fixed noon. The ten timing runs shared one graphics profile hash. No capture or video encoding during timing. Routes 7 and 8 traverse the lane from opposite approaches. Route 9 stays on Bellflower. Times are in milliseconds from the wall-time CSV. Memory is peak process resident / peak total device use in MiB. The second set reverses the comparison order.

| Build | Route | Median | p95 | p99 | Max | >16.67 / frames | Memory |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| B | 7 | 9.47 | 12.87 | 14.63 | 55.62 | 38 / 20,296 | 3450 / 4862 |
| C | 7 | 9.27 | 12.16 | 13.68 | 38.51 | 22 / 20,922 | 3446 / 4676 |
| B | 8 | 8.84 | 12.79 | 14.55 | 43.83 | 45 / 21,204 | 3389 / 4838 |
| C | 8 | 9.74 | 12.48 | 13.82 | 38.52 | 28 / 20,103 | 3450 / 4798 |
| B | 9 | 8.60 | 12.08 | 13.61 | 15.71 | 0 / 3,754 | 3453 / 4951 |
| C | 9 | 8.79 | 12.56 | 14.96 | 23.80 | 12 / 3,673 | 3461 / 4780 |
| C repeat | 9 | 8.40 | 12.46 | 13.98 | 16.86 | 2 / 3,757 | 3461 / 4946 |
| B repeat | 9 | 8.52 | 10.90 | 12.26 | 16.02 | 0 / 3,861 | 3482 / 5024 |
| C repeat | 8 | 9.12 | 12.37 | 13.92 | 40.75 | 21 / 20,934 | 3442 / 4829 |
| B repeat | 8 | 9.15 | 12.06 | 13.40 | 43.56 | 12 / 21,029 | 3424 / 4825 |

Across the initial three rides B/C recorded 83/62 frames over 16.67 ms and p99 of 14.48/13.86 ms. All runs had zero dropped simulation steps during the measured drive. A catch-up warning at level startup preceded staging. No VSM page pool or marking overflow was reported. Across all runs the tire verifier checked 315,130 patches including the repeats, with zero lost or unreachable contacts and a maximum mesh mismatch of 0.0000051 mm.

The 0.90 ms route 8 median difference did not recur. The largest route 8 spikes on both versions occurred around 60, 121 and 182 seconds. Their cause remains open. On Bellflower the higher p99 recurred (+1.35, +1.72 ms), although the C over-budget count fell from 12 to two on the repeat. Checking 50 m intervals showed changes across multiple intervals. C's GPU p99 was 11.83/11.36 ms against B's 10.76/9.92 ms and the render thread was also slower at p99. The two repeat misses at 19 and 115 m had GPU times around 7.4 ms. The data suggests some extra rendering cost, with no single confirmed cause or page fault. All measured p99 values stayed under the 60 Hz budget. These results allow occasional hitches and do not promise a locked frame rate on every device.

## Handoff and limits

Both shortcuts were opened separately and closed normally after verification. The startup logs confirm the shared Golden Hour profile at 18:00, TAA at 100%, trees/grass/shadows 2, 30 Hz mirrors, 17 sites, local MT-07 recording and V2 with 20 loops. Only C logged `Living Landscape 02 woodland active`. The comparison copied and checked 41 personal settings and audio files. The original profile and launchers remain intact.

Local review material lives in `Saved/Land05`. Start with `Glance.mp4`, `Forward.mp4`, the nine three-way still comparisons, `Site.png` (surveyed placement plan), `Openings.jpg` and `Forms.jpg`. Check `QA/C-verify.txt`, `Results.txt`, the route CSVs, headlight tables and `Links` logs for evidence. Use either shortcut in that folder.

- `B - Hymnal Lane - Before (Living Landscape 01).lnk`
- `C - Hymnal Lane - After (Woodland 02).lnk`

These are local Editor game launches. Native controller feel, subjective quality at full refresh, other hardware and other graphics settings remain for Tyler. Automated motion samples at 20 Hz cannot rule out single-frame artifacts at 60 Hz. No new packaged distribution, physical validation or county-wide rollout was attempted.
