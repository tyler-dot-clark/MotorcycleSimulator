param(
    [switch]$Views,
    [string]$Engine = $env:UE59_ROOT
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 3.0
$root = Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine = Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = Join-Path $root 'MotorcycleSimulator.uproject'
$name = if ($Views) { 'EngineViews' } else { 'EngineTest' }
$log = Join-Path $root "Saved\Logs\$name.log"
$trace = Join-Path $root 'Saved\Automation\EngineBench\Sweep.csv'
[string[]]$options = if ($Views) {
    '-RenderOffscreen', '-windowed', '-ResX=1440', '-ResY=810'
} else {
    '-nullrhi'
}

$started = [DateTime]::UtcNow
& $editor $project -game -EngineBench -EngineTest -unattended -NoLiveCoding -nop4 -nosound -nosplash "-abslog=$log" -benchmark -fps=60 -seconds=30 @options
$status = $LASTEXITCODE
if ((Get-Item -LiteralPath $log).LastWriteTimeUtc -lt $started) { throw "Stale log: $log" }
$results = Select-String -LiteralPath $log -Pattern 'LogTemp: .*EngineTest ' | Select-Object -ExpandProperty Line
$results
if ($status -ne 0 -or !($results -match 'EngineTest PASSED failures=0\b') -or
    (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error:|Ensure condition failed')) {
    throw "Engine verification failed or incomplete. See $log"
}
if ($Views) {
    $images = @(Get-ChildItem (Join-Path $root 'Saved\Screenshots') -Recurse -Filter 'EngineBench*.png' -File |
        Where-Object { $_.LastWriteTimeUtc -ge $started -and $_.Length -gt 0 })
    if (!$images.Count) { throw 'Missing fresh engine bench capture' }
    $images.FullName
}

# Independently reconstruct every completed step from the exported torque terms.
if ((Get-Item -LiteralPath $trace).LastWriteTimeUtc -lt $started) { throw "Stale trace: $trace" }
$rows = @(Import-Csv -LiteralPath $trace)
$hz = 120
$idle = 1350.0
$inertia = 0.055
$rpmPerRadSec = 60 / (2 * [Math]::PI)
$omega = $idle / $rpmPerRadSec
$eventId = 0
$phaseEnd = 5, 7, 10, 16, 17, 24
$cutSteps = 0
$peak = 0.0
$to6000 = $to9000 = $null
$loadedMin = $idle
if ($rows.Count -ne 24 * $hz) { throw "Expected 2880 steps, got $($rows.Count)" }
for ($i = 0; $i -lt $rows.Count; ++$i) {
    $row = $rows[$i]
    if ($i -eq $phaseEnd[$eventId] * $hz) { ++$eventId }
    if ($row.Step -cne "$i" -or $row.ConfigId -cne 'mt07-us-2019-v1' -or $row.Valid -ne '1' -or
        $row.EventSequence -cne "$eventId" -or
        $row.Limiter -notmatch '^[01]$' -or $row.Clamped -ne '0') {
        throw "Invalid identity, sequence or flags at step $i"
    }
    foreach ($field in 'TimeSeconds','Throttle','LoadNm','DriveNm','IdleNm','DragNm','NetNm','OmegaRadSec','Rpm','WheelTorqueNm') {
        $v = [double]::Parse($row.$field, [Globalization.NumberStyles]::Float, [Globalization.CultureInfo]::InvariantCulture)
        if ([double]::IsInfinity($v) -or [double]::IsNaN($v)) { throw "Invalid $field at step $i" }
        $row.$field = $v
    }
    $net = $row.DriveNm + $row.IdleNm - $row.DragNm - $row.LoadNm
    $omega += $net / ($inertia * $hz)
    if ([Math]::Abs($row.TimeSeconds - ($i + 1) / $hz) -gt 0.0001 -or
        [Math]::Abs($net - $row.NetNm) -gt 0.0001 -or
        [Math]::Abs($omega - $row.OmegaRadSec) -gt 0.0001 -or
        [Math]::Abs($omega * $rpmPerRadSec - $row.Rpm) -gt 0.0001 -or
        $row.WheelTorqueNm -ne 0 -or $row.Throttle -lt 0 -or $row.Throttle -gt 1) {
        throw "Neutral torque, speed, input or timing mismatch at step $i"
    }
    $loading = $eventId -eq 4
    if ($row.LoadNm -ne (2 * [int]$loading)) { throw "Incorrect load at step $i" }
    if ($loading) { $loadedMin = [Math]::Min($loadedMin, $row.Rpm) }
    $inputLevel = if ($eventId -eq 1) { ($i + 1 - 5 * $hz) / (2 * $hz) } elseif ($eventId -eq 2) { 1 } else { 0 }
    if ([Math]::Abs($row.Throttle - $inputLevel) -gt 1e-8) { throw "Wrong throttle at step $i" }
    if ($i -lt 5 * $hz -or $i -ge 22 * $hz) {
        if ($row.Throttle -ne 0 -or [Math]::Abs($row.Rpm - $idle) -gt 0.05 * $idle) { throw "Idle out of range at step $i" }
    }
    if ($row.Limiter -eq '1') { ++$cutSteps }
    if ($null -eq $to6000 -and $row.Rpm -ge 6000) { $to6000 = $row.TimeSeconds - 5 }
    if ($null -eq $to9000 -and $row.Rpm -ge 9000) { $to9000 = $row.TimeSeconds - 5 }
    $peak = [Math]::Max($peak, $row.Rpm)
}
'From start of 2 s ramp to 6000 rpm in {0:F4} s and 9000 rpm in {1:F4} s' -f $to6000, $to9000
if ($to6000 -le 0 -or $to9000 -le $to6000 -or $to9000 -gt 2.25) { throw 'Slow or missing throttle response' }
if (!$cutSteps -or $peak -lt 10000 -or $peak -gt 10075 -or $loadedMin -ge $idle -or $rows[-1].Limiter -ne '0') {
    throw "Missing limiter, load response or recovery in $trace"
}
'Verified {0} steps, peak {1:F1} rpm, loaded minimum {2:F1} rpm, final {3:F1} rpm' -f $rows.Count, $peak, $loadedMin, $rows[-1].Rpm
$trace
