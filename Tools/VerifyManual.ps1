param(
    [ValidateSet(30,60,120)][int]$Rate=60,
    [switch]$Views,
    [switch]$Mixer,
    [switch]$WheelRide,
    [switch]$BalanceRide,
    [switch]$Lap,
    [switch]$AudioV2,
    [ValidatePattern('^[A-Za-z0-9_-]{1,64}$')][string]$CompareSession,
    [string]$Engine = $env:UE59_ROOT
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine = Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = Join-Path $root 'MotorcycleSimulator.uproject'
$name = if ($Views) { 'ManualViews' } elseif ($Mixer) { 'ManualMixer' } else { "ManualTest-$Rate" }
if ($Lap) {
    if ($Mixer -or $Views) { throw 'Lap requires fixed-rate mode' }
    $BalanceRide=$true
    $name="BalanceLap-$Rate"
}
if ($BalanceRide) { $WheelRide=$true; $name=$name.Replace('Manual','Balance') }
elseif ($WheelRide) { $name = $name.Replace('Manual','Wheel') }
$log = Join-Path $root "Saved\Logs\$name.log"
$extra = if ($Views -or $Mixer) {
    '-ManualViews','-RenderOffscreen','-windowed','-ResX=1600','-ResY=900','-muteaudio','-AudioMixer'
} else {
    '-benchmark',"-fps=$Rate",'-nullrhi','-nosound'
}
if ($Mixer -and !$Views) { $extra += '-NoCaptures' }
if ($AudioV2) {
    if (!$CompareSession) { throw 'Specify the private comparison session' }
    $extra += '-MT07AudioV2'
}
if ($CompareSession) {
    if ($Views -or $Mixer -or $Lap -or $Rate -ne 60) { throw 'Comparison requires the fixed 60 Hz manual replay' }
    $extra += '-MT07Compare', "-MT07Session=$CompareSession"
}
if ($WheelRide) { $extra += '-WheelRide' }
if ($BalanceRide) { $extra += '-BalanceRide' }
$timeout=65
if ($Lap) { $extra += '-BalanceLap'; $timeout=490 }
$started=Get-Date
& $editor $project /Game/Maps/FlintBend -game -ManualRide -ManualTest -unattended -NoLiveCoding -nop4 -nosplash "-abslog=$log" "-seconds=$timeout" @extra
$status=$LASTEXITCODE
$results=Select-String -LiteralPath $log -Pattern "LogTemp: .*(BalanceTest|WheelTest|ManualTest|EngineVoice)" | Select-Object -ExpandProperty Line
$results
if ($Lap) {
    if ($status -ne 0 -or (Get-Item $log).LastWriteTime -lt $started -or
        !($results -match 'BalanceTest orchard pressure=') -or !($results -match 'BalanceTest lap=1 .*dropped=0') -or
        !($results -match 'ManualTest PASSED failures=0') -or
        (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error:|Ensure condition failed')) {
        throw "Balance lap failed or incomplete. See $log"
    }
    return
}
if ($status -ne 0 -or (Get-Item $log).LastWriteTime -lt $started -or
    !($results -match 'ManualTest PASSED failures=0 loops=2 .*lost=0') -or
    (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error:|Ensure condition failed')) {
    throw "Manual test failed or incomplete. See $log"
}
$csv=Join-Path $root 'Saved\Automation\ManualRide.csv'
$config='mt07-manual-2'
if ($WheelRide) {
    $config='mt07-wheel-1'
    $csv=Join-Path $root 'Saved\Automation\WheelRide.csv'
    if (!$Views -and !$Mixer -and !($results -match 'WheelTest steps=\d+ failures=0')) { throw 'Missing wheel checks' }
}
if ($BalanceRide) {
    $config='mt07-balance-1'
    if (!($results -match 'BalanceTest trail .*hold=0.250')) { throw 'Missing trail brake input check' }
    $csv=Join-Path $root 'Saved\Automation\BalanceRide.csv'
    if (!$Views -and !$Mixer -and !($results -match 'BalanceTest steps=\d+ failures=0')) { throw 'Missing balance checks' }
}
if ((Get-Item $csv).LastWriteTime -lt $started) { throw 'Stale manual trace' }
$rows=Import-Csv $csv
if ($rows.Count -lt 500 -or [int]$rows[-1].step -ne $rows.Count) { throw 'Incomplete trace' }
$counter=$turn=$fall=$reset=$false
foreach ($row in $rows) {
    if ($row.config -cne $config -or $row.contact -ne '0' -or [double]$row.slip_J -lt -0.00001 -or
        [math]::Abs([double]$row.rpm - [double]$row.rad_s*30/[math]::PI) -gt .001) { throw "Invalid trace at $($row.step)" }
    if ($BalanceRide) {
        if ($row.fallen -eq '1') {
            if (!$turn -or $row.running -ne '0' -or [double]$row.speed_m_s -ne 0 -or $row.assist -ne '0.000') { throw 'Unexpected fall' }
            $fall=$true
            continue
        }
        if ($fall -and [double]$row.roll_rad -eq 0 -and [double]$row.bar_rad -eq 0) { $reset=$true }
        if ([double]$row.steer -gt 0 -and [double]$row.assist -gt .99) {
            if ([double]$row.bar_rad -lt -.0001 -and [double]$row.rider_Nm -lt 0) { $counter=$true }
            if ($counter -and [double]$row.roll_rad -gt .04 -and [double]$row.yaw_rad_s -gt .01) { $turn=$true }
        }
    }
    $rearOmega = [double]$row.speed_m_s/.31
    if ($WheelRide) {
        $rearOmega = [double]$row.rear_rad_s
        if ([double]$row.tire_loss_J -lt -.00001 -or [math]::Abs([double]$row.front_load_N + [double]$row.rear_load_N - 265*9.81) -gt .1) {
            throw "Bad tire dissipation or load at $($row.step)"
        }
        foreach ($side in 'front','rear') {
            $fx=[double]$row."${side}_fx_N"
            $fy=[double]$row."${side}_fy_N"
            $limit=[double]$row.mu*[double]$row."${side}_load_N"
            if ($row."${side}_supported" -ne '1' -or [math]::Sqrt($fx*$fx+$fy*$fy) -gt $limit+.1) {
                throw "Invalid $side tire at $($row.step)"
            }
        }
    }
    if ($row.locked -eq '1' -and [math]::Abs([double]$row.rad_s - [double]$row.ratio*$rearOmega) -gt .001) { throw "Gear mismatch at $($row.step)" }
}
if ($BalanceRide -and !$reset) { throw 'Missing countersteer, lean, turn, fall or reset in trace' }
if ($Views) {
    $images=Get-ChildItem "$root\Saved\Screenshots" -Recurse -Filter 'Manual*.png' |
        Where-Object { $_.LastWriteTime -ge $started -and $_.Length -gt 0 }
    foreach ($label in 'Off','Ready','Bite','Second','Stall') {
        if (!($images.Name -like "Manual$label*.png")) { throw "Missing $label view" }
    }
    if ($BalanceRide -and (!($images.Name -like 'ManualLean*.png') -or !($images.Name -like 'ManualFall*.png'))) { throw 'Missing dynamic views' }
    $images.FullName
    if ($BalanceRide -and !($images.Name -like 'ManualTrail*.png')) { throw 'Missing trail braking view' }
    if ($WheelRide -and !($images.Name -like 'ManualBrake*.png')) { throw 'Missing wheel brake view' }
    if ($WheelRide -and !($images.Name -like 'ManualSkid*.png')) { throw 'Missing wheel skid view' }
} elseif (!$Mixer -and (!($results -match 'EngineVoice ok=1') -or (Get-Item "$root\Saved\Automation\EngineVoice.wav").LastWriteTime -lt $started)) {
    throw 'Missing engine audio evidence'
} elseif (!$Mixer -and (Get-Item "$root\Saved\Automation\MT07Preview.wav").LastWriteTime -lt $started) {
    throw 'Missing engine preview'
} elseif (!$Mixer -and (Get-Item "$root\Saved\Automation\MT07Coast.wav").LastWriteTime -lt $started) {
    throw 'Missing in-gear engine braking preview'
} elseif (!$Mixer -and (Get-Item "$root\Saved\Automation\MT07Ignition.wav").LastWriteTime -lt $started) {
    throw 'Missing ignition, idle and shutdown preview'
}
if ($CompareSession -and !($results -match 'EngineVoice A/B .*ignitionIdentical=1')) { throw 'Missing preview comparison' }
"Trace checked $($rows.Count) samples"
