# Vegetation 06 · local comparison

Tyler reviews this Phase 4.2 experiment. It applies only to the developed Map C buildout. The design decision is to keep recognizable routes in both directions, including the mirrors. The place constraint keeps farm gates, working yards and canoe access open, with more hardwoods on lower ground. The roadmap limits this to existing roots, roads and destinations. No new district, phase change or production adoption.

## Choose the ride

Use the private V05 free-ride profile, world data and existing Roadside 01 / Vegetation 04 setup in Development Editor game mode. A retains `-Vegetation04 -TreeStreakFix -Vegetation05`. B adds only `-Vegetation06`. Exit before changing rides. Omit the last flag to roll back. The two shortcuts under the local `Saved/Vegetation06/Ride` create separate writable copies of the same seed on each launch. Neither the shortcuts nor the assets are part of a source checkout.

- A uses the V05 selections, streaming and corrected retained crowns. It does not request the new private packages.
- B starts with the same tree records. `RoadsideTrees.inl` keeps existing pilot selections, open shade trees and selected natural red oaks. The remaining broad repeats, stretched columns and artificial pines go through `FVergePilot::Expand` in `VegetationTrees.inl` before any legacy core or distant tip is submitted. Root position, stand, clearance, elevation and a continuous spatial pattern determine species mix and fit. No pilot window gates the expansion. Ownership of obstacles and surface contact stays with the existing ride.
- The four English oak and four Baltic pine variants have optional four-level meshes. Their fitting dimensions come from the original meshes. A missing reduction uses original detail. B keeps the masked canopy resident and uses the existing distant bark support outside the detailed trunk band (155 m nominal versus 620 m in A, with page margins). This changes presentation only. Grass, mirror, lighting, shadow and display settings stay fixed.
- Tyler cleared passing study trees for B. The unidentified broadleaf (#73) and reduced pine (#74) are sparse setback forms only. The main tree choices and these accents require valid trunk, crown and material inputs. An unavailable tree choice logs a fallback and lets the existing tree render at that root. A missing optional color override uses the base leaf material. These are local soft lookups under `/Game/Study` and `/Game/Study06`. Keep license records and all private content with the owner. No species equivalence or redistribution clearance is implied.
- `WoodsBudget06.inl` bounds ordinary forest-floor changes to 1,024 instance edits and three group submissions per update. It considers new work every 8 m, adds 16 m of lead and retains 49 m behind each band. It rebuilds pending work from actual live IDs on reversals. Initial placement and jumps over 40 m settle immediately. V05's detail queue remains separate.

## Reproduce the checks

Use fresh matching test profiles, the same binary and seed, one Unreal process at a time. Keep the manual ride separate from automation. For the existing Map C pilot test harness, add these switches to the respective A/B profiles.

| Purpose | Additional switches |
| --- | --- |
| Occupied cells and first-cell return | `-SaddleViews -TreeLedger -TreeSweep` |
| Crossing, reversal, cancellation and travel audit | `-SaddleCheck -MapCCheck -WoodsAudit` on B |
| Connected round trip | `-SaddleCheck -MapCDrive -MapCRoute=4 -MapCReal` |
| Settle a local 82 m segment before timing | `-SaddleCheck -MapCDrive -MapCRoute=11 -VergeRoad=22 -VergeFrom=70 -VergeSettle -MapCReal` |
| Farm Lane crossing | Substitute `-VergeRoad=202 -VergeFrom=143`. Add `-AfterDarkHour=6.5` for dawn. |
| Continuous motion | Replace `-MapCReal` on route 4 with `-MapCShots -RiverPass -FarmClip`. |
| Helmet views | `-SaddleViews -FarmViews`, then separate passes with `-FarmBranches`, `-RoadsideViews` or `-StandViews`. The latter reads up to 14 rows of east, south and yaw in meters and degrees from the test profile's `Saved/Automation/StandViews.txt`. |

Freeze A before reviewing B. Count a replacement only for a preclassified target with a different approved source, a live registered crown and a paired streamed instance. `TreeLedger06.inl` keys roots by centimeter position, verifies uniqueness, checks component counts and resolves active instance IDs back to transforms after remove-swaps. A coordinate change would need an explicit new baseline. Compare the completed `Roots.csv` exports after the return check, including the frozen source and variant of every retained tree. Group by 64 m owner cell and closest road within 150 m. Keep overlapping sightlines separate from unique counts. A binding or a cell visit alone does not establish a good visual result.

The accelerated FarmClip test batches three or twenty simulation frames per render. Its intermediate positions must advance forest residency, or a visually slow ride can outrun the queues. Check `pending` and `late` alongside the motion files. Never use this accelerated test for frame pacing. For real-time evidence use `-MapCReal` without capture switches.

Local artifacts belong in `Saved/Vegetation06`. Consult the private handoff for measured performance, attribution, capture paths, study decisions and any missed goals. Check recognizable approaches and mirror transitions with a controller before deciding on adoption.
