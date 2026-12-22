# Fire Tower M6 · Move one bend

See the [M6 correction report](FIRE_TOWER_M6_REVIEW.md) for the isolated test procedure, rollback fault cases, edited grade checks and required timing evidence. The Trial02 measurements below describe the initial comparison.

Local Win64 Development Editor comparison. D is the rider-approved [West Overlook](FIRE_TOWER_M5.md). E uses the same manual MT-07 and controls in a separate profile. Leave A–D, the standalone and the private playtest where they are. No new menu or live data replacement.

## Ride

Open **Fire Tower E - M6 Editable** from the project root. It starts uphill at The Fork. With default Xbox controls release both triggers, hold Back and tap X. Pull LB, tap B for first gear and ease out the clutch with a little RT.

1. Climb about 1.32 km and turn left through the white edge-line break. Check the change in grip.
2. Feel the bend about 104 m before the turnaround. Turn within the 14 m pad and ride the same bend back. Look for a kick, steering tug or pause.
3. Try Y on the gravel either side of the bend and near the pad. Rejoin left for the summit and The Notch. Compare using **Fire Tower D - M5 West Overlook** after closing E.
4. Open **LocalBuilds → Shortcuts → Fire Tower E - Last Ride Report**. Look for the selected generation, WO-01 on SW and NW for each tire, both signs of direction and 0.66 grip. These are periodic samples. The western pair usually stays loaded during this short ride. A zero release count by itself is normal.

## Edit or undo

No edits are required for this comparison. From the project root, close E, save and close a copy of the complete original GeoPackage and substitute its path for the sample path below. Only change the middle of the spur. Keep one SW–NW crossing, the locked QT line, stream, grid, IDs, attachment and pad. The saved 8 m example is already selected.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\BuildFireTowerM6.ps1 -Line .\Saved\FireTowerM6\Fixtures\bend.gpkg
```

On success reopen E. For the previous verified generation, close E and run

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\BuildFireTowerM6.ps1 -Rollback
```

Reopen E. Rollback swaps the two verified selections. At handoff this returns the original. A second rollback returns the bend. A no-change run preserves undo. The previous generation is the last different selection, not a permanent history cursor. D is always the fixed control.

If the active files are damaged and the previous generation verifies, rollback restores the previous generation and disables redo. It preserves damaged files for diagnosis. A malformed selector or invalid destination blocks the switch.

## What runs

- Local prerequisites are the installed QGIS Python (tested with 3.44.16 LTR), M2 master `20261221-210533-16680/A`, M4 `Input-20261221-235254/Fire-Tower-M4/Data/Gravel.gpkg` with Terrain.json and Terrain.f32, study `build-20261222-001516-075-844`, audit `verify-20261222-001719-158-24560` and M5 Data02. All are under their respective `Saved/FireTowerM*` directories. The command infers `Tools/FireTowerM4/gravel_local.json` and accepts an explicit `-QgisPython` batch file.
- The original loader still pins M5.index to `EB87BEB9FB1D7DBA626C888D55156A656C710804`. E opts in with `-FireTowerM6="<selection directory>"`. A writer lock protects fresh staging and same-volume atomic selection. FTRIDE06 binds four SHA-256 keys (saved file, settings, parent inputs including planting schedule, generator), three independently surveyed doubles, and ordered lengths and SHA-1 checksums for NW, NE, SW, SE, QT, WO, planting, structures and schedule. The index digest names the directory. The publisher additionally verifies each file's SHA-256 against record.json. The reader resolves the selection once and retains the generation path and checksums for tile reconstruction. This detects damaged or mixed local artifacts. It is not a signature scheme for untrusted downloads.
- The command re-solves WO from its saved alignment with M4 and stitches the M5 tie using the pristine master. The invalidation area includes old and new disturbed triangles, full grade, shoulders, drainage, banks, tie, vegetation exclusions and works with 150 m for the view and planting rules. Only NW and SW are built for supported edits. NE, SE and QT are copied, hashed and audited without generating their geometry. WO.route, plant.bin and works.bin are recomputed because stations, ownership, recovery and protective works can change beyond the moved vertices. The 20 cm case left plant.bin identical. The bend changed all five rebuilt payloads. Every revision gets a new 376-byte index if its inputs change.
- D's recorded planting schedule pins location and species choices subject to reevaluation on the new ground. This prevents earlier placement decisions from shifting later random choices. E resamples support and exclusion and reconstructs collision. Of 108,507 D records, 104,983 were identical after the bend edit. Three trees with their collision cores were removed and three restored. Understorey changed in 3,362 locations and WO structure bodies went from 156 to 174. NE retained all 10,600 records and SE all 19,754. No changes outside the old/new disturbed area within 2 cm coordinate tolerance. No recorded centers obstructed the lane, apron or cap. This center test alone does not measure every canopy or body extent.

## Measured build evidence

All local evidence is under `Saved/FireTowerM6`. See Builds/*.json for exact keys, audits and timings separate from deterministic payloads. Counts are logical payload bytes. Reused bytes can still incur verification and copying. Times are publisher seconds excluding PowerShell, interpreter startup and separate read-only input preflight.

| Selection | Vertices moved | Length m | Crossing station m | East m | Built / reused bytes | Incremental / full / repeat s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Original 655A1365 | 0 | 619.93589 | 513.22908 | 3206.57591 | 27,342,068 / 342,216 | — / 39.679 / 0.137 |
| Precision 7F34F15A | 1 | 619.92929 | 513.23731 | 3206.40472 | 18,706,316 / 9,016,904 | 37.943 / 35.948 / 0.128 |
| Visible 09E65753 | 41 | 612.92363 | 508.79382 | 3198.59274 | 18,870,812 / 9,016,904 | 33.328 / 39.684 / 0.135 |

The full road solve and all-cell audits dominate this small case. Incremental generation saves work on the east, with no consistent time advantage established. Both independent full builds reproduced every runtime payload. Repeats built zero bytes. Rollback rebuilt zero bytes in 0.159 s. The precision rollback was relaunched and matched the original contact probes and scenery. A real interruption after bend validation but before switching left original selected. Faults on copies rejected a broken spatial index, missing NW, different-generation NW and one flipped byte. See Trial02Final/Faults/evidence.json and the interrupted Builds report.

## Verification

Trial02 froze UnrealEditor.exe SHA-256 `83F48277FB214A196C28459800CF681EA69784BF5C82ECC1D039B3FF83E1A873` and game DLL `47087504CDD1659E0BDACBDFF1969A58DBC038958650132D964DA31FB8E58910`. Every stage has arguments, binary hashes, trial.json and run.log. The visible generation is `09E657535520F88D94B243D198FF84D301FE2B0E`. No compile or package step separated the accepted baseline and edits.

- Unchanged E matched D's eight payloads, all 13,722 shared bike trace rows and all scenery records. Both independent edits started with the same original 196 vertices. The precision case moved vertex 161 west by 0.20 m. At north +0.047 m the loaded lane edges moved from 3203.974702 / 3209.174744 to 3203.795564 / 3209.007389 m. Outer gravel edges moved from 3203.224794 / 3209.924833 to 3203.043840 / 3209.759071 m.
- The full cosine-squared taper moved the crossing 7.98317 m west. 457,382 faces, zero open interior edges, zero shared elevation discrepancy. The 15,613 seam samples, 1,001 on-cut checks and 9,505 QT through samples showed maximum elevation discrepancies below 0.000001 m. No change to the 6 m apron, 5.20 m lane or 14 m pad dimensions.
- Stationary tests checked the registered display triangles, cooked collision and contact at north ±0.047 m. At the old center the new bank had grip 0.40, lane and recovery false. At the new center the WO lane had grip 0.66 with recovery. Across 44 initial and restored bend probes, zero duplicates, displayed error 0.000000 mm at logged precision and maximum cooked discrepancy 0.000094 mm. Forced NW removal cleared contact and collision, rejected a missing copy and retained the pending target. Reload from disk raised NW generation 1 to 2 and rejected stale recovery. Independent clean runs reproduced the probe logs and scenery.
- Automated live bike tests passed all six junction movements, a split stop with front 1.00 and rear 0.66, a slow U-turn, the return through both Notch passes and five recoveries. E logged 14,647 sampled rows with no missing wheel reach. Crossing speeds were 3.249 / 3.491 m/s on the regular return and 5.123 / 5.457 m/s on the faster reversal. Maximum individual pitch steps near the seam were 0.002366° and 0.003729° respectively. All four through runs crossed nine boundaries. D/E matched frame, step, station, speed and dropped-step columns uphill (161,678 steps) and downhill (137,450). Zero dropped steps.
- Reviewed `Trial02/Comparison.jpg` and the rendered DViews and BendEViews pairs. The new curve vacates the old gravel strip. No visible doubled road, gap or displaced pad or junction in those views. The hard shoulder band, aggregate texture and late return sightline remain [deferred](BACKLOG.md).

## Performance

UE 5.9, RTX 3070, D3D12 offscreen 1920 × 1080, day at 12, no audio, no ray tracing, Lumen GI and reflections off, anisotropy 16, sharpening 0.35, uncapped with VSync off. Timing runs used the existing StudyPace harness. Each starts from a controlled pose 7 m before the site at 4.7 m/s. The sample window is ±4 m. One warmup round was discarded, then three rounds each way were pooled per site. No screenshots or scenery exports ran during these passes.

| Location | Frames | Median ms | P95 ms | P99 ms | Worst ms | Above 33.3 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| D paved tie | 772 | 13.96 | 19.42 | 20.52 | 21.54 | 0 |
| E paved tie | 773 | 13.82 | 19.09 | 19.71 | 21.40 | 0 |
| D gravel crossing | 901 | 12.86 | 18.44 | 19.04 | 20.06 | 0 |
| E gravel crossing | 866 | 13.03 | 18.64 | 19.89 | 20.65 | 0 |

The P99 differences are −4.0% at the tie and +4.5% at the crossing. Splitting directions, no P99 increase reached 10%. No dropped steps, support failures or holds. Warm resident memory ranged from 4,066 to 4,077 MiB on D and 4,078 to 4,093 MiB on E, without sustained growth. Peak working sets were 4,304 and 4,330 MiB. See `Trial02/results.json` and the individual TowerM5Pace.csv files.

Separate fresh-process drive runs reached Ride ready in 15.38 / 16.00 s (D / E, 200 ms polling, file and shader caches not flushed). Startup tile readiness NW, NE, SW, SE in ms was 307 / 59 / 488 / 193 on D and 327 / 61 / 510 / 212 on E. Forced NW recovery took 2.835 / 2.980 s elapsed, including scheduling over multiple frames. In normal runs no hold was recorded. The dedicated GPU counter varied sharply during startup. At identical QT station 3210.848 downhill, process dedicated usage was 1,700.61 / 1,700.48 MiB (DDown and EDown adapter.txt). These are snapshots, not peaks. The accelerated through tests had zero frames above 33.3 ms. Their wall times do not represent real-time riding.

## Historical Trial02 sequence

The historical commands below change the player's selection. For repeat testing use the [isolated review procedure](FIRE_TOWER_M6_REVIEW.md#repeat-on-separate-working-data). The current summary requires additional runs and an independent input manifest.

```powershell
$python = 'C:\Program Files\QGIS 3.44.16\bin\python-qgis-ltr.bat'
$base = 'Saved\FireTowerM6'
$trial = 'Trial02'
$series = "$base\$trial"
function Invoke-MountainCheck([string]$Stage,[string]$Label,[string]$Selection="$base\Ride") {
    & .\Tools\VerifyFireTowerM6.ps1 -Stage $Stage -Trial $trial -Label $Label -Selection $Selection
}
function Set-MountainSketch([string]$Name) {
    & .\Tools\BuildFireTowerM6.ps1 -Line "$base\Fixtures\$Name.gpkg"
}
Invoke-MountainCheck DDrive
# Only for a fresh setup, capture the D schedule and create the two original-derived copies.
# Copy-Item "$series\DDrive\Saved\TowerM6Seed.bin" "$base\TowerM6Seed.bin"
# & $python -B Tools/FireTowerM6/fixtures.py
Set-MountainSketch original
Invoke-MountainCheck EDrive Base
Invoke-MountainCheck DCycle
Invoke-MountainCheck ECycle Base
Invoke-MountainCheck DViews
Set-MountainSketch single
Set-MountainSketch single
& .\Tools\BuildFireTowerM6.ps1 -Line "$base\Fixtures\single.gpkg" -CompareFull
Invoke-MountainCheck ECycle Precision
Invoke-MountainCheck EDrive Precision
& .\Tools\BuildFireTowerM6.ps1 -Rollback
Invoke-MountainCheck ECycle Restored
Invoke-MountainCheck Original
# Expected failure, run separately and check Current.txt before continuing.
# & .\Tools\BuildFireTowerM6.ps1 -Line "$base\Fixtures\bend.gpkg" -InterruptBeforeActivation
Set-MountainSketch bend
Set-MountainSketch bend
& .\Tools\BuildFireTowerM6.ps1 -Line "$base\Fixtures\bend.gpkg" -CompareFull
Invoke-MountainCheck ECycle Bend
Invoke-MountainCheck EDrive Bend
Invoke-MountainCheck EViews Bend
foreach ($stage in 'DUp','EUp','DDown','EDown','DPace','EPace') { Invoke-MountainCheck $stage }
& .\Tools\VerifyFireTowerM5.ps1 -Stage Regression
& $python -B Tools/FireTowerM6/faults.py "${trial}Final"
& .\Tools\ReadFireTowerM6.ps1 -LogPath "$series\BendEDrive\run.log"
```

For separate fresh-payload launches, while **each** sketch is selected, use the following additional steps before rollback or changing the selection. The cold output folder must be new. `-CompareFull` above also does a clean comparison independent of these extra launches.

```powershell
# $name = 'single' and $label = 'FreshPrecision', then 'bend' and 'FreshBend'
& $python -B -c "import sys; sys.path.insert(0,'Tools/FireTowerM6'); import engineer as e; e.build(e.ROOT/'Saved/FireTowerM6/Fixtures'/sys.argv[1],e.ROOT/'Saved/FireTowerM6/Engineering'/sys.argv[2])" "$name.gpkg" "$name-full"
& $python -B Tools/FireTowerM6/faults.py $trial --clean $name
Invoke-MountainCheck ECycle $label "$series\Clean-$name"
$gen = Get-Content "$base\Ride\Current.txt" -First 1
& $python -B Tools/FireTowerM6/scenery.py "$series\DDrive\Saved\TowerM6Scenery.csv" "$series\${label}ECycle\Saved\TowerM6Scenery.csv" Saved/FireTowerM5/Data02 "$base\Ride\generations\$gen"
# The current metrics procedure is in FIRE_TOWER_M6_REVIEW.md.
```

The setup command `Tools/SetupFireTowerM6.ps1` is a one-time local step. It checks D's files and launch flags and copies only the approved banks and preferences to the new profile. No saved discovery progress, personal files or captures belong in Git.

Remaining checks are the rider's own controller comparison, sound and visual assessment, long sessions, night and unusual off-line approaches. This isolated four-cell test does not establish first arrival in a cold distant district, other hardware performance or physical accuracy. No district, package or full-suite work was performed.
