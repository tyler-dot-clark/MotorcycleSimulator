# Old Mill Creek • separate R2 bridge proof

**Offline geometry only.** Tyler reviews this local experiment. The short Bellflower ride is independent. Neither span enters a game region, and the normal importer still rejects both openings. No saved ride, road profile, county tile, route overlay or public navigation changed.

## What the rider should notice

The proposed ride heads toward church over an older, narrow crossing with gravel margins. An open post rail keeps the side view. Coming home on the highway, wider pavement runs between continuous parapets. These choices follow **Give every road a reason to exist** in the Design philosophy and **Draw the county in the order people needed it** in the World Bible. Keep both generations legible from the saddle. Preserve the creek, the workshop and the separate river landing. The source setting calls for a repaired slab and stained stone at W14. The proof models the opening, seats and protection. Finishes, views through the trees and visibility of the steeple require art and rider review.

## Reproduce locally

Run these commands in the repository with QGIS Python 3.44.16 and the private source folders. The first two commands use the existing regression unchanged. The output folder is disposable and ignored.

```powershell
$world = 'Saved/SaddleGap01/Flint County'
$r2 = 'Saved/Land02/Flint-County-Working-Land-R2'
$proof = 'Saved/Land02/Bridge'
python-qgis-ltr.bat -B Tools/MapC/network.py $world "$proof/Network"
python-qgis-ltr.bat -B Tools/MapC/test_network.py "$proof/Network/network.json" 'Saved/SaddleGap01/Overnight01/Brief/First-Loop'
python-qgis-ltr.bat -B Tools/MapC/bridges.py $world $r2 $proof
python-qgis-ltr.bat -B Tools/MapC/test_bridges.py $world $r2 $proof
```

## Evidence

The [bake](../Tools/MapC/bridges.py) checks both R2 records against the original crossing schedule and 3D footprints. It produces W14.npz first, then W04.npz, in east, north, absolute metres. Both outputs reproduced byte for byte on a second bake. No coordinate flip or centimetre conversion has been applied.

| Measurement | W14 · Old Landing Road | W04 · Highway 155 |
|---|---:|---:|
| Source and direction on proposed ride | FC-0069 forward | FC-0005 reverse |
| Span stations in source direction | 867–890 m | 2487–2517 m |
| Local proof extent by Map C cell | 21_05 | 21_07 |
| Width including protection | 8.76 m | 11.06 m |
| Crown elevation at crossing | 193.90033 m | 197.57933 m |
| Largest difference from rounded joint and crossing heights | 0.026 mm | 0.040 mm |
| Original lane triangles with approaches | 212 | 240 |
| Minimum soffit to water separation | 2.047 m | 2.013 m |
| Minimum soffit to bank or bed separation | 0.262 m | 0.238 m |
| Wheel contacts checked | 12,496 | 14,736 |
| Maximum vertical change over a 50 mm station step | 1.155 mm | 1.262 mm |
| Eligible recovery poses at both ends | 20/20 | 20/20 |

The source pavement already spans both openings. The skipped verge ranges differ by side and the padded interior lip heights lose their crossfall. Preserve the source lane triangles across the joints, retain each lip's plan location and interpolate the drop between healthy sections. A continuous lane and shoulder mesh carries the wheels. A separate 0.76 m underside envelope follows the lower edge heights. The channel follows the actual downstream profile, retaining the wet edge, 0.65 m floor depth and both banks. At the outer bank it ties to the corrected county ground with a local cut for slab and seats. Both seats straddle the bank surface. No fill crosses the wet section.

The [checks](../Tools/MapC/test_bridges.py) compare original triangle bytes, paired edges, traction tags, endpoint levels, protection footprints and minimum vertical separations at projected triangle intersections. Two wheel probes 1.40 m apart traverse center, lane, margin and oblique paths each way. Recovery probes use local road height and test both headings 2 m and 0.1 m to either side of each joint and directly on it. The same crossing XY resolves to road, bed or no support depending on probe height. Water is non-solid. A submerged anchor cannot recover through the deck. Both importer exclusions held. Removing a shoulder triangle, lowering the soffit 0.35 m or truncating a barrier failed the respective checks for both bridges.

## First Saturday

The network rebuild matched SHA-256 `4eac4535daf7d2ab151a3cd0fe9b850f594bd8a213a028d0d11da7f3d69ee9bb`. Existing checks passed for 359 contacts, 747 directed movements and eight rides including the original **16,736.591 m** First Saturday.

The separate Hymnal itinerary measures **19,655.300 m** on drawn lines. All 27 directed transitions were screened. Twenty-two match the rebuilt network and corresponding junction patches. FC-0063 at N068 and FC-0019 at N025 match the existing 13 m pads. Substituting N069 failed. The other three use Bellflower vertex 280 in each direction and the proposed wood-edge turn. The workshop entry is 22 m short of N025. Actual turns and driven distance require runtime measurement.

**Open gate for a future creek build.** Before enabling the longer ride, stitch the bank wings, seat and fascia ends to the regional terrain and apron, implement height-aware contact and collision in Unreal, and reproduce the probes on cooked geometry. Check side impacts, actual recovery, channel continuity, visibility, headlights and frame timing on both approaches. Drive every turn with the manual bike, including the landing and the return home, without teleporting. The offline anchors and wheel probes do not test pawn recovery, suspension, handling, flood clearance or structural safety.
