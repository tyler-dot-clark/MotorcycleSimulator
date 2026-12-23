# Boathouse Lane land and vegetation

Local Map C experiment from C1 at 03d53b3. Tyler reviews the ride. Read [the direction](WORLD_DIRECTION.md) and [the access contract](BOATHOUSE_ACCESS.md) first.

The rider needs to see a way home before committing to either private track. The oak break and open turnaround give that decision a landmark. The older west home keeps a belt of mature trees, while the east infill has a smaller group of young trees. The barn shares a working entrance with the hay ground. The history of successive clearings is a design hypothesis for this pilot. No hedge, gap or private service right is inferred from a property line.

## What feeds this view

- C1 uses the Groundwork placement and stand data through [woods.py](../Tools/SaddleGap/woods.py) and [region.py](../Tools/MapC/region.py). Its vegetation file supplies foreground plants, distant crown proxies and stem obstacles. C1 has no rendered crop layout from the reference plots or separate old fence, gate, field color or atlas layer to erase. The origin of the rejected image remains uncertain. Re-creating the original field candidates would require the upstream Groundwork field layout and edge generator.
- [landscape.py](../Tools/MapC/landscape.py) takes one fresh independent copy of the accepted C1 vegetation. It removes old placements across entire retired geometries and a 6 m edge and 5 m gap halo. It reserves buildings, drives, service tracks, gates, stops, junction and public turn space before planting. A low interrupted verge and separately seeded groups replace uniform perimeter planting. Existing near-lane distances are updated within 45 m, including shrinking promoted distant crown proxies. This does not recover individual trunks previously thinned upstream.
- The canoe carry reserves a 4 m wide strip for 155 m west of the apron. It clears 49 source placements including margins and crosses drainage 11 near east −6976.60 m, north −7425 m. Preserve the crossing and bank access when revising it. The reservation confers no public road connection.
- Ground cover comes from current use patches plus the carry. Crop rows are clipped to BEND and POINT with working headlands. Nothing in the overlay writes back into the stand raster, the county map or the shipping ride. A new county map or distant atlas must consume the reviewed replacement layer before expansion.

| Retired reference | Full area m² | Edge length m | Old gap | Outside new parcels m² |
|---|---:|---:|---|---:|
| F1079 | 33,865.25 | 0 | none | 4,936.05 |
| F1085 | 12,674.96 | 231.15 | retired | 0 |
| F1097 | 154,234.29 | 822.51 | retired | 0 |

All 18 source placements in the retired mask were removed in each bake. Old openings have no access authority. Only the reviewed entrances and measured links can establish travel.

## Repeat locally

Use the project's QGIS Python environment with NumPy, SciPy, Shapely 2, Pillow and GDAL. From the repository root, supply a new output directory. Omit both optional variant arguments to run the independent vegetation and pattern checks before the full mesh exports exist.

~~~text
python -B Tools/MapC/test_landscape.py Saved/Land01/Flint-County-Codex Saved/SaddleGap01/C1 Saved/Land01/Landscape/Paired --variant Saved/Land01/P3 --variant Saved/Land01/R3
~~~

The private output contains Evidence.json, per-layout LandAudit.json and Boathouse.png. The matched plan uses the same source relief, C1 centerlines, overlay paths and actual exported crown records. Read it as a plan, with 1,560 m across each full view and 390 m across each inset. It does not show contact grades, playback or the in-game map.

| Verified offline | C1 | Proposal P3 | Moved tie R3 |
|---|---:|---:|---:|
| Vegetation records | 22,846 | 24,100 | 24,107 |
| Trees | 8,793 | 8,835 | 8,837 |
| Cover vertices checked | — | 256,472 | 256,318 |
| Crop ridges | — | 229 | 229 |

Both placement outputs matched independent regeneration and reversed source feature ordering. Inserted obstacles on every access link and the carry were detected. The crop files had identical bytes across the move. All 9,538 crop vertices and connecting segments per layout remained inside the intended patch and outside the working lanes and turning reserves. Crop clearances differ from tree reserves. Low crops can approach a gate within the 12 m tree exclusion while preserving at least 4.5 m either side of the track center.

The revision changed 937 old placement records to 944 new ones, including changed range values and regenerated verge samples. All differences were confined to east −6151.20 to −6038.30 m and north −7034.90 to −6609.94 m. Protected record hashes matched across the move for the river belt (837), workshop vicinity (19), west shelter (102) and grove (175).

## Pattern review

The synthetic 12-field grid and its perturbed counterpart both warned at all 12 centers despite declared access. Comparable size and orientation, high rectangular fill and proximity trigger review. Evidence includes dimensions, axis modulo 90°, nearest-spacing variation (0 and 0.0613), repeated hedge treatment, unknown history and any missing exits. Two adjacent rectangles and subordinate orchard rows within one managed unit passed. An outside orchard row failed. Of 1,526 reference distances, 397 exceed 500 m and 137 exceed 1 km. Distance alone proves no connection.

The three pilot agricultural units fall below the six-unit warning floor. In the plan they differ in area (16.075, 4.814 and 0.540 ha), follow distinct shapes and leave the river belt and wooded break readable. An empty warning list cannot approve a landscape. Before another district, repeat the wider review with adjacent holdings and check both the approach and return from helmet height. The current checks cover placement and terrain data only. Equipment swept paths, seasonal access and artistic approval need separate review.
