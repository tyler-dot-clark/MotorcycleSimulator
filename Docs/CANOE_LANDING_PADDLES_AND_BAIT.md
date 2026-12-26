# Paddles & Bait at Canoe Landing

## Surface cleanup · Phase 4.2 decision check

Tyler Clark reviews this two-surface visual defect correction against 1b8646c and Yard07. Both owner drafts were available. Dependencies are the R2 kit, ReviewBanks, the accepted contact mesh and the personal comparison profiles.

- Design philosophy, Make practice useful out in the county. Let the concrete edge and worn end of blacktop predict the two grip changes without lane paint or prompts. Check each wheel on the way out too.
- World Bible, Canoe Landing. Keep the seasonal outfitter's kickstand strip distinct from the community turnaround. Preserve the rack view, carry, trailer access, work court, water and sign.
- Roadmap, Where we are and Phase 4. Limit this to surface presentation from GIS. Keep identities, grades, collision, recovery and the previous rides. No roads, Motor Works changes, assets from outside the project or 4.3.
- Acceptance requires matched stopped and moving helmet views, deterministic regeneration and relocation, independent grip, clearance and return checks, warm paired Route 3 timing and separate moving low-sun measurements with the same settings. Success enables a local comparison ride only.

## Design decision check

Tyler Clark reviews Phase 4.2 on the accepted 1bdc62d ride. This feature depends on the corrected carry, separate water channels, Land10 ReviewBanks, the R2 design and the frame-pacing launcher. Both private references were available.

- Design philosophy, Give every road a reason to exist. Make the gold paddle visible before the gravel decision in both directions. Provide a flush firm stop, a clear exit and a second chance around N068 with no prompts.
- World Bible, Canoe Landing and Sound and light. Canoe Landing is the community. Paddles & Bait is its seasonal east-bank outfitter. Separate visitors from the working court. Connect a numbered rental at the hatch to the existing display racks. Let the last vest catch the light while the riverbank remains dark.
- Roadmap, Where we are and Phase 4. Tyler approved this step after his 4.1 playtest. Keep Motor Works distinct, retain IDs, existing public geometry, pad, recovery, channel and access. Only the private yard, shop, paths and associated local details may change. No Summer Row, Motor Works redevelopment, 4.3, new mechanics, traffic, interiors or guidance.
- Acceptance requires deterministic fit and clearance checks, powered arrivals from both sides and departure, route and contact regressions, matched helmet and night inspections, personal review shortcuts and warm paired tests against Land10. Check p99 below 16.67 ms, no driving loss or intervals over 100 ms, unchanged approved quality and localized costs. Passing enables Tyler's review only. Retain the rare freeze as an open risk.

## Local review

Open `Saved/Land11/Rides` in the owner checkout. Exit each session before opening the next. These are independent fullscreen Win64 Development Editor game shortcuts with Python disabled for the ride. Leave the five waterfront shortcuts in `Saved/FramePacing/Rides` and their source profiles in place.

1. **Motor Works to Paddles and Bait**. Ride out of Motor Works. Follow the Canoe Approach toward the river. At the fork, follow Rentals straight ahead, then take the gravel on the left. Stop on gravel and on the firm strip. Look for 07 at the counter and at the canoe racks. Try the exit and the road back.
2. **Return from Canoe Landing**. Starts on the public approach facing back toward the shop. Check the reverse face and right turn. For the entire missed-turn maneuver, ride past the driveway on visit 1, circle in the public pad and come back. Home and recovery stay on public ground.
3. **Golden hour at the fork**. Approach the closed shop from the east. Compare porch depth, mirrors, hatch, vest and the transition into shade.
4. **Night at the fork**. Repeat with each beam, stop, kill the engine, listen, then return to the existing carry. The display stays small and the bank should stay dark.

Quick owner checks include slow steering at full lock, footing on the small cross slope, braking on both surfaces, finding the walk west from the wet end without assistance and restarting. Please flag any freeze with the landmark, time and direction. A personal controller or listening verdict is still outstanding.

## Source and rebuild

The December 24 handoff ZIP begins `6ebafbad9c46` (SHA-256). The R2 GeoPackage begins `5f3b1232d532`. Baseline Land10 ReviewBanks manifest begins `ba7721ca5b6e`, approved-layout Yard07 manifest `72ac343568bf`. Full design inspected, including all seven sheets, both porch studies, the CSVs and the 18 spatial layers with 83 keyed records. Layer styles are excluded. Status gates keep six obsolete stacks, reference boundaries, tests and parked vehicle envelopes out of the runtime art. REF0066 uses the reserved cutout in SITE057. The private east flare follows the authored service mouth. Map C uses east and **minus** north in metres. Only the grading study uses N068-relative coordinates. The generator verifies N029, N068, N069 and the corrected timber footprint before any earthwork.

Use an empty destination for each generation. Run from the repository root with the existing QGIS Python environment. The local kit must stay outside source control. Supply its extracted path, the accepted [waterfront](CANOE_LANDING_WATERFRONT.md) bake and the paths for a fresh candidate and disposable trial. Example replay with new names follows.

```powershell
$q = 'C:\Program Files\QGIS 3.44.16\bin\python-qgis-ltr.bat'
$base = 'Saved/Land10/ReviewBanks'
$kit = 'Saved/Phase42Handoff/Canoe Landing'
$data = 'Saved/Land11/Rebuild01'
& $q -B Tools/MapC/paddles.py $base $kit $data
& $q -B Tools/MapC/test_paddles.py $base $kit $data --trial Saved/Land11/RebuildTrial01
./Tools/VerifyFireTowerM5.ps1 -Stage Build
./Tools/SaddleGap/verify.ps1 -Personal -Data $data -Runs Check4-12-Down -Extra '-DisablePython -MapCCheck -CarryCheck -WaterCheck -PaddlesCheck' -Label RebuildCheck
```

The reviewed outputs here are `Yard07` and `Trial07`. Run `./Tools/MapC/RidePaddles.ps1` once after building and `./Tools/MapC/RidePaddles.ps1 -CheckOnly` to recheck. The script checks the bake, copies the matching WaterfrontPacing profiles on first use and refuses mismatched links. Use the verification runner with another data folder for experiments. The live game never edits the study. No packages, recordings, owner drafts, shortcuts, captures or raw kit files belong in Git.

### Edit boundaries and proof

- `paddles.py` reads named GIS footprints, paths, fixture points, widths and sightlines. The CSV supplies graphic sizes. Projection onto live public axes, insertion of edge chains, private grade masks, fitting to the incoming terrain, living cover and plant clearances are offline work. A larger public change can trigger an explicit dependency review, including a mismatch at a protected node or a tie more than one metre out. Regenerate the accepted road and terrain inputs upstream first. Keep dependent fixture points and paths grouped with any intentional building move in GIS. The current shop envelope and openings fit this 25 × 15 m building. Resizing it or rotating a frontage past the east-west frame convention needs a fresh fit review.
- `paddles_grove.py` samples each named feature independently using fixed candidate seeds and rejects conflicts without reseeding the rest of the site. Eight new shade trees and 347 lower plants supplement surviving vegetation. The 95,270 final placements use the existing forest, distance and shadow systems. Ground height comes from the current triangle under each placement at load time. All 2,979 local planting probes had support and missed the riding surfaces. Tall growth leaves 1.118 m minimum radius-adjusted sightline clearance.
- `test_paddles.py --trial` copies the kit. It moves BAY1 and the cart endpoint 3 m west and ENTRY and its two sight targets 3 m east and 0.5 m south. The roof datum dropped 9 cm and the board rose 12.07 cm. Grade, cover and affected plants followed. All 30 other anchor rows agreed within 0.01 mm. Sight endpoints, cart meeting point and perimeter supports were checked. Road records, place IDs, water, lettering and tow input stayed byte-identical. Reloading the untouched source regenerated all 41 files identically. Unreal also rendered the moved and approved versions in PBTrial and PBNoon. Compare views 02, 10 and the unchanged storefront 06. The approved-layout folder alone drives the shortcuts.
- An earlier repeat exposed a roughly 0.13 mm disturbance at a distant parking witness caused by tied nearest samples. The plane fit now includes the whole 2.23 m radius. An earlier 6 m quantized neck now measures 5.800 m between flare and aisle. Raw source never needed a correction.

### Art and replacement

`Paddles.txt` is generated. Each row gives key, east, south, datum, yaw, width and depth or sign height in metres and degrees. Keep GIS transforms, terrain, rider contact and existing recovery independent of art. In `PaddlesPlace.inl` the shop pivots at the middle of the front wall on the porch top, 12 cm above grade, with local X into the building and Y toward the return end. `FPaddlesFrame` converts the authored door, hatch, window, ice, stock, return and lamp pins to that frame. The porch extends three metres toward the lot. `PaddlesShop.inl` owns the shell, roof profiles, posts, counter, cooler, merchandise and service details. The open and closed dressings are selected at construction for the fixed review presets. There is no running shutter simulation.

The two low racks pivot at the footprint center with long axis into the site. The repair shop pivots at its center with doors facing east. Board pivots are at finished ground, front face toward local minus X, lettering centered on the visible panel. CL01 reuses the public board. PB03 faces east only, PB02 has two faces, PB01 crowns the porch, PB04 labels the hatch, PB05/06 share one door, PB07 repeats at the second rack and hatch, PB08 marks the wet end. PNGs are decoded at construction with a mip chain and a shared painted wood master. `Tools/CreateCountyArt.py` with `-CountyBoardOnly` regenerates that master inside the existing Unreal Python art workflow. Missing graphics fall back to text. The ready check requires the supplied art.

For a future swap, follow [Waterfront assets](WATERFRONT_ASSETS.md). Replace a visual builder at its local transform, keep its original fallback and separate obstacle proxies, disable extra mesh collision, verify roof clearance, scale, shadows, painted faces and night lighting. Recheck camera images, visitor tire logs, trailer trial and the controlled edit. These are procedural roles with explicit adapter boundaries. The new buildings have no automatic marketplace import system. No storefront geometry is saved in a map level.

## Ground and access evidence

The original centerlines, 26,122 protected lane, junction, pad and timber faces and all 424 outer edges passed comparison. The private remesh adds 18,638 posts. The yard contains 14,946 private faces, with zero new road IDs. Across the site the maximum fill is 0.868 m and cut 0.565 m. Shop and porch grade is 198.08 m, repair shop 196.06 m, storage roofs 196.23 and 196.51 m. The unoccupied firm strip at 197.33 m has a 1% fall on each axis and 43.20 m² measured area. All 4,459 plane probes at 10 cm spacing passed within one micrometre. Local cut and fill peaked at 13.89 and 13.26 cm. Eight car envelopes and four bike stalls fit. The parking, strip and return low points have downhill neighbors at least 26, 44 and 26 mm lower respectively. This screens for traps without simulating rainfall.

The visitor drive peaks at 1.06% grade, trailer lane 2.88%, staff delivery 11.32%, walk 7.92% and pickup 2.07%, measured at 5 cm intervals. The separate seasonal walk measures 159.79 m plus 31.43 m for pickup. Its closest buffer to the full 13 m public turning disk is 2.817 m. A 5 × 1 m carry envelope including the turn clears the studied fixtures by 1.277 m. No new vehicle crossing, public lane, map destination, walking mode or private respawn was added.

Across 4,292 forward poses, the consecutive sweep has **0.412 m** minimum margin on the final ground, tighter than the study's approximate 0.68 m. Clearance to the garage is 2.242 m, vegetation 1.920 m. The load-to-pickup gap drops to 0.279 m at up to 44.19° articulation. The pickup wheelbase assumption is 3.2 m with 1.7/1.8 m tracks. Underbody assumptions of 19, 40 and 26 cm give minimum modeled pickup, drawbar and load gaps of 17.0, 38.8 and 23.1 cm. Peak pitch and roll gradients reach 5.59% and 5.84%. This tests a single forward loading stop with carts out of the way. Neither actual towing, reverse motion, suspension travel nor simultaneous vehicle clearance has been validated.

## Unreal and visitor verification

The incremental MotorcycleSimulatorEditor Win64 Development build (UE 5.9) completed four actions including both affected compilation units and relink. DLL SHA-256 begins `34933cad60c86c20`. The first build caught a controller scope error in the view harness. After correcting it, successive builds succeeded. UBT warned about the newer MSVC 14.52 toolchain and the existing Fab / ToolsetRegistry dependency. The board-only commandlet completed with zero errors. Gameplay source for wheels, drivetrain, controls, audio, headlight, mirrors, clock and camera was left intact.

The standard runner below creates a fresh personal test copy. Use separate invocations, one at a time, with distinct labels. The powered visitors are accelerated deterministic simulation checks. Keep the normal real-time route separate.

```powershell
$run = './Tools/SaddleGap/verify.ps1'
$B = 'Saved/Land11/Yard07'
$p = @{ Personal=$true; Data=$B; Runs='Check4-12-Down' }
$visit = '-DisablePython -MapCDrive -MapCRoute=3 -PaddlesVisit'
& $run @p -Extra $visit -Label PBEnter
& $run @p -Extra "$visit -PaddlesMiss" -Label PBReturn
& $run @p -Extra "$visit -PaddlesMiss -MapCShots -RiverPass" -Label PBFilm
& $run @p -Extra '-DisablePython -MapCCheck -CarryCheck -WaterCheck -PaddlesCheck' -Label PBTowFinal
& $run -Personal -Data $B -Runs Views4-12-Down -Extra '-DisablePython -PaddlesViews -LandPace' -Label PBNoon -CsvFrames 750
```

| Observation | PBEnter | PBReturn |
| --- | ---: | ---: |
| Powered distance, m | 3,122.84 | 3,323.34 |
| Harness checks passed | 60,281 | 64,884 |
| Entire 120 Hz trace, steps | 58,494 | 63,096 |
| Yard samples | 5,448 | 5,708 |
| Peak wheel increment, mm | 2.115 | 3.686 |
| Peak pitch increment, degrees | 0.0646 | 0.0646 |
| Maximum lateral error, m | 0.487 | 0.486 |
| Public recovery station, m | 51.62 | 55.82 |

Both runs completed 11 legs with both tires in contact and in reach throughout, no reported driving losses and no private recovery. Only the return visit used the existing turning pad. The two wheels crossed the gravel boundary independently. Both stops reached 0 km/h with the engine idling, 0.75 s on gravel at 0.66 grip and 2.60 s on the firm surface at 1.00. Both came off the strip, rejoined pavement and rode home. Wheel contact continues to select the existing gravel or hard surface audio. Instrumented peak handlebar input was 26.03°. These test-only trajectory and camera witnesses use fixed coordinates to catch displacement. They have no authority over production placements.

PBTowFinal passed 30,034 checks including two crossings, four recoveries, junction, shoulder, three releases, powered carry and water checks. 248,936 runtime surface probes had no misses. At every pose both full envelopes, from local low ground through 3.2 m above high ground, cleared Pawn-channel blockers. Maximum local relief 0.356 m. The separate 45 cm centerline tongue check retained 0.427 m. Overhead is covered by rendered-prop reservations and tower-free work area plus collision boxes, not a sweep of individual leaves or noncolliding trim.

### Visual inspection

The first inspection found flat black windows, deep shade obscuring merchandise, dark faces on the approach signs and raised-looking parking marks. A single dim display backer behind shelves, local warm pools aimed into the porch, soft daytime bounce, mip-filtered paint with a small sky return and thinner shadowless parking marks addressed those findings. After the second pass the display was toned down, the roadside poses corrected to the lane, and irregular plant clusters added at the walk and yard edges. No global exposure or vegetation settings changed. The reference concept is more weathered than the procedural art. Rectilinear goods, new-looking metal, simplified foliage and the unoccupied garage remain visible up close.

For the paired views repeat PBNoon at 18 and 22 hours and on Land10. Use `-PaddlesDetails` with `-PaddlesViews` for the walk, boat issue, receiving and rear inspection. The helmet sits at each bake's ground height. The two headlight witnesses are at the same aisle pose in views 04 and 13. PBSlots, PBTrial, PBNoon, PBEvening, PBNight and PBBase12/18/22 each passed 28 checks for 14 views. The 750-frame noon VSM profiles for the approved site, details, trial and control reported no marking or pool overflow. The first night CSV attempt, PBNight1, passed the poses but **failed** profile acceptance because the VSM flag column was absent. The repeat at night checked images and logs only. It cannot establish a night GPU flag count.

The moving visit PBFilm passed 69,002 checks and logged 1,330 frames. Inspected samples from the east-only fork, opposite approach, gravel lip, lean into parking, parked head turn and rejoin. The earlier PBMotion1 captured the direct entry. The local `Saved/Land11/Review.html` compares matched views, the disposable edit and three silent image sequences from PBFilm. It uses 1,442 local files under the run folders. The script parsed and all file references resolved. Keep the local run folders in place. This evidence is separate from scoring.

## Frame pacing

Matched the [4.1 protocol](WATERFRONT_FRAME_PACING.md) in the same Win64 editor module. Separate personal profiles, fullscreen DX12 1920 × 1080, TAA 100%, trees, grass and shadow level 2, live 576 × 176 mirrors at 30 Hz, V2 recorded layer active and stereo river verified on all eight trips. Real-time route 3, 11 legs and 3,252.81 m per run. Noon. No additional traces, screenshots or CSV profiler. No changes to 120 Hz, eight-step maximum, controller polling, frame cap or graphics. Warmups A00 and B00 preceded the AB, BA, AB score.

```powershell
foreach ($id in 'A00','B00','A01','B01','B02','A02','A03','B03') {
    $data = if ($id.StartsWith('A')) { $base } else { $B }
    & $run -Personal -Data $data -Runs Check4-12-Down -Extra '-DisablePython -MapCDrive -MapCRoute=3 -MapCReal' -Label "P42$id"
}
$dirs = (Get-ChildItem Saved/SaddleGap01/Runs -Directory -Filter '*-P42?0?').FullName
& $q -B Tools/SaddleGap/test_frame_pacing.py
& $q -B Tools/SaddleGap/frame_pacing.py --detail Saved/Land11 @dirs
```

| Trip | p50 / p95 / p99 / max, ms | Init discards | Driving discards | Peak MiB |
| --- | --- | ---: | ---: | ---: |
| A00 Land10 | 8.00 / 11.21 / 12.29 / 27.69 | 38 | 0 | 3634.5 |
| B00 Yard07 | 8.11 / 11.54 / 12.74 / 27.44 | 40 | 0 | 3813.5 |
| A01 | 7.96 / 11.23 / 12.35 / 16.46 | 35 | 0 | 3609.3 |
| B01 | 7.92 / 11.47 / 12.56 / 22.56 | 37 | 0 | 3819.1 |
| B02 | 7.89 / 11.53 / 12.60 / 16.56 | 40 | 0 | 3749.0 |
| A02 | 8.08 / 11.49 / 12.63 / 15.69 | 33 | 0 | 3650.5 |
| A03 | 8.06 / 11.43 / 12.56 / 16.07 | 31 | 0 | 3649.0 |
| B03 | 8.02 / 11.30 / 12.39 / 22.31 | 37 | 0 | 3801.8 |

All eight ledgers reconciled with the two clock phases. The five analysis tests passed. No intervals exceeded 100 ms and no warm steps were discarded. Among the scored runs the median of the three p99 values was 12.563 ms on Land10 and 12.560 ms on Yard07. The three candidate trips had two individual frames above 16.67 ms. They were on FC-0021 at 2,208.78 m and internal road 201 at 2,338.48 m, away from the private site. Render timing there was 24.69 and 23.95 ms with GPU around 8.6 ms. This does not isolate a cause. Peak memory increased by about 153 MiB comparing medians. These results do not close the rare freeze or establish a guarantee on another machine.

### Separate diagnostics

| 400 measured approach intervals | Land10 p99, ms | Yard07 p99, ms |
| --- | ---: | ---: |
| Noon | 12.287 | 12.383 |
| Golden hour | 17.705 | 18.722 |
| Golden hour repeat, control first | 17.908 | 18.468 |
| Night | 9.321 | 10.237 |

The first four lot inspection views (PBSlots) measured 12.193 ms p99 at noon. Golden hour **misses 16.67 ms on both versions**. PBGoldA/B repeated the approach with 750-frame profiles in the reverse order to the initial B/A view captures. No VSM marking or pool flags. The fork is the expensive view. In the zero-based CSV interior window 64–141, mean GPU shadow depth cost was 5.78 ms A and 5.79 ms B versus 1.66 ms at PBNoon. In the three subsequent 78-frame windows beginning at 203, 342 and 481 it was 0.93–1.32 ms on B. The first pose also follows startup. This suggests a shared low-sun shadow cost and a small incremental site cost, without isolating all driver or warmup effects. These are screenshot diagnostics with settling frames, separate from the uninstrumented moving protocol. Keep the accepted shadow quality. A proposed follow-up would repeat the fork later in a moving golden-hour lap and test the same view after a complete warm loop.

### Existing routes, lighting and sound

Using the same `-Personal -DisablePython` runner and Yard07, PBRWater repeated the contact suite. The carry is at 194.157 m above the tributary at 192.184 m, with bed 191.915 m. The Flint remains 46.53 m away at the measured reach. Both directions of powered underpass clearance passed. PBRFarm (Check4-12-Down, route 4) completed 3,005.43 m with 48,263 checks. PBRReturn (Check4-18-Down, route 5) completed 4,332.95 m with 73,521 checks. No driving steps discarded on those accelerated tests. PBRShore and PBRWoods used Views4-12-Down with `-LandPace`, 750 CSV frames, and `-WaterViews` or `-RiverViews` respectively. Both passed. Inspected shore, underdeck, timber, road, farm and wooded approach images. The approach p99 readings were 12.347 and 11.738 ms respectively.

Film4-22-Down `-SaddleNight` with and without `-FarmNightReturn` passed 43 checks each. `Tools/SaddleGap/night_metric.py` with `--poses 6` gave 18/18 on PBRBack. PBRLighting had **17/18** on the sparse test. The same 4596.1009 m far band as 4.1 still had only 78 of 80 required points. Kept this unscored band. An additional `--stations 4596.1009 --full-grid` run passed 3/3 with 274 far points and off / low / high luminance 5.67 / 22.16 / 54.65. No threshold changes.

The existing local `Saved/Land10/test_water_audio.exe` on the new personal River.wav copy passed at 44.1, 48 and 96 kHz. River −41.7 to −41.8 dBFS, creek −38.4 to −38.6 dBFS and worst overlap peak 0.166 at 200%. No new cooler or rack tap loop was added. The optional sounds in the older design study were deferred to preserve the existing mix. Logged layer activation and an offline river check do not substitute for Tyler listening at the new stop.

## Local handoff

`./Tools/VerifyRegression.ps1 -Tier Timing` passed on 251d49a (only this report was being edited) in 119.18 s. County60, County30 and County120 took 39.74, 38.63 and 40.58 s with 25 editor warnings each. This is the timing tier, not the full product or release suite. The same module hash was present afterward.

The four numbered shortcuts under `Saved/Land11/Rides` were first checked by the script, then each actually opened and closed via its own game window. All four reached responsive manual MT-07 gameplay, loaded 32 anchors, enabled V2 and the local recording, and reported stereo river, 100% TAA and live mirrors. All exited 0. Local evidence is in `Saved/Land11/Tested1.log` through `Tested4.log`. The first start was Motor Works, the second FC-0063 at station 113 facing the return, and both evening arrivals used the same eastern approach at station 1476. The shop logged open at 12 and closed at 18 and 22. The five original frame-pacing links remain separate.

Changes are on `codex/canoe-landing-paddles-and-bait` only. Checkpoints are 92e54a5 (scope), 2f2bb3e (powered visitors), 72aa144 (generation, private grade and GIS trial), 41bc7d6 (shop and lettering) and 251d49a (inspection, trailer survey and local launches), followed by this evidence. No push, PR, tag, release, merge, sprint change or approval for 4.3. The ride is ready for Tyler's review on this PC. No cooked package, other device, human controller session, physical tow validation or personal listening approval is claimed.
