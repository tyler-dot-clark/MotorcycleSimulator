# Map C regional surface

Tyler reviews this local experiment. Use the QGIS Python runtime with NumPy, SciPy, GDAL and Shapely 2.1 or later, from the repository root. Supply a verified Groundwork directory containing the trusted Build/county.py reader. Use fresh, separate output directories outside source. Generated data, screenshots and profiles stay local.

~~~powershell
$qgis = (Get-Command python-qgis-ltr.bat).Source  # Or supply the installed QGIS batch file
$data = (Resolve-Path 'Saved/SaddleGap01/Flint County').Path
& $qgis -B Tools/MapC/region.py $data Tools/MapC/motorworks.json Saved/C1Bake
& $qgis -B Tools/MapC/check_region.py $data Saved/C1Bake
& $qgis -B Tools/MapC/region.py $data Tools/MapC/sawmill.json Saved/C1Sawmill
& $qgis -B Tools/MapC/check_region.py $data Saved/C1Sawmill
~~~

The county-wide topology audit lives in network.py. The geometry command reads the original graded lines, parts, global indices, verge loops, apron, terrain and forest records directly. Neither the topology audit output nor an itinerary is needed to drive the region. To check repeatability, bake in a second directory and compare the two Surface.json files. Each includes SHA-256 hashes of all runtime payloads.

## Region selection

Choose a connected set of complete road IDs in the JSON. All incident junction patches and outgoing mouths are included automatically. A segment joining two selected nodes stays complete, even when another segment shares both endpoints. The tie breaker for patches with identical road sets is source position. Where only one endpoint is selected, the road extends to the nearest full section at stubs_m. A closure transform points outward about nine metres before its end. Extend the selection through short roads. Horizon is a terrain margin in metres. Spawn uses the distance before the source end of a segment and expects a descending launch.

Ordinary lane and junction faces have the original Groundwork vertices, winding adjusted for the north-to-south conversion. The importer carries shared vertices owned by other parts. It welds the entire connected edge, including the interior block, to adaptive terrain posts at 1, 5, 10, 20 and 40 m. A local constrained triangulation repairs acute corners as needed. Grid and native ground elevations stay in source coordinates until export. Joined geometry can then be indexed into every overlapping runtime cell. Never trim it to the set of centerline cells.

An optional gravel turning pad requires a degree-one node. It extends the driveway grade beyond the original shoulder, with gentle drainage and a smooth blend to the surrounding terrain 2 to 12 m past the pad. Only apron and terrain can be regraded. C1 uses 13 m radii and excludes trees and clumps within 30 m of the centers. Retain the original top, P–L material and shoulder lip through the turning area. The parkable extension has no lane identity for recovery. A single optional river_id extracts a contiguous wet-channel reach for the visual pass.

## MapC01 contract

- Surface.bin and Address.bin carry the Saddle format. Coordinates are metres east, south and up. All samples use globally increasing station numbers, with a 10 m gap separating road intervals. Never interpolate across a gap. The address contains float64 station and signed right offset for each vertex. On patches a vertex may belong to another approach. Resolve the road using the last valid lane.
- FaceInfo.bin contains one little-endian uint32 quartet per triangle. The fields are road number, patch number, material and role. Zero means absent or plain ground. Material codes 1–5 indicate asphalt, gravel, dirt, chip seal and curb. Roles 1–6 indicate lane, shoulder, apron, bank, junction and turning pad. Only a true lane can be a candidate for recovery. In the base mesh a junction shares lane kind, and a pad shares shoulder kind.
- Roads.txt lists road number, first sample index, sample count, global begin and end, retained length, half width and full name. Ends.txt carries the road number, original from/to nodes and included from/to patches. For clipped arms the external node ID remains a label. Its retained position is the last supported section. Route.txt identifies the MapC01 format and spawn road. Limits.txt contains the station bounds and launch anchors.
- Pads.txt lists road number, XYZ, outward unit XY direction and radius. Closures.txt lists XYZ, outward XY direction and width. Junctions.txt lists patch number and XYZ. River.txt lists XYZ and wet half width. Woods.bin uses the existing Saddle placement format. The two test selections have no scheduled rails or walls in the included sections.

## Offline evidence and limits

Both selections produced matching manifests on independent bakes with QGIS 3.44.16. Each formed a connected surface with two boundary rings before stitching. The verifier reconstructs original top-face identities using XYZ, checks material and lip correspondence, winding, coverage, station intervals, open edges and shared contact heights, and probes center and offset wheel paths.

| Selection | Exact source tops | Verified lip posts | Center probes | Max center error | Offset probes | Welded edges | Total triangles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Motor Works | 14,066 | 6,891 | 3,407 | 0.309 mm | 6,726 | 6,924 | 401,596 |
| Sawmill | 5,896 | 2,687 | 1,332 | 1.716 mm | 2,624 | 2,720 | 151,632 |

C1 retains FC-0019–0022 and FC-0061–0064, arms of FC-0018, FC-0065 and FC-0068, and J022–J026. Travel reaches 18_05 as well as 19_05 and 19_06. Each turning pad supported 361 probes around an 18.2 m diameter circle, with 0.415 m total rise by the workshop and 0.386 m at Canoe Approach. This establishes ground coverage only. Test actual steering, braking, sightlines, recovery and loading separately.

Sawmill retains FC-0147 and FC-0148 separately plus J036 and J093. It is an offline geometry test only. Before opening it for riding, inspect steep off-lane triangles near east 6134, south 2152 m and grade the shoulder transition as needed. The present importer rejects bridge openings and uncapped county exits. It does not construct bridge decks, special culvert structures or scheduled rails. Mixed-material junctions use the nearest approach at each triangle center and need separate review before extending beyond these all-asphalt examples. Compare support at both deck edges and the exposed channel before expanding to the creek circuit.
