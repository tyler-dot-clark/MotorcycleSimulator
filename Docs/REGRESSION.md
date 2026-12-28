# Automated regression

Run [VerifyRegression.ps1](../Tools/VerifyRegression.ps1) from the repository root in Windows PowerShell 5.1 or PowerShell 7. Use the [UE 5.9 installation and build prerequisites](../README.md#build-the-editor-target-on-windows-x64). Set `UE59_ROOT` or supply `-Engine` for another installation. Keep the Editor, builds, games and standalone verification closed during a run. The runner executes one process at a time and shares an exclusive file handle on `Saved/MotorcycleSimulator.lock` with packaging. A leftover file is harmless. Direct launchers and independent build tools do not take this lock.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyRegression.ps1 -Tier Smoke -Build
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyRegression.ps1 -Tier Core,Timing
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyRegression.ps1 -Only Input,County60
```

Use `-Build` after source, dependency or engine changes, including branch switches that change those inputs. It runs the Win64 Development Editor build with `-WaitMutex -MaxParallelActions=4`. A skipped build checks private CountyShade implementation timestamps against that DLL, simulator files against the game DLL and shared shade headers and target inputs against both. Both module hashes are recorded when present. Timestamps cannot establish provenance. Use a clean checkout and retain the build report for release evidence.

The headless Input fixture uses synthetic axes with Windows gamepad polling disabled in that process to keep physical stick events from replacing injected values. The rendered bench, riding controls and hardware validation remain separate. See [storage controls](DEVELOPMENT_WORKFLOW.md#test-storage) before starting a batch.

Each case reserves an estimate and records its pre-launch output inventory. Finalization measures changed files independently of exit, log or evidence validation. `storage` and `outputBytes` report measurement separately from the case verdict. Incomplete accounting blocks subsequent shared regression writes. Leave the baseline TSV intact, stop the writer and run DevelopmentStorage Status. If the baseline is unavailable, preserve the reservation and investigate. Never treat an unknown measurement as zero. The suite summary and compiler products are outside case totals. Use [offline regression fixtures](../Tools/TestRegressionAccounting.ps1) for failure and interruption tests.

## Selection

Combine tiers with commas and no spaces. The runner executes shared checks once. For a focused retry use `-Only` with case names from the table, omitting `-Tier`. A retry covers just those cases. See the [test plan](TEST_PLAN.md) for fixtures, tolerances and manual observations.

| Tier | Case names | Evidence required |
| --- | --- | --- |
| Smoke (default) | Input | 60 Hz practice lot, calibration, command buffer and synthetic disconnect |
| Core | Input, Engine, Assisted, Legacy, Manual, Wheel, Balance, County60 | Neutral sweep reconstruction, both assisted rides, manual traces, wheel and balance checks, default County replay |
| Timing | County30, County60, County120 | Performance preset with NullRHI at three fixed game rates. Each run requires numerical Timing20 and Playback20 records, Reliability20 success and the County checks. Use the in-process replay to compare identical inputs. The live controller samples at each game rate. |
| Road | Road18, Classic, Flint, Lap, Valley, Tour | Earlier County solvers, Flint Bend, balance and Valley laps, 48 directed County legs with Showcase and golden hour under NullRHI |
| Rendered | Experience, Pitch, Short | Title, menu, lighting and moving ride tests plus preference reload. Offscreen Showcase golden-hour landing and F3 captures, 60 s daylight motion diagnostic with FPS and p95 frame time |
| Full | Build, all tiers, Atlas, Travel, Views, Tuning, Profile | Build first. Exercise the [map and travel gates](COUNTY_ATLAS.md), Showcase helmet stations and mirror checks, County tuning UI, and High 1080p warmup plus three timed climbs. Allow at least seven minutes for Profile alone. |

For a release candidate run the complete automated Editor suite. Once it succeeds, run the independent [standalone build and verification](WINDOWS_DEMO.md).

**Experience** uses two offscreen Win64 game processes. The first logs gameplay checks, menu checks and matched lighting times. The second requires steering 1.05 and master volume 0.95 from the first. See `Saved/Logs/ExperienceReload.log` and the combined console output. `-ExperienceTest -CountyTest` explicitly enables player startup under automation and redirects saves. Normal unattended runs skip the intro. Use [the checklist](WINDOWS_DEMO.md#controller-playtest) for physical button travel, hot-plug events, focus and audio.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyRegression.ps1 -Tier Full
if ($LASTEXITCODE -ne 0) { throw 'Editor regression failed' }
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\PackageDemo.ps1 -Verify
if ($LASTEXITCODE -ne 0) { throw 'Standalone verification failed' }
```

Full enforces the [PL-09](PROJECT_SPEC.md) numerical limits on each warmed offscreen sample using the logged frame count divided by elapsed seconds and the reported p95. Each must reach 60 FPS and stay at or below 20 ms p95. Require three fresh CSV files. Inspect CPU, GPU, total times, settings and the intended presentation display separately. Short has no performance threshold. Complete visual review, manual riding, physical controls and independent validation separately.

## Reading the result

Each invocation prints its path under `Saved/Automation/Regression/<UTC timestamp>-<PID>/`. Keep these local. The runner saves `results.json`, per-check console output and copies of fresh game logs. Paths to fresh CSV, WAV and PNG files point to the usual Saved folders. Subsequent tests can replace those files. Preserve any needed traces before rerunning.

- Check the process exit code and the top-level `status`. Only exit 0 and `Passed` establish success for the selected cases. A failed build aborts the games. An individual failed game leaves other selected checks eligible to run. A missing report or a `Running` state is incomplete.
- Review `revision`, `changes`, target, module hash and build action lines. An up-to-date check ran zero compilation actions. A dirty run includes local work beyond the named commit.
- Each entry in `tests` records status, reason, script options, elapsed seconds, warning lines, measurements and outputs. A skipped entry identifies omitted or aborted coverage. Read the full line for units and context when using extracted numeric fields. Warning counts include engine startup diagnostics.

```powershell
$file = Get-ChildItem .\Saved\Automation\Regression\*\results.json | Sort-Object LastWriteTime -Descending | Select-Object -First 1
$run = Get-Content -Raw -LiteralPath $file.FullName | ConvertFrom-Json
$run.tests | Format-Table id,status,seconds,reason
$run.tests | Where-Object id -like 'County*' | ForEach-Object {
    $_.id
    $_.measurements.line -match 'Timing20|Playback20|landing19'
}
```
