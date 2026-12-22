# Fire Tower M4 · West Overlook spur

**Alignment review · WO-01 · gravel_local · QT-WO**
The saved horizontal alignment passes the offline checks. Keep the line and review the **14 m turnaround**. The widening and cap require about 784 m³ of fill, 29% of all fill. Retaining that width gives space to turn around on a nearly level surface. A smaller pad would need another turning check. No alternate line was created. This proposal ends at the review gate before M5.

## Rebuild and review

From the repository root on the study machine, run this command with the saved kit.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\BuildFireTowerM4.ps1 -Line ".\Saved\FireTowerM4\Input-20261221-235254\Fire-Tower-M4\Data\Gravel.gpkg"
```

Open the printed **Review.html** directly in a browser. It embeds the terrain, profile, cross sections and map. No server or QGIS window is required. The local handoff is `Saved/FireTowerM4/build-20261222-001516-075-844/Review.html`. Keep the other files beside it for the download links.

1. Switch between **Existing** and **Proposal**. Red dashes mark the saved line on the existing hillside. Select **Turnoff** for the 16 m junction envelope.
2. Select **Tight bend**. The shaded strip is the steepest original 30 m. Drag the elevation or grade chart, use the slider, or click near the road. The section runs from left to right facing away from QT. Scroll to zoom, drag to pan and use the target button to reset.
3. In **Cut & fill**, select **Worst cut**, **Tile crossing 1** and **Worst fill**. The last is a radial slice through the greatest embankment beyond the endpoint. Select **Turnaround** for the full section across the pad.
4. Select **QT in view**, then **Turnoff in view** to trace the two return views. **Roadside** shows civil features. Expand the table below the map to see their station ranges and selection reasons.

### Using another saved line

Work on a copy. Keep the county grid, one 2D LineString in `spur`, one immutable LineStringZ in `locked_qt` and the `stream` layer. Start at QT, draw outward, set a distinct road ID, parent ID, junction ID, name and preset, commit the GIS edits and close the file. Change `-Line` to that saved copy. The reader ignores static labels and guide artwork. Use the same package schema and different terrain header for another covered area. The current adapter is specific to the four approved Fire Tower cells. A new district needs its own verified parent surface, protected assets and coordinate adapter.

| Option | Behavior |
| --- | --- |
| `-Terrain` | Defaults to Terrain.json beside the line. It describes a north-up, cell-centred little-endian float32 grid. Supply complete ground through the grading footprint and preview context. |
| `-Preset` | Defaults to [gravel_local.json](../Tools/FireTowerM4/gravel_local.json). Copy and edit the schema 1 controls. The saved classification must match. M4 implements a gravel spur with one parent and one dead end. |
| `-Master` | Select the folder with the accepted QT.route, four cells and manifest. By default the wrapper selects a matching M2 A directory by manifest hash. |
| `-Output` | Optional fresh folder. Defaults to an ignored timestamped study in Saved/FireTowerM4. Existing destinations are refused. The builder publishes a directory only after every export succeeds. |
| `-QgisPython` | Override the detected local python-qgis batch file. Tested with the existing QGIS 3.44.16 environment, Python 3.12, GDAL/OGR, NumPy, SciPy, Shapely 2, Matplotlib and Pillow. No installations. |
| `-Verify` | Append to the command above for the original fixture suite. It also needs Elevation.tif. The fixture assertions and disposable edits in verify.py are intentionally specific to the supplied draft. |

## Profile and clearance

Station is **horizontal distance in metres from the turnoff**. QT station increases from The Fork. Negative grades descend toward the pad. Each row selects the maximum absolute rise/run over the stated length, retaining direction. The before and after windows move independently.

| Window | Pre-road grade | Pre-road stations | Proposed grade | Proposed stations |
| --- | ---: | ---: | ---: | ---: |
| 30 m | −13.203% | 219.977–249.977 | −9.000% | 220.977–250.977 |
| 100 m | −7.452% | 217.977–317.977 | −7.051% | 199.479–299.479 |
| Fixed 30 m at the bend | −13.203% | 220–250 | −9.000% | 220–250 |

The 220–250 m drop decreases from 3.96 to 2.70 m. Roughly **147 m³ cut and 82 m³ fill** across 640 m² bring that stretch into profile. Estimated minimum horizontal radius is **17.31 m at 245.98 m**, above the 15 m screen. The inside edge takes a shorter path. The largest longitudinal lane-edge magnitude reaches 10.57% even though the centre stays within 9%. Check this corner in both directions when rideable.

| Landmark or test | Result |
| --- | --- |
| Departure | QT 1317.851 m, E 3229.698, N −220.170, H 309.987 m. Approach angle 87.11°, initial longitudinal grade −0.125%. |
| Boundary | SW to NW at N 0, E 3206.576, station 513.229 m. 106.707 m remain. One uninterrupted surface and profile. |
| Endpoint | Station 619.936 m, E 3137, N 53, H 293.211 m. 131.84 m to QT centre, 124.84 m from the pad perimeter. |
| Pad | 13.993 m inscribed diameter, final 9 m centre grade limited to 2%. Peak triangle slope in pad check 2.06%. Widening begins 21 m before the end. The semicircle adds 7 m of running surface beyond the saved endpoint without extending the axis. |
| Protected QT | Outside the 16 m disk the grading limit stays 10.41 m from QT centre against a 5.35 m protected half-width. From the 6 m apron onward the minimum is 5.86 m. Excluding the local ±32 m of QT, the nearest remaining parent section is 21.65 m away. |
| Other assets | Clear of existing rail envelopes by 50.44 m, walls 100.64 m, protected openings 166.66 m, mapped stream centreline 320.03 m and tower envelope 943.34 m. These are plan distances to known features. |
| Earthworks | 13,938 m². Approximately 3,158 m³ cut, 2,729 m³ fill, 429 m³ surplus before losses. Beyond the apron alone, 3,157 m³ cut and 2,725 m³ fill. Peak side slope 52.98% against a 55% screen. |
| Greatest cut | 1.801 m at station 213.990, 4.25 m left, E 3044.747, N −166.570. |
| Greatest fill | 1.858 m at the turnaround, 10.37 m radially from its centre, E 3126.978, N 55.663. |

### How the builder works

- **Survey.** Read the actual saved geometry in local grid 100000. Validate dimensions, single attachment within 1 mm, orientation, duplicate points, length, simplicity, vertex turns, local chord radius, coverage and footprint. Preserve every horizontal vertex. Interpolate section directions between bisectors. The [parent adapter](../Tools/FireTowerM4/parent.py) converts mesh metres once using E = 2780.6248500271722 + X, N = −100.18731929617513 − Y and H = 259.11385546259595 + Z. It checks all reference hashes and uses actual triangle heights and material precedence at seams.
- **Vertical design.** Bilinear pre-road heights from the 2 m terrain feed a sparse constrained fit on equally spaced stations at most 0.5 m apart. Minimize elevation error and grade variation along the whole line, with a 10 m smoothing parameter. Enforce a 9% grade cap and 0.42 percentage point per metre change limit. Peak measured centre grade changes from 14.24% to 9.00% in magnitude, peak rate from 3.02 to 0.42. Sliding grades test knots at either end of the window on that sampled profile. The preview plots a local 4 m trend for readability.
- **Tie.** Hold the sampled asphalt prefix through 3.500 m. Carry the incoming slope into the fit, roll the parent's cross slope into crown over 9 m and allow a shoulder cutback inside the 6 m apron. Lock existing asphalt samples in the apron and protect asphalt pixels in the raster. The separate apron mesh is an overlay for review. The approved triangles, shoulder, physical contacts and runtime files remain untouched.
- **Cross section.** Use 5.2 m of gravel crowned at 3%, then 0.75 m shoulders each falling 5%. Fade the crown into the pad. Vary ditch depth with upslope relief and blend 6–10 m beyond the shoulder using smooth weights. Land the outer edge on the accepted mountain. Triangulate shared sections and the rounded cap. Clip signed height differences within each triangle for approximate volumes against **existing** triangulated ground. Local windows assign triangle volumes by centroid. Flag cut or fill deeper than 2.5 m.

### Roadside decisions and sightlines

The 1.65 m cut screen selects a left wall at 204–219 m. The 2 m drop from shoulder to natural toe selects right rail at 162–180 m and left rail at 249.5–284.5 m. Peak drops are 2.30 and 2.64 m respectively. The preset contains a disabled right rail example at 233–258 m. An enabled override supersedes overlapping runs of its type and side. The enabled arrival opening reserves a left clearing over the last 18 m with a 24 m reach from the axis. No vegetation was removed.

Allow a 1.8 m drainage strip, up to 0.27 m additional depression, fading to simple shedding on fill. Left interception runs at 28–234 and 586–603 m, right at 222–601 m. The smoothed ditch bottom and a 0.5% fall screen suggest cross-drain checks at 160.5, 359.0 and 602.9 m, with same-side runouts at 234 and 600.9 m. The outlet lines show potential fall. Cover, water capacity, erosion, receiving grade and pipe sizes remain open. Wall, rail, clearing and runoff features are proposals.

A returning rider first has a potential view to QT station 1295 at **49 m of travel** (spur 570.936 m, range 294.91 m), then the turnoff after **67 m** (552.936 m). From the apron, both QT approaches at ±55 m clear the terrain check. The return screen uses a 1.45 m eye, 0.15 m road target, ±45° field, 400 m search, 1 m rider and 5 m QT intervals. Rays sample at most every 0.5 m. Existing structure footprints conservatively block sight regardless of height. Approach targets are 1 m high. Foliage, new barrier heights, runtime objects and camera motion may move the first visible point.

## Files and handoff

- `study.gpkg` carries nine local layers covering the 3D axis, classified polygons, section lines, roadside candidates, markers, junction envelope, two sightlines, protected assets and locked QT. Use it in GIS. The two GeoJSON exports retain local metres and need the same local grid assigned explicitly.
- `terrain.tif` contains original ground, current mountain, proposal and signed change (positive fill). The 0.5 m review pixels interpolate the inputs. `surface.obj` is the grouped study mesh in E/N/H metres. `sections.csv` holds the regular fit samples. The final mesh and axis also include saved knots, the exact grid crossing and apron break.
- `manifest.json` identifies inputs and hashes every deliverable. `report.json` records the preset, landmarks, parent checks, extrema, volumes, sightlines, candidates and outstanding issues. The HTML preview works offline.

**M5 gate.** Approval of the departure, pad and alignment is pending. Later runtime work must join a shared apron mesh, verify watertight edges and collider ownership, check two-way tire and recovery behavior, barrier ends, vegetation, sightlines and turning clearance. M4 supplies no live collision or grip changes.

Keep road identity, material, surface role and the explicit boolean recovery flag distinct. Only a registered riding lane with an approved material and positive flag passes the offline predicate. Existing QT gravel shoulders and new gravel shoulders, the mixed apron, drainage, terrain and end cap fail. The approach to the cap remains lane geometry. For M5, propagate those fields through the mesh and contact records. Replace asphalt-only spawn in `FireTowerContact.inl` and kind-1 recovery in `FireTowerStreamPolicy.inl` with one eligibility check plus valid loaded ownership, clearance and supported tires. Retain the current QT behavior for older data. Keep traction selection separate from eligibility. Verify rejection on both shoulders even with an erroneous positive flag.

**Future district streaming test.** M3 initializes all four cells at startup. Once a larger district can start with untouched distant cells, log zero initial detailed resources for the target, approach at speed and measure first load, collision readiness, frame times and peak memory. Repeat the same out-and-back ten times. Require continuous support, no stale contacts, released detail and a measured plateau in live allocations and resident memory after warm-up. Compare against the accepted M3 frame budget on the same machine. This test depends on district streaming and remains separate from M4. Incremental replacement belongs to M6.

See the [development log](DEVELOPMENT_LOG.md) for the offline audit, revisions and limits.
