# Run from PowerShell. See Docs/REGRESSION.md for coverage, timings and release gates.
[CmdletBinding(DefaultParameterSetName='Tiers')]
param(
    [Parameter(ParameterSetName='Tiers')][string[]]$Tier = 'Smoke',
    [Parameter(ParameterSetName='Cases', Mandatory)][string[]]$Only,
    [switch]$Build,
    [string]$Engine = $env:UE59_ROOT
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\TestArtifacts.ps1"
$root = Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine = Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$saved = Join-Path $root 'Saved'
$started = [DateTime]::UtcNow
$folder = Join-Path $saved ("Automation\Regression\{0:yyyyMMdd-HHmmss-fff}-{1}" -f $started,$PID)
New-Item -ItemType Directory -Path $folder | Out-Null
$summary = Join-Path $folder 'results.json'
$report = [ordered]@{
    status='Running'; startedUtc=$started.ToString('o'); elapsedSeconds=0
    revision=$null; changes=@(); target='MotorcycleSimulatorEditor Win64 Development'; engine=$Engine
    module=$null; tiers=@(); only=@(); output=$folder; tests=@(); error=$null
}

function New-Check($id, $tiers, $suite, $log, $options, $required) {
    [ordered]@{
        id=$id; tiers=$tiers.Split(','); suite=$suite; log=$log; options=$options; required=@($required)
        status='Skipped'; reason='Outside selection'; seconds=0; warnings=@(); measurements=@(); outputs=@(); outputBytes=$null
        storage='Not started'; storageError=$null
    }
}

function Get-Checks {
    New-Check Build Full Build '' @{} 'Result:\s+Succeeded'
    New-Check Input 'Smoke,Core' Ride InputTest-60 @{Inputs=$true} @(
        'InputTest calibration cases=[1-9]', 'InputTest buffer checks=[1-9]', 'InputTest synthetic disconnect .*kill=1',
        'InputTest simulated gamepad after flush .*kill=2 valid=1')
    New-Check Engine Core Engine EngineTest @{} 'EngineTest sweep peakRpm='
    $course = @('RideTest course stage=3','RideTest course stage=4')
    New-Check Assisted Core Ride RideTest-60 @{} $course
    New-Check Legacy Core Ride RideTest-Legacy-60 @{LegacyRide=$true} $course
    New-Check Manual Core Manual ManualTest-60 @{} 'ManualTest model steps=[1-9]'
    New-Check Wheel Core Manual WheelTest-60 @{WheelRide=$true} 'WheelTest steps=[1-9]'
    New-Check Balance Core Manual BalanceTest-60 @{BalanceRide=$true} 'BalanceTest steps=[1-9]'

    $junctions = @('CountyTest ridden turns=120 .*drivenEdges=24\b','CountyTest ridden parking U-turns=6\b')
    $reliability = @('Timing20 rates=5 variable=1','CourseEvaluation checks=[1-9]\d* failed=0','Reliability20 PASSED\b')
    foreach ($hz in 0,30,60,90,120,144) { $reliability += "Playback20 rate=$hz steps=1100 " }
    foreach ($rate in 60,30,120) {
        $tiers = if ($rate -eq 60) { 'Core,Timing' } else { 'Timing' }
        New-Check "County$rate" $tiers County "CountyTest-$rate-Performance" @{Rate=$rate; Quality='Performance'} (
            $junctions + $reliability + "CountyTest ridden turns=120 Hz=$rate\b")
    }
    New-Check Road18 Road County CountyTest-60-Performance-Road18 @{Road18=$true; Quality='Performance'} $junctions
    New-Check Classic Road County CountyTest-60-Classic @{ClassicDynamics=$true} $junctions
    New-Check Flint Road Flint FlintTest-60 @{} 'Flint Bend length='
    New-Check Lap Road Manual BalanceLap-60 @{Lap=$true} 'BalanceTest lap=1'
    New-Check Valley Road Valley ValleyLap-60 @{} 'BalanceTest lap=1'
    New-Check Tour Road County CountyTest-60-Showcase-Golden @{Soak=$true; Quality='Showcase'; GoldenHour=$true} (
        $junctions + 'CountyTest tour legs=48 seconds=')
    New-Check Atlas Full Atlas AtlasTest @{} @('AtlasTest Atlas22Overview','AtlasTest Atlas22Arrival')
    New-Check Travel Full Atlas TravelTest @{Travel=$true} @('TravelTest PASSED visits=15 exits=7 resets=23','TravelTest exit=flint-river-motor-works padM=')
    New-Check Experience Rendered Experience ExperienceTest @{} @(
        'Ride21 menu PASS checks=', 'Ride21 lighting mean wall_ms', 'ExperienceTest moving kmh=', 'ExperienceTest PASSED')
    New-Check Pitch Rendered County CountyPitch19-Showcase-Golden @{PitchView=$true; Quality='Showcase'; GoldenHour=$true} 'CountyTest landing19 .*loaded=1'
    New-Check Short Rendered County CountyShort-Showcase @{Short=$true; Quality='Showcase'} 'CountyTest profile pass=0 frames=[1-9]'
    New-Check Views Full County CountyViews-Showcase @{Views=$true; Quality='Showcase'} 'CountyTest PASSED'
    New-Check Tuning Full Ride TuningTest-Balance-Road-30 @{
        Rate=30; Tuning=$true; ManualRide=$true; WheelRide=$true; BalanceRide=$true; CountyRoad=$true
    } 'TuningTest PASSED'
    New-Check Profile Full County CountyProfile @{Profile=$true} 'CountyTest profile pass=3 frames=[1-9]'
}

function Save-Report {
    $report.elapsedSeconds = [Math]::Round(([DateTime]::UtcNow - $started).TotalSeconds,2)
    $report | ConvertTo-Json -Depth 9 | Set-Content -LiteralPath $summary -Encoding UTF8
}

function Read-Evidence($check, $path) {
    # Keep provider metadata from Get-Content out of Windows PowerShell 5 JSON.
    $lines = [IO.File]::ReadAllLines($path)
    $check.warnings = @($lines -match '\bwarning\b|not a preferred version')
    if ($check.id -eq 'Build') {
        $evidence = $lines
        $check.measurements = @($lines -match '^\s*\[\d+/\d+\]|up to date|Total execution time')
    } else {
        $evidence = @($lines -match 'LogTemp: Display:' -replace '^.*LogTemp: Display: ','')
        # Preserve context and units from the game alongside machine-readable numeric fields.
        $check.measurements = @(foreach ($line in $evidence) {
            $values = @{}
            foreach ($m in [regex]::Matches($line,'\b([A-Za-z]\w*)=(-?\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)')) {
                $values[$m.Groups[1].Value] = [double]::Parse($m.Groups[2].Value,[cultureinfo]::InvariantCulture)
            }
            if ($values.Count) { [ordered]@{line=$line; values=$values} }
        })
        if ($lines -match ': Error:|Fatal error:|Ensure condition failed|Failed to compile Material') {
            throw 'Unreal reported a runtime error or ensure. Inspect the archived game log.'
        }
        if (!$check.measurements.Count -or !($evidence -match 'Test PASSED\b') -or
            ($evidence -match '\bFAILED\b(?![=:]\s*0\b)|failures=[1-9]|=-?(?:inf|nan)\b')) {
            throw 'Missing measurements, missing completion or failing game evidence'
        }
    }
    foreach ($pattern in $check.required) {
        if (!($evidence -match $pattern)) { throw "Missing evidence for $pattern" }
    }
    if ($check.id -in 'Short','Profile') {
        $last = if ($check.id -eq 'Profile') { 3 } else { 0 }
        foreach ($i in 0..$last) {
            $pass = @($check.measurements | Where-Object { $_.line -match "^CountyTest profile pass=$i " })
            if ($pass.Count -ne 1) { throw "Missing or duplicate timing pass $i" }
            $v = $pass[0].values
            $minimum = if ($i) { 120 } else { 60 }
            if ($v.seconds -lt $minimum -or $v.frames -le 0 -or $v.fps -le 0 -or $v.p95ms -le 0) {
                throw "Incomplete profile pass $i"
            }
            if ($i -and ($v.frames/$v.seconds -lt 60 -or $v.p95ms -gt 20)) { throw "PL-09 threshold missed on pass $i" }
        }
    }
}

function Invoke-RegressionCase($check,$since) {
    $id = $check.id
    $console = Join-Path $folder "$id.txt"
    try {
        $path = $console
        if ($id -eq 'Build') {
            $builder = Join-Path $Engine 'Engine\Build\BatchFiles\Build.bat'
            $project = Join-Path $root 'MotorcycleSimulator.uproject'
            & $builder MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=4 *> $console
            if ($LASTEXITCODE -ne 0) { throw "Build exited $LASTEXITCODE" }
        } else {
            $path = Join-Path $saved "Logs\$($check.log).log"
            $scriptPath = Join-Path $PSScriptRoot "Verify$($check.suite).ps1"
            $options = $check.options
            & $scriptPath -Engine $Engine @options *> $console
            if ($LASTEXITCODE -ne 0) { throw "Verification exited $LASTEXITCODE" }
        }
        $check.status = 'Passed'
    } catch {
        $check.status = 'Failed'
        $check.reason = $_.Exception.Message
    }
    try {
        if ((Get-Item -LiteralPath $path).LastWriteTimeUtc -lt $since) { throw "Stale log $path" }
        if ($id -ne 'Build') {
            $archive = Join-Path $folder "$id.log"
            Copy-Item -LiteralPath $path -Destination $archive
        }
        Read-Evidence $check $path
        if ($id -eq 'Profile') {
            $fresh=@(Get-ChildItem -LiteralPath "$saved\Profiling\CSV" -File -Filter '*.csv' |
                Where-Object { $_.LastWriteTimeUtc -ge $since -and $_.Length -gt 0 })
            if ($fresh.Count -ne 3) {throw 'Expected three fresh CSV captures'}
        }
    } catch {
        if ($check.status -ne 'Failed') { $check.reason = $_.Exception.Message }
        $check.status = 'Failed'
    }
}

function Invoke-Check($check) {
    $id=$check.id
    # Fixed-size cases only. Snapshot outside timed passes, never crawl shared files during profiling.
    $estimate=if ($id -in 'Profile','Atlas','Views','Tuning' -or $check.tiers -contains 'Rendered') {384MB} else {64MB}
    $ticket=Start-MotoOutput $folder $estimate "Regression $id" -Regression
    $since=[DateTime]::UtcNow
    $check.status='Running'
    $check.reason=$null
    $check.storage='Pending'
    try {
        Write-Host "Running $id"
        Save-Report
        Invoke-RegressionCase $check $since
    } finally {
        $check.seconds=[Math]::Round(([DateTime]::UtcNow - $since).TotalSeconds,2)
        if ($check.status -eq 'Running') {$check.status='Interrupted'}
        try {
            $inventory=Get-MotoRegressionInventory $ticket
            $check.outputs=$inventory.Paths
            $check.outputBytes=$inventory.Bytes
            if (Get-Process UnrealEditor*,MotorcycleSimulator*,UnrealBuildTool* -ErrorAction SilentlyContinue) {
                throw 'Possible writer still running. Output is a lower bound until reconciled.'
            }
            $check.storage='Measured'
        } catch {
            $check.storage='Incomplete'
            $check.storageError=$_.Exception.Message
        }
        $incomplete=$check.storage -eq 'Incomplete'
        try {
            Complete-MotoOutput $ticket $check.status $check.outputBytes $check.outputBytes -Paths $check.outputs -Incomplete:$incomplete
        } catch {
            $check.storage='Incomplete'
            $check.storageError=$_.Exception.Message
            throw
        } finally {Save-Report}
        if (!$incomplete) {Remove-MotoRegressionSnapshot $ticket}
    }
    if ($incomplete) {throw "Storage inventory incomplete for $id. $($check.storageError)"}
    Write-Host "$id $($check.status) $($check.seconds)s, $($check.warnings.Count) warnings, $($check.outputBytes) bytes. $($check.reason)"
}

$lock = $null
Write-Host "Regression report at $summary"
try {
    $report.tests = @(Get-Checks)
    $report.revision = git -C $root rev-parse --verify HEAD
    if ($LASTEXITCODE -or !$report.revision) { throw 'Cannot identify Git revision' }
    $report.changes = @(git -C $root status --porcelain)
    if ($LASTEXITCODE) { throw 'Cannot identify local changes' }
    Write-Host "$($report.revision) with $($report.changes.Count) changed paths, $($report.target)"
    if ($PSCmdlet.ParameterSetName -eq 'Cases') {
        $report.only = @($Only -split ',')
        $unknown = @($report.only | Where-Object { $_ -notin $report.tests.id -or $_ -eq 'Build' })
    } else {
        $report.tiers = @($Tier -split ',')
        $unknown = @($report.tiers | Where-Object { $_ -notin 'Smoke','Core','Timing','Road','Rendered','Full' })
    }
    if ($unknown.Count) { throw "Unknown selection [$unknown]" }
    $full = 'Full' -in $report.tiers
    $selected = @(foreach ($check in $report.tests) {
        if ($full -or ($Build -and $check.id -eq 'Build') -or $check.id -in $report.only -or
            ($check.tiers | Where-Object { $_ -in $report.tiers })) {
            $check.reason = 'Pending'
            $check
        }
    })
    if (!($selected.id -ne 'Build')) { throw 'No game tests selected' }
    $lock = [IO.File]::Open((Join-Path $saved 'MotorcycleSimulator.lock'),'OpenOrCreate','ReadWrite','None')
    foreach ($check in $selected) {
        if (Get-Process -Name UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool,MotorcycleSimulator -ErrorAction SilentlyContinue) {
            throw 'An Unreal session or build is already active'
        }
        if ($check.id -ne 'Build' -and !$report.module) {
            $dll = Get-Item -LiteralPath (Join-Path $root 'Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll')
            $report.module = [ordered]@{
                path=$dll.FullName; builtUtc=$dll.LastWriteTimeUtc.ToString('o')
                sha256=(Get-FileHash -LiteralPath $dll.FullName).Hash
            }
            $shadeRoot=Join-Path $root 'Source\CountyShade'
            $shade=$null
            if (Test-Path -LiteralPath $shadeRoot) {
                $shade=Get-Item -LiteralPath "$root\Binaries\Win64\UnrealEditor-CountyShade.dll"
                $report.module.countyShadeSha256=(Get-FileHash -LiteralPath $shade.FullName).Hash
            }
            if (!$Build -and !$full) {
                # A private CountyShade implementation can be rebuilt without relinking the game.
                # Shared headers and target rules still have to predate both products.
                $newer = Get-ChildItem -LiteralPath (Join-Path $root 'Source') -Recurse -File |
                    Where-Object {
                        if ($shade -and $_.DirectoryName -eq "$shadeRoot\Private" -and $_.Extension -eq '.cpp') {
                            $_.LastWriteTimeUtc -gt $shade.LastWriteTimeUtc
                        } else {
                            $_.LastWriteTimeUtc -gt $dll.LastWriteTimeUtc -or
                                ($shade -and $_.FullName -notlike "$root\Source\MotorcycleSimulator\*" -and
                                $_.LastWriteTimeUtc -gt $shade.LastWriteTimeUtc)
                        }
                    } | Select-Object -First 1
                if ($newer) { throw "$($newer.Name) newer than the Editor DLL. Repeat with -Build." }
            }
        }
        Invoke-Check $check
        if ($check.id -eq 'Build' -and $check.status -ne 'Passed') { throw 'Build failed. Skipping games.' }
    }
    if ($selected.status -ne 'Passed') { throw 'One or more checks failed' }
    $report.status = 'Passed'
} catch {
    $report.status = 'Failed'
    $report.error = $_.Exception.Message
} finally {
    if ($lock) { $lock.Dispose() }
    foreach ($check in $report.tests) {
        if ($check.reason -eq 'Pending') { $check.reason = 'Aborted' }
    }
    Save-Report
    Write-Host "$($report.status) after $($report.elapsedSeconds)s. See $summary"
}
if ($report.status -ne 'Passed') { throw $report.error }
