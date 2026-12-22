# M5 · Ride to West Overlook and back

[First ride without directions](FIRE_TOWER_M5_RIDE.md) · [M3 control](FIRE_TOWER_M3.md) · [M4 design](FIRE_TOWER_M4.md) · [Development log](DEVELOPMENT_LOG.md)

## Directions if needed

Climb from The Fork. At about 1.32 km (0.82 mi) look left on the outside of the sweeping right bend for a break in the white line and a light aggregate surface. On the way down it is on the right. The gravel road runs about 620 m. At the end, make a slow turn within the bulb. Rejoin left for Fire Tower or right for The Fork.

## Scope and data

Local Win64 Development Editor experiment on M4 revision `ceb44a9`. C still uses the M3 streamed control. D selects `-FireTowerRide -FireTowerBlend -FireTowerM5="<data>"` in a separate user directory. It uses the manual MT-07 and the existing controls and audio. Nothing was added to the map UI. No change to motorcycle tuning, sprint, package or private playtest.

- The builder reads the reviewed M4 manifest, preset, data, audit and master. The reference remains read-only. The approved study is `Saved/FireTowerM4/build-20261222-001516-075-844`. M5 keeps the QT.route bytes, the saved WO horizontal line and grade, the 16 m tie envelope and 6 m apron. No new QGIS edits.
- The connected mesh replaces affected bank and shoulder faces, retaining through pavement. The branch is joined before cutting the cells. The apron resolves to asphalt or gravel at each patch. The road and wheel surfaces, rendering and cooked collision share the resulting triangles. The broken white edge line is a material change only. The deck transitions to scanned gravel, graded shoulders and ditches, with tapered protection and a trimmed opening at the view.
- `QTCELL05` extends the per-face data with road, role and recovery permission. `M5.index` pins sizes and digests of NW, NE, SW, SE, QT.route, WO.route, plant.bin and works.bin. The approved index SHA-1 is `EB87BEB9FB1D7DBA626C888D55156A656C710804`. Missing or different cells fail closed. The M3 control still uses QTCELL02.
- QT-WO registers at QT 1317.851234 m without splitting or renumbering QT. WO-01 grows outward to WO-END at 619.935886 m. The mesh gives road identity, station, offset and local normal. Heading and that road's tangent give the sign. Under each tire asphalt gives 1.00 and gravel 0.66 before existing tuning. Gravel material alone does not identify a lane. The four-cell planner still uses world distance.
- Recovery requires the appropriate registered lane, role, material, permission, active generation and heading. It checks wheel support, cooked surface agreement and space for the bike. The WO offset is a quarter of the 5.20 m riding width. QT keeps 1.75 m. Neither shoulder, ditch, bank, mixed apron nor rounded cap grants spawn permission. The turning area refers the rider to a lane 24 m back from the end facing out. A pending pose is retained while cells reload, then checked anew before placement.
- The M4 wall on the left measures 17.21 m. The two rail runs are 39.62 m left and 20.13 m right. The same construction pass builds their blocking bodies. The forest pass logged 305 trims, 170 trees and 3,511 verge additions. The drainage shapes follow the proposal. Runoff, outlet sizing, geotechnical stability and barrier performance have no physical validation.

## Reproduce locally

Use Windows PowerShell from the project root with the original local M2 and M4 evidence in place. Close Unreal first. Choose fresh output names. The installed QGIS Python includes NumPy, Shapely, SciPy and GDAL.

```powershell
$python = 'C:\Program Files\QGIS 3.44.16\bin\python-qgis-ltr.bat'
$id = Get-Date -Format yyyyMMdd-HHmmss
$candidate = "Saved\FireTowerM5\Candidate-$id"
$data = "Saved\FireTowerM5\Data-$id"
& $python -B Tools/FireTowerM5/build.py --output $candidate
if ($LASTEXITCODE) { throw 'Build failed' }
& $python -B Tools/FireTowerM5/audit.py --candidate $candidate
if ($LASTEXITCODE) { throw 'Audit failed' }
& $python -B Tools/FireTowerM5/stage.py $candidate $data
if ($LASTEXITCODE) { throw 'Staging failed' }
powershell.exe -NoProfile -ExecutionPolicy Bypass -File Tools/VerifyFireTowerM5.ps1 -Stage All -Data $data
```

For one check use `-Stage Build`, `Regression`, `Drive`, `Cycle`, `Views`, `M3Up`, `M3Down`, `M5Up`, `M5Down`, `Control` or `Pace`. All runs the existing regression build and County60 and Pitch before the individual scenarios. The default data path is `Saved/FireTowerM5/Data02`. Use `Tools/SetupFireTowerM5.ps1 -DataDirectory $data` once only on a machine with a verified C ride and no D launchers. It checks all nine staged files and copies only selected private settings and audio to a fresh profile. It refuses to overwrite D.

`Tools/ReadFireTowerM5.ps1` reads the last personal D log or accepts `-LogPath`. The separate report shortcut adds `-Show`. Rows summarize sampled station ranges by tire, road, direction, tile, generation and base grip. Contacts are logged on changes or roughly every 10 m. A range does not certify continuous coverage. The Drive CSV separately records the wheel response, including effective grip.

## Measured evidence

Evidence under `Saved/FireTowerM5` is local. Tests used UE 5.9 Win64 Development Editor, DX12 offscreen at 1920 × 1080, no sound, no ray tracing, uncapped and with fresh isolated test profiles. These are automated tests on this machine.

| Check | Observation |
| --- | --- |
| Candidate02 vs independent rerun | Identical candidate bytes. 453,698 joined triangles, 227,146 welded nodes, zero interior open edges. |
| Through road | 9,505 probes, max height difference 1.43 × 10⁻¹⁴ m and max normal difference 1.90 × 10⁻¹². Stable ordering retained the original owner at tied edges. |
| Fit to design | 76,974 faces checked. Running surface difference ≤ 1.43 × 10⁻¹⁴ m. New join nodes adjust apron soil by up to 21.11 mm, apron gravel at the flare by 5.64 mm and outer bank by 11.27 mm. |
| Border | 15,613 path probes plus 1,001 cut probes. SW/NW at 513.229 m. Height difference ≤ 7.11 × 10⁻¹⁵ m and added pitch difference ≤ 2.91 × 10⁻¹³°. |
| Turns, bend and end | 4,804 turn probes. WO 220–250 m grade −8.999994%. Inside edge about 10.60% at fine resolution. Pad diameter 14 m including 7 m beyond the axis. 721 samples on the 13.98 m diameter ring spanned 0.280 m vertically. |
| Unreal survey | 2,928 cooked traces, max discrepancy 0.000099 mm, 42 split wheel pairs. Peak sampled pitch change 0.005761° per cm across the boundary. Inside edge 10.58423% at 10 cm. Six off-lane cases rejected even with the permission bit set. |
| Live bike | Five measured-bar courses, six movements, 100,050 fixed steps, brake stops. Separate 0.75 m/s split stop reached zero with 1.00 front and 0.66 rear. Both grip orders observed. |
| Continuous branch trip | 89,266 steps from near QT-WO, through the bend both ways, SW/NW split for 53 and 48 steps, 3.886 m past the axis in a low-speed U-turn, back up QT to 2665.70 m past both Notch legs. Peak speed 4.58 m/s. Bend mean pitch −5.36° out and +4.89° back. |
| Crash reset | Three staged stationary crash transfers. Returned on WO at 245.997 m and 513.161 m outbound, 595.929 m inbound from the cap. Both tires down, engine off. High-speed impacts at every rail or angle remain untested. |
| Forced cycle | With the rider parked at The Fork, NW CPU and cooked support disappeared, a missing read failed, then disk reconstruction advanced generation 1 to 2. Old pose rejected, same target restored within 1 mm. The ordinary branch ride keeps SW/NW active. |

### Frame timing

Same paved line, settings and direction pairs. Each site gets one warm-up pair and three measured pairs. Wall intervals cover ±4 m in real time, separate from batched fixed-step trips. Memory is the Unreal process working set sampled after passes and the process lifetime peak. The peak includes startup. WO is additional M5 coverage.

| Site | Frames | Mean / median ms | P95 / P99 ms | Worst ms | >33.33 / >50 ms | Mean resident / peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| M3 QT | 770 | 13.97 / 13.95 | 19.25 / 20.41 | 21.53 | 0 / 0 | 4034 / 4231 |
| M5 QT | 772 | 13.96 / 13.82 | 19.42 / 20.35 | 21.39 | 0 / 0 | 4090 / 4337 |
| M5 WO cut | 896 | 13.35 / 12.95 | 18.44 / 19.13 | 20.55 | 0 / 0 | 4088 / 4337 |

No dropped steps in the measured windows. No repeatable hitch at the two sites. These short warm passes cannot bound cold loads, other PCs or a full county.

### Sightlines and limits

Reviewed the 39-shot daylight series under `Views-20261222-021823-29164/Views/Saved/Screenshots/WindowsEditor`. Both QT approaches show the entrance at 42 m, more distinctly at 14 m. Bend, boundary, pad and return views showed continuous aggregate, visible protection and a clear mountain view on arrival. The overhead view shows the full bulb. From below the grassy bank hides the surface with no exposed sheet or void visible.

The M4 estimates of 49 m of return travel to see QT station 1295 and 67 m for QT-WO were terrain-only opportunities. Even targeted 30° views from the rider's eye show trunks and understory at those bearings. Neither target reads reliably in the ordinary helmet captures there. The road is still difficult to distinguish at 580 m returned. Paved strips appear either side around 590 m, and the T is clear around 600 m (roughly 20 m left). These are sampled recognition distances, not an exact visibility threshold. The approach over a crest and the foliage make the reveal late. Judge that timing on the controller before changing the clearing or approved geometry.

Manual control feel, off-line riding and night visibility remain rider checks. No district streaming, incremental rebuilding or M6 work.
