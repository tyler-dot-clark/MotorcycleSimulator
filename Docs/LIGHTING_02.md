# Lighting 02 | Local Ridge3 comparison for Tyler

## Decision check

- The roadmap's Where we are and Phase 4 keep 4.2 and the waterfront intact. Test readable shade on the accepted Living County 01 Ridge3 and Roads 01 footprint at b57e59c. Preserve identities, access, artwork, handling and contact. No expansion, promotion or release.
- Design philosophy, Give every road a reason to exist. Read the turn from the seat in time to choose it, then recognize the same road on return without extra guidance.
- World Bible, Mill Creek First Baptist. Preserve the landmark silhouette against the ridge and distinguish the shaded entry from its surrounding walls. Keep neighboring homes subordinate.
- Architecture, Prior work and reuse. Use CountySky's fixed panorama and cycling reference, RoadsSigns, FFlintScene text, ExpansionViews and route 11. Lighting 01 protects evening but leaves midday untested on these vertical faces. Compare open and wooded roads in both directions, including earlier districts. Seek steady 60 FPS Ultra and paired 30 Hz mirrors. Only Tyler decides adoption.

## Inspection scope

Live targets under /Game/County/ are M_CountySky, M_CycleSky, M_GoldenSky, M_PaintedBoard, M_Brick and M_RoadsideLeaves_Lighting01. Inspect /Game/ArtLab/Materials01/M_LaneAggregate as the drive control. Recheck after implementation. Separate game checks cover applied lighting, procedural surfaces and text, motion, pacing and mirror delivery.

## Reproduce and roll back

Local development game, MotorcycleSimulatorEditor Win64 Development on UE 5.9, tested source 82fee96. The original ride stays in Saved/LivingCounty01. Under Saved/Lighting02/Play use A for Living County 01 and B for Lighting 02. Both use the existing Ridge3 data, Roads 01, Ultra and manual MT-07. Both force `-CountyDaylight` on every launch after loading display settings. The only additional B flag is `-Lighting02`. The pause menu still controls time in the ride. Separate writable profiles use the same audio seed and copy the approved control settings on first launch. The local launchers were checked with `-Verify` and the game checks used isolated profiles, offscreen and muted. Close one before starting the other. Select A or omit the flag to roll back. No personal profile migration.

In each version, switch from evening with the cycle running to Daylight with the cycle off. Compare that result with a fresh daylight start. Ride from Motor Works along Old Landing toward Mill Creek. Take Porch Row toward Church Lane. Read all three destinations before reaching the intersection. Look left for the church. Ride toward the ridge and look left for the pole, mailbox and shaded porch. Return through woods and check the mirrors. Tyler judges legibility at his own riding speed.

## Diagnosis

The December 29 rider log began on the moving evening sky and then changed to fixed noon. Starting directly at noon made the sign readable on the original build, so a comparison of fresh starts alone missed the fault. The photo rig reproduced the almost black façade and illegible sign by requesting the fixed panorama mid-session. Both noon modes specified 0.39 on A. The lighting reaching vertical surfaces depended on the captured panorama.

- Switching at the original origin gave a sky irradiance constant coefficient (RGB SH0) of 0.125 / 0.136 / 0.132. Raising only the intensity to 0.54 and 0.70 left that input unchanged and the words dark.
- A later capture from 1,500 m restored the sign. Moving the initial capture up there without waiting failed (0.060 / 0.045 / 0.015). This rules out height alone. No capture relocation shipped.
- Waiting across a frame boundary **at the original position** yielded 1.150 / 1.481 / 2.356. The evidence points to capturing before the new dome render state is available. It does not identify every draw in the failed cube. New scenes still capture normally. On a panorama swap the candidate replaces the immediate request with one deferred request. The ticker works during pause, drops superseded requests by revision and checks the weak sky reference. No continual recapture, extra lamps, exposure lift or object-specific lighting.
- Fixed daylight remains 0.39. The cycle captures a separate noon reference (0.890 / 1.124 / 1.491). Add up to 0.09 with a smooth 10–26 degree solar elevation ramp to bring noon closer to fixed daylight. The sun path, low-angle sky function, mirror fill, shadow stabilization, oak correction and grading remain intact. This is artistic skylight balancing with the existing indirect lighting path, not a new bounce solver.
- The sign uses M_Flint on channel 0 plus the existing channel 1 return. A sample green sheet had byte tint 16/97/73. Guide triangles face the approach by winding. The Porch Row group uses forward (-0.940, 0.342, 0) for its separate DefaultTextMaterialOpaque lettering, near-white linear ink (0.98, 0.98, 0.91) and fitted size 41.47 cm. Church brick and timber use M_Brick and M_Wood. Both sunlit and shaded siding, and a sun-facing guide, provided controls. Correcting the incoming light restored the shade without material, AO or grade edits. No daylight return added.

## Rider views

The private viewer in Saved/Lighting02/Review.html links full-size originals. Select the fresh noon checkbox for a preservation check. Leave it unchecked to reproduce the fault. Use the 0.70 trial to see why increasing fill after fixing the capture weakened contrast. Fixed noon had direct intensity 6.4, exposure bias 0.74 plus unchanged user offset (0), fog density 0.0055, AO 0.92, contrast 1.023, shadow gain 1.083, DFAO history weight 0.85. Tests used 1920 × 1080, 100% TAA, Ultra, paired mirrors and VSync off for measurements. Personal VSync remains on.

For the fixed comparison use the existing isolated Ridge3 test profile, route 11, `-CountyTest -CountyReloadGraphics -AfterDarkHour=18 -ExpansionViews -ExpansionStops=73:618+73:606+73:655+72:722+5:480+22:90 -LightViews=0:Day+0:Keep+-55:Keep+-54:Keep+0:Keep+0:Keep`. Run once without and once with the candidate flag. Add `-SurveySky=0.70` only for the stronger study. The stopped rig rotates the bike, including its mirrors, for a glance. It logs road yaw and angle separately. Numeric view modes seek the running clock, then advance it each rendered frame. The first scout rejected an unsupported test spawn at 24:271 near the junction. Replaced with supported viewpoints from the other arms. No change to road or recovery logic.

Display luma in 8-bit screenshot codes, computed with 0.2126/0.7152/0.0722 RGB weights. Means include textures and shadows. These are image comparisons, not measured illuminance.

| Sample at noon | Region x y w h | Switched A | Switched B | B at 0.70 |
|---|---|---:|---:|---:|
| Three panels | 1253 190 229 114 | 16.1 | 64.2 | 85.9 |
| Church entry and gable | 595 244 221 99 | 12.8 | 36.0 | 51.8 |
| Porch | 802 295 306 43 | 5.7 | 34.9 | 53.0 |
| Open highway | 839 428 240 86 | 104.4 | 122.3 | 134.7 |
| Sky | 619 8 430 154 | 179.6 | 179.6 | 179.6 |
| Wooded pavement | 818 384 305 165 | 26.3 | 64.7 | 86.3 |

Fresh fixed A vs switched B measured 122.3 in both highway samples, 179.6 in both sky samples and 64.7 in both wooded samples. On the advancing clock at 12.016 h, highway A/B measured 119.3/122.6, woods 53.8/59.1, sign 51.3/57.9. The fixed and moving skies have different cloud patterns. The noon match is approximate. Sunrise and fixed Golden Hour comparisons differed by under 0.6 code mean absolute luma across each frame. The four stationary cycling woodland samples averaged 48.21–48.28 in the same road region. Spaced samples cannot rule out brief shimmer.

## Additional checks

- At FC-0073 station 618 m (yaw -30.65 degrees), the panel region median and 95th percentile rose from 4.5 / 55.4 to 32 / 147. These are mixed panel and letter samples. The sign, church (655 m, yaw -37.89 degrees, glance -55) and house (FC-0072 at 722 m, yaw -36.28 degrees, glance -54) keep their original orientation. The brightest-frame fraction of pixels at luma 254 or above stayed below 0.08% across both fixed series.
- Powered approach from station 554 m, peak 7.62 m/s. At about 594 m, roughly 36 m before the sign, I could identify all three destinations and arrows. The preceding 8 m sample was marginal. The FC-0072 ride from 3740 to 3972 m and reverse retained road contrast through successive tree shadows. These three tests lost zero simulation steps. Sampling at 8 m intervals does not resolve individual frames.
- Pausing, cycling off/on/off and resuming restored fixed Golden Hour with both mirrors in the isolated profile. The route continued with zero errors. Six continuous accelerated clock samples at the church from 16:01 to 20:18 showed the façade losing direct sun and the steeple becoming a silhouette. At 22:01 low and high beams differed in reach across the road sign, porch, woods and church. The dashboard stayed visible and the unlit grounds remained dark.

Additional live inspection targets for the final check are /Game/County/M_Wood and /Game/Flint/M_Flint.

## Frame pacing

The measured checkpoint is 82fee96, control flag off against flag on. The incremental MotorcycleSimulatorEditor Win64 Development build finished five actions. UE warned about the newer MSVC 14.52 toolset and the existing FabToolset dependency on ToolsetRegistry. No project or plugin configuration changes.

RTX 3070, Ridge3, advancing from noon, route 11, real time, mirrors on. Use the managed development harness with `-ExpansionPace=72:3812+72:3896+24:177+22:90 -PaceSingle -PaceMetrics -MapCReal -PaceClock`. Capped A then B, uncapped B then A, no capture. Each row is one run per variant, excluding the first five seconds of each leg. The local Timing.html includes each cold arrival, thread timings, GPU time, memory and step counts.

| Uncapped start | FPS A / B | p95 ms A / B | p99 ms A / B | Worst second FPS A / B | GPU ms A / B |
|---|---:|---:|---:|---:|---:|
| Ridge 3812 | 62.12 / 62.09 | 20.14 / 20.19 | 20.79 / 20.41 | 60 / 60 | 13.60 / 13.66 |
| Ridge 3896 | 61.15 / 61.40 | 20.45 / 20.31 | 20.90 / 20.77 | 59 / 59 | 13.96 / 13.77 |
| Church Lane 177 | 93.36 / 93.47 | 14.74 / 14.83 | 16.85 / 16.60 | 88 / 88 | 9.10 / 8.76 |
| Canoe Approach 90 | 77.86 / 78.12 | 15.02 / 14.94 | 15.84 / 15.65 | 75 / 75 | 11.04 / 10.94 |

- At the 60 cap, both variants averaged 59.97 to 59.99 FPS, slowest rolling second 59. A p99 was 17.48 to 17.74 ms and B p99 was 17.41 to 17.93 ms. Peak warm frame 19.18 / 18.51 ms. Peak first-five-second frame 25.28 / 20.33 ms.
- No warm frame over 33.3 ms and no lost steps in 28,317 requested across all 16 measured legs. Uncapped cold peak 23.62 / 21.87 ms and warm peak 23.49 / 21.56 ms. B peak sampled process working set 6714 MiB and device-wide memory 3400 MiB across both caps.
- Both versions missed the 16.67 ms uncapped p99 ridge goal, consistent with the previous Living County tests. No suspicious new timing difference at these stations. This does not prove a universal 60 FPS floor. Before increasing ridge density, profile the high render time at 3896 m and repeat these two legs at unchanged Ultra settings. Leave the existing visual treatment intact.

## Mirror delivery

Separate `-P2Delivery` checks at fixed noon, moving 18:00 and moving 22:00, Church Lane 177, Canoe Approach 90 and ridge 3812. The nine warmed windows contained 4,914 consecutive intervals. Both panes bound, each delivered 2,466 changes against 2,466 requests, no skipped IDs or mismatches. Rates 29.986 to 30.046 Hz per pane. Longest gap 54.03 ms and maximum observed request age 50.57 ms. No lost simulation steps. Readback itself brought the daytime ridge to 58.91 FPS. The sampled glasses retained rear road detail, with a different brightness response from the forward view. The existing separate rear capture and daylight fill remain in place.

## Startup and stability

Both launcher targets passed argument and seed verification. The private B test deliberately started from a saved Golden Hour profile with cycling enabled. The runtime reported the loaded profile followed by preset 0, cycle 0, hour 12.0000. Five fresh-start matched A / B pairs in the viewer use the same time and camera. The sign region measured 64.32 / 64.33, church 36.04 / 36.01, porch 34.86 / 34.90, highway 122.29 / 122.38, sky 179.60 / 179.61 and woodland 64.74 / 64.76. The largest full-frame mean absolute difference was 1.46 codes. Little visible change on a fresh fixed ride is expected.

FC-0022 at 90 m, locked rider view, live cycling noon, 240 consecutive frames in memory with `-P021ShadeCheck -P021Live -P021Lock`. Time advanced from 12.0297 to 12.0562 hours. In the central 960 × 360 crop, 8 × 8 block reversal RMS was 0.0202, peak 0.582, zero reversals over six luma codes. No frames missing. This four-second test does not cover every sun angle or continuous moving flicker. Judge moving foliage and actual reading distance on the personal ride.

At the adjacent home on FC-0072 at 795 m, the warm window was visible above the light falling on the foundation at 22:01. It was unlit in the earlier daylight view. The private viewer contains 47 entries and 172 distinct 1080p originals. Select **Compare fresh noon starts where available** for the five direct startup comparisons. Uncheck it for the same evening-to-day switch on both builds.

## Inspection and retention

The repository Unreal MCP probe confirmed the project and idle FlintBend level. The seven original material paths and reported shader statistics matched before and after. Post-checks also inspected the actual sign and timber materials. TestEditorHandoff passed 12 checks before and 14 after, including five runtime-only declarations each time. Editor statistics alone do not establish behavior in the game. Runtime logs and rider views provide the lighting evidence. No new assets selected. No controller, hardware, full regression or packaged build claim.

Lighting02 closed under Integration with 1,105,350,703 bytes charged and retained, zero recovered, 334,105,673 bytes free. No open outputs, pending reviews or viewer issues. Comparison sources, diagnostic evidence and the uncertain project thumbnail remain protected locally. No owner drafts, captures, personal settings or launchers included in Git.
