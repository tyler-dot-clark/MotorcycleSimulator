# Map C network index

Tyler reviews this local C1 experiment. The index tests Groundwork independently of the regional bake. Only the test command reads the First-Loop tables. Neither circuit nor test CSV is needed to discover connections.

## Reproduce

Use Python 3.11+ with NumPy and GDAL, as in the QGIS Python environment. From the project root in PowerShell, point the two source variables at the extracted folders.

```powershell
$world = 'Saved/SaddleGap01/Flint County'
$cases = 'Saved/SaddleGap01/Overnight01/Brief/First-Loop'
python -B Tools/MapC/network.py $world Saved/C1Index
python -B Tools/MapC/test_network.py Saved/C1Index/network.json $cases
```

The importer verifies the source manifest and rejects detached endpoints, unmatched patches, invalid triangles, inconsistent winding, nonmanifold edges, incorrect seams, invalid perimeter loops and inconsistent crossing records. The test suite pins the reviewed manifest. For a revised source regenerate independent expectations before changing that pin.

## Format and evidence

`network.json` v1 stores absolute east, north and up in metres. Two local builds on QGIS 3.44 produced identical 262,090-byte files (SHA-256 `4eac4535daf7d2ab151a3cd0fe9b850f594bd8a213a028d0d11da7f3d69ee9bb`). The output stays under Saved. The following checks passed offline.

* All 849 source digests matched. `roads` contains 202 IDs covering 247,810.914 m across 248,109 centerline samples. There are 162 asphalt, 29 gravel, nine chip seal and two dirt segments. Shoulder classification is independent.
* `nodes` links 163 endpoint IDs to incidence and open ends or shared patches. All are reachable from N025 and can return. The two Old Stokes Bridge Road ends remain closed. `legs` uses F and R following and opposing station order. All 400 directions, four one-way roads and six parallel road pairs were preserved.
* `parts` holds global triangle ranges, materials, bounds from all referenced vertices and conservative cells for each road and the 118 shared patches. All 1,005,697 road-top triangles face up. All 359 expected road-to-patch contacts share two oppositely traversed edges apiece, with no unexpected part pairs. The 498,287 exposed edges match 41 verge loops.
* `roads[id].visits` stores ordered cell, first sample and last sample inclusive. All 500 visits matched, covering 217 unique cells. `grid` maps 576 cells to candidate parts by triangle bounds. It includes 218 occupied cells. Keep the chord between samples across a cell change, and compute additional margins for aprons, scenery and collision separately. FC-0062 illustrates why centerline cells alone are insufficient. Its pavement extends 2.506 m into 18_05 while its centerline stays in 19_05 and 19_06.
* `crossings` holds 10 bridges and 25 culverts. IDs in each road follow increasing station. The independent tables matched all 747 candidate movements, including 134 surface changes, and all 89 itinerary legs in eight rides. Canoe Landing totals 2,565.458 m and Canoe Approach totals 3,290.494 m.

Graph and mesh checks precede clipping, terrain stitching, tire contact and rider testing. Physical turning room, portal clearance and streaming stability require separate tests. The C1 boundary cases on Landing Road and Boathouse Lane cross east −6,000 m at FC-0020 station 133.591 m and FC-0062 station 246.423 m, interpolated along their source chords.
