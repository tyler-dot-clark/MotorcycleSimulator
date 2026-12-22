# Fire Tower M6 review · Local corrections

This follow-up uses the [accepted D ride](FIRE_TOWER_M5.md) and the [first M6 comparison](FIRE_TOWER_M6.md) at `1b1f6ef`. Playable data and the two player shortcuts stay in place. No changes to motorcycle dynamics, controller behavior, layout, visuals, sound, sprint or package. Evidence below is from disposable local data under `Saved/FireTowerM6/Review03`.

## Scope and findings

**Rollback** · The original command checked the active files first. A missing NW tile, a corrupted NW tile and an unreadable active record each prevented a valid previous ride from being selected. See `FaultsBefore/evidence.json`. The fixed command takes the writer lock at the common publisher entry point. It fully validates the destination first, then checks whether the current selection can safely be kept for redo. An intact pair swaps normally. If only the previous version is good its ID fills both slots of Current.txt in the same atomic replacement. Redo is unavailable, the failure is reported and damaged files remain for inspection. A valid two-entry selection and intact reference inputs are prerequisites. There is no guessing among directories if the selector is damaged.

The final fault tests used the new bend as active and original as prior. Healthy undo and redo, interrupted activation, three kinds of active damage, inaccessible redo, bad destination and two invalid generations all passed. The negative cases compared the selector byte for byte. Recovery checked that damaged files were preserved. The restored copy used for Unreal came from the corrupted active NW case. See `FaultsRestore/evidence.json`.

**Grading** · Before the fix, the third GeoPackage passed the design solve and stopped at the M5 assertion requiring −9% over 220–250 m. The fixed M5 audit keeps −9% as D's exact reference for this span and the steepest 30 m. E supplies its own design profile and an independent 30 m window calculation. It still checks the installed lane triangles against the design and the staged axis against surveyed elevations. The uniform design intervals after the independently located paved tie enforce 9% grade and 0.42 percentage points of grade change per metre, including the incoming tangent. Intervals touching the last 9 m have a 2% limit. Saved horizontal knots must meet the 15 m minimum radius. Nonuniform extra mesh knots do not define the solver's rate intervals.

The editor survey checks the installed E axis beyond the apron, compares contact elevations at the knots and measures both lane edges every 0.1 m at ±2.55 m. It retains the 12% upper edge threshold without requiring a minimum gradient. D's fixed sweep and exact expectations remain. The unchanged D offline audit found 453,698 faces, zero open interior edges and −8.999994% over the original bend.

The third sketch uses the requested north-only 6 m cosine-squared shift at original stations 100–220 m. All 39 moved points, both endpoints and all eastings were checked independently. The analyzed grade was −8.8822133%, with the installed mesh matching within 0.000001 percentage point. The maximum absolute design rate was 0.4199996 percentage points/m. Terminal grade reached 1.9999997% and the minimum radius was 17.3141 m. Lane edge peaks were 9.6434% and 11.0195%. The steepest 30 m changed from −13.2024% raw to −8.99999% designed, and 100 m from −7.4496% to −6.8601%.

The third proposal retained three drains, three outlets, two rail runs, one wall and the view opening. No unresolved sump. Reported clearance was 10.4102 m. The joined surface had zero open interior edges. Checks covered 15,613 path samples, 1,001 boundary samples and 9,505 QT samples. All 10,600 NE and 19,754 SE scenery records were unchanged. No vegetation or collision centers obstructed the WO approach, lane or cap. This does not establish hydraulic capacity, sight distance under every condition or physical barrier performance.

Negative controls rejected 9.1% grade, 2.1% terminal grade, 1 percentage point/m grade change and 5.124 m radius. A saved copy with vertex 161 moved 1.10 m west failed at 508.95 m with a 13.10 m radius and left its test selection intact. A flat control passed.

**Evidence** · The old summary accepted a missing E pace run and original E data labeled as the precision study. The new default requires 24 named runs with the frozen binaries. The input manifest uses source SHA-256, independent geometry landmarks, and the verified index ID for each sketch. The summary checks these against the generation index, trial identities, Unreal launch logs and evidence for each stage. Both pace runs must cover both sites, both directions and three measured rounds. `--partial` permits missing runs but lists them explicitly and retains identity checks. A complete summary additionally compares restored wheel traces and recovery poses, scenery, independent clean probes and D/E through-road motion.

## Frozen comparison

UE 5.9 MotorcycleSimulatorEditor Win64 Development. The editor SHA-256 was `83F48277FB214A196C28459800CF681EA69784BF5C82ECC1D039B3FF83E1A873`, module `F1CD86A983D4FD251A82CD76EA50A3E3861228834CE0A9A54D452DD62D93CDB9`. Each launch checked both. Offscreen DX12 at 1920 × 1080 without sound. The original mountain smoke passed 3,281 checks.

| Input | Length m | Crossing m | Generation prefix | Built bytes | Repeat changes |
| --- | ---: | ---: | --- | ---: | ---: |
| Original | 619.93589 | 513.22908 | 612D5E02 | 27,342,068 | 0 |
| Precision | 619.92929 | 513.23731 | 1B2AE832 | 18,706,316 | 0 |
| Visible | 612.92363 | 508.79382 | D76D268E | 18,870,812 | 0 |
| Third | 626.32855 | 519.62174 | 82B2E5E7 | 19,247,404 | 0 |

Every edit started from its own original copy. All three matched independent clean builds across all nine payloads, the index and record. Each reused 9,016,904 bytes (NE, SE, QT and planting schedule). Repeats regenerated zero bytes. Generation times in the saved JSON overlap unrelated offscreen runs and should not be used as standalone benchmarks.

On the third ride, 2,949 cooked traces showed at most 0.000104 mm reported contact discrepancy and 42 seam splits. All six junction movements, split-grip stop, pad reversal, both passes at The Notch and five recovery poses passed. Crossing speeds were 3.2064 / 3.5140 m/s and 5.0356 / 5.4620 m/s. Largest recorded fast seam pitch increment was 0.009447°. The unchanged mountain and the edited roads were automated rides, not new human controller tests.

After recovery, Unreal opened generation `612D5E02` in two fresh processes. The wheel trace and scenery CSVs each matched the healthy original byte for byte. The five recorded recovery poses, seam witnesses and edge probes matched too. All 76,108 restored drive checks passed. The three edited runs produced the following results.

| Drive | Checks passed | Cooked traces | Max error mm | Max lane edge % |
| --- | ---: | ---: | ---: | ---: |
| Original E | 76,108 | 2,928 | 0.000099 | 10.584227 |
| Precision E | 76,120 | 2,928 | 0.000094 | 10.584358 |
| Visible E | 76,069 | 2,907 | 0.000118 | 10.584489 |
| Third E | 76,368 | 2,949 | 0.000104 | 11.019452 |

D and visible E matched in frame, step, station, speed and dropped-step columns over 161,678 steps up and 137,450 down. Each run crossed nine boundaries with zero drops. D and visible E each captured four offscreen views. No visual acceptance or changes in art direction were part of this check.

## Short performance comparison

The two matched timing runs used the original M6 method. For each site keep three measured rounds in both directions after warmup. Compare frames within 4 m of the crossing. These numbers describe local runs with warm data, not performance across hardware.

| Ride and site | Frames | Median ms | P95 ms | P99 ms | Worst ms | Above 33.3 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| D paved tie | 686 | 15.61 | 21.60 | 22.68 | 23.84 | 0 |
| E paved tie | 684 | 15.40 | 21.83 | 23.11 | 32.84 | 0 |
| D gravel crossing | 806 | 14.45 | 20.57 | 21.81 | 23.46 | 0 |
| E gravel crossing | 775 | 14.54 | 21.01 | 21.94 | 23.15 | 0 |

E P99 increased 1.88% at the tie and 0.57% at the crossing. By direction, changes ranged from −0.62% to +1.63%. E's worst paved frame reached 32.84 ms. Across 2,951 measured frames there were zero over 33.3 ms. Both 16-pass timing runs had zero holds and dropped steps. See `results.json` and the D/EPace CSVs. The short sample cannot rule out rare stalls.

## Verification and limits

The strict final summary accepted the full 24-run trial. `tests/check_metrics.py` rejected each missing timing run on separate copies, reported the correct missing label in partial mode, then accepted the complete evidence. It rejected original data relabeled as precision, base E relabeled as the original mountain and the wrong source digest. See `MetricsTests/Final`.

Before and after SHA-256 inventories matched for all 134 protected files, including the player selector, both generations, D data, planting schedule, both shortcuts and local profile settings and audio. Both selected generations also passed the publisher's full read-only verification. The personal E ride still points to `09E65753` with `655A1365` available for undo. New trial IDs reflect the changed generator. No test activated an edit in the player profile.

The first editor build failed on C4458 (local End shadowed a member). Renaming it EdgeEnd fixed this. Four actions passed on retry, including a compile and both links. See `Saved/FireTowerM5/Build-20261222-102415-8584` and `Build-20261222-102459-8028`. The toolchain warned about MSVC 14.52 and Fab. An initial offline survey variable collision was corrected before generating the selected test data. The only C++ change was to the automated survey. The binaries remained fixed after compilation.

County60 and Pitch passed at `f9b1270` on the same module in 45.31 and 36.68 seconds. Each emitted 25 warnings (23 EditorDataStorageUI, one TextureGraph, one ModelContextProtocol). The working tree at regression contained the guide update and the pre-existing untracked design document. See `Saved/Automation/Regression/20261222-164505-100-1692/results.json`. The rest of the suite, packaging, controller and listening tests, long-duration testing and physical validation were outside this review. No district work, visual polish or publication.

## Repeat on separate working data

Run from the repository root with Unreal closed, in a PowerShell session that allows the local scripts. Use the [existing authoring prerequisites](FIRE_TOWER_M6.md#what-runs), including Candidate02 and the original D planting schedule. Supply a fresh alphanumeric trial name. Review03 is retained. The commands below consolidate the run into one serial sequence. During the review, independent offline steps overlapped some Unreal runs. The four fixture files and initial original generation were prepared before running the edit loop. The saved too-tight copy test was run separately and is now included in that loop. Every Unreal action ran alone.

~~~powershell
$ErrorActionPreference = 'Stop'
$trial = 'Review04'
$r = "Saved\FireTowerM6\$trial"
if (Test-Path -LiteralPath $r) { throw 'Choose a fresh trial' }
$python = 'C:\Program Files\QGIS 3.44.16\bin\python-qgis-ltr.bat'
function Invoke-ReviewRun([string]$stage,[string]$label='', [string]$selection='') {
    $params = @('-Trial',$trial,'-Stage',$stage)
    if ($label) { $params += @('-Label',$label) }
    if ($stage.StartsWith('E')) {
        if (!$selection) { throw 'Isolated selection required' }
        $params += @('-Selection',"$r\$selection")
    }
    powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyFireTowerM6.ps1 @params
    if ($LASTEXITCODE) { throw "$label $stage failed" }
}
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyFireTowerM5.ps1 -Stage Build
if ($LASTEXITCODE) { throw 'Build failed' }
Invoke-ReviewRun DDrive
if ((Get-FileHash "$r\DDrive\Saved\TowerM6Seed.bin").Hash -ne
    (Get-FileHash Saved\FireTowerM6\TowerM6Seed.bin).Hash) { throw 'D schedule changed' }
foreach ($stage in 'DCycle','DViews','Original','DUp','DDown') { Invoke-ReviewRun $stage }
& $python -B Tools/FireTowerM6/tests/edits.py $trial
if ($LASTEXITCODE) { throw 'Edit checks failed' }
& $python -B Tools/FireTowerM6/faults.py $trial --restore
if ($LASTEXITCODE) { throw 'Rollback checks failed' }
Copy-Item -LiteralPath Saved/FireTowerM5/Candidate02 -Destination "$r/ControlD" -Recurse
& $python -B Tools/FireTowerM5/audit.py --candidate "$r/ControlD"
if ($LASTEXITCODE) { throw 'Reference audit failed' }
Invoke-ReviewRun EDrive Base Selections/original
Invoke-ReviewRun ECycle Base Selections/original
foreach ($case in 'single','third','bend') {
    $label = @{single='Precision';third='Third';bend='Bend'}[$case]
    Invoke-ReviewRun EDrive $label "Selections/$case"
    Invoke-ReviewRun ECycle $label "Selections/$case"
    Invoke-ReviewRun ECycle "Fresh$label" "Clean-$case"
}
$g = Get-Content "$r/Selections/third/Current.txt" -First 1
& $python -B Tools/FireTowerM6/scenery.py "$r/DDrive/Saved/TowerM6Scenery.csv" "$r/ThirdEDrive/Saved/TowerM6Scenery.csv" Saved/FireTowerM5/Data02 "$r/Selections/third/generations/$g"
if ($LASTEXITCODE) { throw 'Scenery check failed' }
Invoke-ReviewRun EViews Bend Selections/bend
Invoke-ReviewRun EUp '' Selections/bend
Invoke-ReviewRun EDown '' Selections/bend
Invoke-ReviewRun ECycle Restored Restored
Invoke-ReviewRun EDrive Restored Restored
Invoke-ReviewRun DPace
Invoke-ReviewRun EPace '' Selections/bend
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyFireTowerM5.ps1 -Stage Regression
if ($LASTEXITCODE) { throw 'County60 or Pitch failed' }
& $python -B Tools/FireTowerM6/metrics.py $r
if ($LASTEXITCODE) { throw 'Incomplete or invalid evidence' }
& $python -B Tools/FireTowerM6/tests/check_metrics.py $r "$r/MetricsTests/Final"
if ($LASTEXITCODE) { throw 'Summary controls failed' }
~~~
