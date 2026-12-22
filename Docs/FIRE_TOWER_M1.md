# M1 · Reproduce the smooth climb

Local Development Editor experiment, independent of Sprint 23. The reference
is the rider-approved manual MT-07 climb at `1a7a95b488ffebe056f10abe9958f3e7ed237435`,
with the **blended** terrain, refined pavement and two-patch pitch. The
[regular mountain](FIRE_TOWER.md) still defaults to the original terrain.
The reference and M1 share the same survey. The M1 output replays an existing
authored road. It cannot design a new alignment.

## Architecture review before implementation

| Gate | What exists and what needs to change |
| --- | --- |
| M1 · One uncut road | The FTM already has station, tangent, surface and terrain data. The standard C++ mesh reader and pavement subdivision have no Unreal dependency. The blended ride also reads the original terrain to decide where plants are eligible. Include that mask in the output or a visually similar build could move trees and crash obstacles. |
| M2 · All pieces resident | The support mesh is currently cooked in 96-span strips, display geometry is grouped in 160 m cells and the CPU probe uses a 6 m index. None of those boundaries defines a survey tile. Future clipping must operate on the finished surface and preserve road addresses and shading across boundaries. The current mask uses face order and the roadside generator uses ordered stations. Both need stable identities across cuts. |
| M3 · Release and reload | `FCounty::Get` and `FireTower::Data` hold process-lifetime data. Scene registration, tires, crash ground and recovery currently assume synchronous availability. Separate graph lifetime from render, support and collision ownership. Require verified resident coverage during activation, crash and recovery before testing eviction. |
| M4 · New line | An FTM is already graded. A line alone lacks terrain provenance, drainage, junction elevation and design constraints. Supply pre-road ground or explicitly limit authoring to an approved surface. The QT importer assumes 11 columns and zero banking. Keep those assumptions out of future presets. |
| M5 · Network | The bridge appends one QT edge and bypasses ordinary county searches. The XY probe resolves surface priority without vertical deck identity. Explicit attachment intent, junction footprints and layer-aware recovery are dependencies for turns and stacked roads. |
| M6 · Edit and measure | The pinned comparison needs a versioned dependency graph before edited content can be accepted. Track both old and new footprints, verify clean rebuild equivalence, commit data sets atomically and retain the last good revision. |

The six gates are compatible in that order. M1 needs neither the county-scale
archive nor a new sketch. No clipping, second road, streaming or edit workflow
is part of this experiment.

## Reproduce

From the repository root with Unreal closed, use a Windows machine with the
project's UE 5.9 installation, its bundled Python and the MSVC x64 toolchain.
Set `UE59_ROOT` or pass `-Engine` for a non-default installation. Retain both
verified FTM files under `Saved/FireTowerRide`. No QGIS or package install is
needed.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyFireTowerM1.ps1
```

Each invocation creates a new ignored `Saved/FireTowerM1/<run>` directory.
Keep the previous passing run until its successor passes. Read `report.json`
and require `passed` to be true. `A` and `B` contain the independent clean
builds. `regression.json` records the editor DLL, Git revision, build actions
and County60/Pitch results. Each editor session has its own fresh user
directory, exact `launch.json` and `run.log`. Compare the two uphill
`Saved/Screenshots/WindowsEditor` directories by station. Only the negative
test should log a rejected build.

## Data contract

* The offline entry point in `Tools/FireTowerM1/BuildRoad.cpp` calls
  `FireTowerData::Mesh::RefinePavement` once. The reference continues to
  call the same implementation in the editor. The candidate returns from
  its own loader before either FTM read or any refinement.
* `QTROAD01` stores seven count-prefixed arrays in Win64 little-endian order.
  They contain offsets, surveyed stations, finished vertices, indexed
  faces with surface IDs, deck addresses, row boundaries and the planting
  eligibility mask. The reader rebuilds the query index. Runtime display,
  visibility traces, tire and crash support consume the same decoded surface.
  The validated binary layout and section counts are local to this fixture.
* The canonical manifest fixes SHA-256 input and output identities, axes,
  units, version, road ID, surfaces and build settings. The run path, machine,
  Git status, time and logs live outside the canonical files. The editor
  checks both file lengths and pinned digests before decoding, then reports
  the fingerprint of the re-encoded in-memory data for both paths. A changed
  format or source requires a deliberate review of the pins.
* Retain local metres relative to The Fork throughout replay. For comparison
  only, the station markers use east = 2780.6248500271722 + X, north =
  −100.18731929617513 − Y and height = 259.11385546259595 + Z. Apply the
  axis conversion once. The existing Unreal boundary handles centimetres.
  Markers in the report are survey distances, not seams in this build.

## Comparison at 56e0ce4

M1 passed on 2026-12-21. Evidence lives under the ignored
`Saved/FireTowerM1/20261221-203119-18536`. The reference loads the installed
blended FTM with `-FireTowerM1Check` for fingerprinting. The candidate loads
only `A/manifest.json` and `A/QT.road` for mountain data. The candidate log
names that directory, reports source `offline` and contains no FTM load.
Both produce 186,584 vertices and 372,578 faces with identical in-memory
fingerprint `C7C1E212E8A6CDD3BE468ABB7FE44F13912F6FF0`.

* A and B took 0.890 s together including the offline checks, excluding
  compiler and editor time. Both 14,574,380-byte road files have SHA-256
  `b5abf545a81077886d3c87bb46d7a51d131af6a05f88abcd7f5e1a27d15f207a`.
  Both manifests have SHA-256
  `763603fd184809534960222a5811aa5ae153bf5bc49c4280540c655675a21ccb`.
  The original and blended file hashes still matched after all sessions.
* The independent reader compared all six survey fields at every station
  and checked the finished center vertices against the input. Maximum
  position error was 0 mm over 5,063 stations. The two Notch passes at
  indices 1,951 and 2,639 retained local heights of 80.268689 and
  86.841616 m. All nine coordinate markers agreed within 1 mm.
* Control and replay each passed 3,281 uphill and 3,281 downhill checks.
  Maximum midpoint ripple across 5,062 spans × 12 asphalt offsets was
  0.11786 mm on each path (limit 0.25 mm). The 88 visibility traces
  differed from CPU support by at most 0.00001 cm. All six signed sweeps
  passed, with a largest pitch change of 0.002804° per centimetre.
  The landing, verge exit and rejoin, edge crash and recovery checks passed.
* In motion, all eight windows completed four times per path, at entry
  speeds of 4.5–14 m/s. Both wheels retained asphalt grip and positive
  load on every checked step. Chassis pitch tracked the two contact patches
  within 0.003°. At the 1,937 m uphill bend the largest warm frame-to-frame
  helmet pitch change after settling was 0.0350° on both builds. At the
  5,028 m descent it was 0.0111° reference and 0.0108° replay. Total
  motion checks varied with real-time stepping (6,421 and 6,419). Neither
  path recorded a failure.
* Scenery retained the planting checksum `D21DA2DD` with zero misplaced
  plants, 21 rails (1,961.78 m) and 12 walls (1,166.87 m). I inspected
  the 21 matched uphill helmet views side by side, including the overlook,
  hairpin, both passes and summit. No visible shift in structures,
  vegetation, pavement or sightlines. The PNGs differ at pixel level.
  The local review sheets are `Views0.jpg`, `Views7.jpg` and `Views14.jpg`.
* The runner rejected missing and corrupt source data. A separate
  disposable probe also checked missing and altered blended terrain and
  refused a second write to an existing build. The editor rejected a
  corrupted road copy before spawning. Its four expected error lines are
  isolated under `reject`. The subsequent good sessions loaded normally.

### Performance baseline

Development Editor, offscreen DX12, helmet, noon, 1920 × 1080, TAA 100%,
grass/trees/shadows 2, mirrors 30 Hz, sound disabled, uncapped, VSync and
frame smoothing off. The two new processes logged 15.80 / 15.82 s for
engine initialization including 1.278 / 1.207 s for mountain setup.
OS and shader caches were left alone. The first pass warmed each process.
The table measures elapsed milliseconds between moving frames in the
scripted windows. Screenshot and full route tests ran separately.

| Path and pass | Frames | Median | p95 | p99 | Worst | Over 33.3 ms | Resident MiB at end |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Reference first | 963 | 12.943 | 20.125 | 21.829 | 25.995 | 0 | 3828.6 |
| Reference 1 | 965 | 12.702 | 19.669 | 21.972 | 25.377 | 0 | 3823.1 |
| Reference 2 | 962 | 12.870 | 19.963 | 21.862 | 25.154 | 0 | 3812.8 |
| Reference 3 | 955 | 12.918 | 20.103 | 21.998 | 25.438 | 0 | 3809.5 |
| Reference warm pooled | 2882 | 12.834 | 19.898 | 21.878 | 25.438 | 0 | — |
| Replay first | 957 | 12.882 | 20.040 | 21.903 | 26.089 | 0 | 3831.4 |
| Replay 1 | 953 | 12.983 | 20.055 | 22.008 | 25.265 | 0 | 3830.4 |
| Replay 2 | 953 | 13.026 | 20.309 | 21.728 | 25.684 | 0 | 3826.3 |
| Replay 3 | 953 | 12.966 | 20.136 | 22.189 | 25.227 | 0 | 3827.4 |
| Replay warm pooled | 2859 | 13.002 | 20.136 | 22.093 | 25.684 | 0 | — |

Warm p99 increased 0.98%. Both paths exceeded the 60 FPS frame budget
on about 21.4% of warm frames. No spike qualified for a crossing distance.
Process peaks were 4,047.7 / 4,044.6 MiB. Sampled adapter peaks were
3,521 / 3,511 MiB including other desktop use. No steady rise was apparent
over the three passes. The startup catch-up warning preceded motion and
the cumulative dropped counters stayed constant at 79 / 80 throughout.
These short windows establish an uncut comparison. They do not prove
sustained 60 FPS, continuous climb pacing, or long-session memory stability.

**M2 decision.** The uncut build is suitable for the next comparison.
Preserve this run and compare resident pieces against it before any
unloading experiment. Stable surface addresses, cross-boundary normals,
planting ownership and continuous tire support remain unproven at cuts.
No M2 work has started.

## Optional manual comparison

M1 has no required controller gate. The first planned rider review depends
on a later resident comparison. For an independent M1 spot check, close
Unreal and use the following PowerShell from the project root after the
one-command verification. It selects the newest **passing** build and uses
a fresh profile for each launch. Run one line at a time and exit the game
between rides. These profiles start without personal audio or preferences.

```powershell
$ue = $env:UE59_ROOT
if (!$ue) { $ue = Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$game = Join-Path $ue 'Engine\Binaries\Win64\UnrealEditor.exe'
$project = (Resolve-Path .\MotorcycleSimulator.uproject).Path
$verified = Get-ChildItem .\Saved\FireTowerM1\*\report.json |
    Sort-Object LastWriteTime -Descending |
    Where-Object { (Get-Content -Raw -LiteralPath $_.FullName | ConvertFrom-Json).passed } |
    Select-Object -First 1
if (!$verified) { throw 'Run VerifyFireTowerM1.ps1 first.' }
$data = Join-Path $verified.DirectoryName 'A'
$flags = '/Game/Maps/FlintBend -game -NoLiveCoding -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -FireTowerRide -SkipTitle -FireTowerBlend -dx12 -noraytracing -fullscreen'
function Start-FireTowerComparison([switch]$Replay, [switch]$Down) {
    if (Get-Process UnrealEditor -ErrorAction SilentlyContinue) { throw 'Exit Unreal first.' }
    $profile = Join-Path $verified.DirectoryName ('manual-' + [guid]::NewGuid())
    $launch = '"{0}" {1} -UserDir="{2}"' -f $project,$flags,$profile
    if ($Replay) { $launch += ' -FireTowerM1="{0}"' -f $data }
    if ($Down) { $launch += ' -FireTowerDown' }
    Start-Process -FilePath $game -ArgumentList $launch -WindowStyle Normal
}
Start-FireTowerComparison
# After exiting the control, run Start-FireTowerComparison -Replay
# For a summit start, add -Down to either invocation.
```

Compare the uphill inside lane near 1,937 m and the descending curl at
5,028 m. Try recovery near each bend. Look for new jolts, changes in the
line, loss of support or changed sightlines. The normal Fire Tower links
still select the installed survey and their own profile.
