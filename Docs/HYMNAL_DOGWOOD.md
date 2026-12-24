# Hymnal Lane · Flowering dogwood trial

## Design decision check

Tyler Clark reviews this local Phase 3 comparison against [Woodland 02](LIVING_LANDSCAPE_02.md) at 48a4f27. Both owner drafts were available.

- Design Philosophy, Give every road a reason to exist. At the bend, break up the repeated leaf fans at helmet height. On return, leave the hay opening and cottage oak easy to recognize.
- World Bible, Mill Creek First Baptist. Respect the difference between long-maintained yards and volunteer understory. Keep the original woodland roots, gaps and farm entrances. Treat flowering dogwood as a summer understory species in this leaf-on scene.
- [Roadmap](FLINT_COUNTY_ROADMAP.md), Where we are and Phase 3 Living Landscape. Test one opt-in asset at the accepted near-edge positions. Keep the Woodland 02 data, road, collisions, riding systems, personal settings and Saddle Gap rendering controls. No road approvals, district rollout, season change or phase advancement.
- Compare the same pass and views near 320 m outbound and 512 m inbound. Look for finer branching, continuity in motion and comparable shadows and frame pacing. Verify both local launchers, including the control. Success enables a rider decision on this asset alone.

## Play the comparison

Run `./Tools/MapC/RideWoodland.ps1 -DogwoodPair` after building the editor. This uses the existing local Woodland 02 bake and the personal Woodland comparison profile. It creates a separate shared profile in `LocalBuilds/HymnalDogwood` on first use. Changes made there apply to both new shortcuts. Leave the old profile and its two shortcuts in place.

In `Saved/Land06`, close one game before launching the other.

- **C - Hymnal Lane - Woodland 02** uses the original geometry.
- **D - Hymnal Lane - Flowering Dogwood** adds only `-HymnalDogwood`.

Ride onto Hymnal from Bellflower. Near 320 m look about 45° left at the upright plants in front of the trunks. Compare the spacing between the leaves as you approach. At the long drive look across the lawn. Take the public turn past the gates, then look left at 512 m and back right toward the hay opening. Use H for a clear helmet view.

## Asset and scope

The opt-in model is built locally in `SaddleWoods.inl` using the existing county leaf atlas, bark, wind and folded leaf material. It represents summer foliage, without spring bracts. Three stems share a collar. Unequal leaders carry paired side branches, with smaller shoots rising or drooping from the same joints. Four seeded meshes share that construction. Each has 1,194 triangles. No asset import, installation or change to county lighting is required.

The first trial replaced only the 56 forked and 48 low woody plants in the near strip. The 320 m side view still showed a prominent upright fan. Its position matched a stand 64 code 51 root about seven metres away. The second trial includes that upright scrub cohort (60) and the existing young saplings (58). All 222 use original model transforms, road distance under 15 m and their control fade suffixes. Bramble, lawn boundaries, authored trees, distant canopy, cast-shadow policy and the underlying 34,526 records are unchanged. No station or rider distance selects an asset.

Each trial form is fit to the six extrema used by the existing soft crash brush calculation. Its horizontal radius is limited to the original maximum. A failed extent check logs an error and keeps the entire control nursery. The models share the control data files. Only the silhouette and branch structure change.

## Evidence on 07f82cc

Development Editor Win64, UE 5.9. Build via `./Tools/VerifyFireTowerM5.ps1 -Stage Build`. Five actions on the first trial and four on the final build. Warnings about the newer MSVC toolchain and Fab metadata remain. No change to the standard county, personal Woodland 02 shortcuts or baked data.

Use `./Tools/SaddleGap/verify.ps1 -Data Saved/Land05/Woodland -Personal` with a unique `-Label` per pass. Pass the flags below as one `-Extra` string, adding `-HymnalDogwood` only for D. Use QGIS Python with `-B` for the checkers.

| Run | Flags | Result |
| --- | --- | --- |
| Views4-12 and Views4-18 | -LivingViews -DogwoodViews | 14 matched poses each at noon and golden hour, 28 checks per run. `Tools/MapC/dogwood_views.py Saved/Land05/Woodland CONTROL_DIR CANDIDATE_DIR` verifies population, poses, graphics and image differences. Reversing the arguments correctly failed. |
| Check4-12 | -MapCCheck | D passed 50,159 network and recovery checks. |
| Film4-22 | -SaddleNight | D passed 43 checks and all 18 bands with `Tools/SaddleGap/night_metric.py Saved/Land05/Woodland/Surface.bin RUN_DIR OUTPUT.csv --poses 6`. |
| Check4-12 | -MapCDrive -MapCRoute=7 -MapCShots -WoodPass | D passed 26,920 checks. Matched the accepted WCforward capture over all 1,431 frames, 15 page events on each ride. |
| Check4-12 | -MapCDrive -MapCRoute=7 -MapCReal | DClean7 and DOnly7 passed 41,670 and 40,732 checks respectively. `Tools/MapC/ride_trace.py Saved/Land05/Woodland CONTROL_DIR CANDIDATE_DIR --require-quality` passed. |

Motion comparison used the archived C sequence. The byte-based graphics check in woodland_views.py rejected the difference in JSON formatting between shells. Independently parsed both files and checked equality of all 22 settings, then ran the same motion function and exact array comparison. All logged stations, directions, speeds, times and poses match. The first captured mirror was two render frames old in C and one in D. Both refreshed on every subsequent sample. `Saved/Land06/Dogwood.mp4` stacks the top 648 rows of C above D, 20 Hz, 71.55 seconds, silent. Full decode passed. I saw no broad foliage or shadow jumps in sampled frames around the 496 m release and 435 m return load. This cannot rule out brief artifacts at native refresh.

Daylight at the bend shows smaller, separated leaves and more visible wood in the upright clump. The return difference is subtler. Some broad repeated sprays remain in surrounding shrubs and canopy. At 404 m the bright ground proxy was 15.50% / 15.55% through the woods and 87.71% / 87.74% on the lawn. The hay opening, gates and oak remain legible. Crops in `Saved/Land06` show Bend, Drive and Return in daylight and golden hour.

## Frame cost and recommendation

RTX 3070, DX12, 1080p, personal settings at fixed noon. An initial D lap overlapped video encoding and had 50 frames over 16.67 ms. Excluded it and ran two fresh, serial laps without capture or encoding. The section spans TR-07 stations 310 m through the turnaround and back to 310 m. Times in ms.

| Run | Median | p95 | p99 | Max | Over 16.67 / samples | GPU median |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| C route 7 | 9.29 | 12.45 | 14.05 | 48.10 | 23 / 20,832 | 7.86 |
| D route 7 | 9.56 | 12.57 | 13.96 | 41.42 | 22 / 20,363 | 8.37 |
| C section | 9.31 | 12.16 | 13.92 | 48.10 | 8 / 6,849 | 7.90 |
| D section | 9.99 | 12.72 | 14.01 | 36.43 | 12 / 6,470 | 8.65 |

Peak process memory was 3,455.8 / 3,451.1 MiB. No VSM overflow, dropped simulation steps, lost or unreachable contacts. 94,582 tire patch checks across the two runs, maximum mesh error 0.0000051 mm. Both shortcuts opened and exited normally. The isolated profile matched all 57 copied files at setup. Both loaded Golden Hour, TAA 100%, 30 Hz mirrors, MT-07 Audio V2 with 20 loops and environmental audio. Only D logged all four replacement counts.

I prefer D for the nearest verge, especially at the bend. The section median and GPU times are higher in this pair. Keep the trial local pending Tyler's controller ride. A single run per variant cannot establish exact asset cost. Other hardware, the full project suite, packaged builds and physical controls were not tested.
