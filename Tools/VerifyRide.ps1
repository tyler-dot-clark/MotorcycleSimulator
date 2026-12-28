param(
    [ValidateSet(30, 60, 120)][int]$Rate = 60,
    [switch]$Views,
    [switch]$Tuning,
    [switch]$Inputs,
    [switch]$LegacyRide,
    [switch]$ManualRide,
    [switch]$WheelRide,
    [switch]$BalanceRide,
    [switch]$CountyRoad,
    [string]$Engine = $env:UE59_ROOT
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine = Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = Join-Path $root 'MotorcycleSimulator.uproject'
if (($Views -and $Tuning) -or ($Inputs -and $Tuning)) { throw 'Run tuning separately.' }
$mode = if ($Inputs) { 'InputTest' } elseif ($Tuning) { 'TuningTest' } elseif ($Views) { 'RideViews' } else { 'RideTest' }
$marker = if ($Inputs) { 'InputTest' } elseif ($Tuning) { 'TuningTest' } else { 'RideTest' }
if ($ManualRide -and (!$Tuning -or $LegacyRide)) { throw 'Use -ManualRide with -Tuning only.' }
if ($WheelRide -and !$ManualRide) { throw 'Use -WheelRide with -Tuning -ManualRide only.' }
if ($BalanceRide -and !$WheelRide) { throw 'Use -BalanceRide with -Tuning -ManualRide -WheelRide only.' }
$prefix = if ($BalanceRide) { "$mode-Balance" } elseif ($LegacyRide) { "$mode-Legacy" } elseif ($WheelRide) { "$mode-Wheels" } elseif ($ManualRide) { "$mode-Manual" } else { $mode }
if ($CountyRoad) {
    if (!$BalanceRide -or !$Tuning) { throw 'Use -CountyRoad with -Tuning -ManualRide -WheelRide -BalanceRide.' }
    $prefix+='-Road'
}
$log = Join-Path $root "Saved\Logs\$prefix-$Rate.log"
$options = if ($Tuning -or ($Inputs -and $Views)) {
    '-RenderOffscreen', '-windowed', '-ResX=1600', '-ResY=900', '-seconds=30'
} elseif ($Views) {
    '-RenderOffscreen', '-windowed', '-ResX=1920', '-ResY=1080', '-seconds=12'
} else {
    '-nullrhi', '-seconds=450'
}
if ($LegacyRide) { $options += '-LegacyRide' }
if ($ManualRide) { $options += '-ManualRide' }
if ($WheelRide) { $options += '-WheelRide' }
if ($BalanceRide) { $options += '-BalanceRide' }
$map = @()
if ($CountyRoad) {
    $map += '/Game/Maps/FlintBend'
    $options += '-County','-CountyPerformance'
}
if ($Inputs -and $Views) { $options += '-ControllerBench' }
# The headless fixture injects every axis, including neutral and reconnect.
# Live Windows device polling can replace that input between synthetic frames.
if ($Inputs -and !$Views) { $options += '-NoGamepad' }

$started = Get-Date
& $editor $project @map -game -unattended -NoLiveCoding -nop4 -nosound -nosplash "-abslog=$log" -benchmark "-fps=$Rate" "-$mode" @options
$status = $LASTEXITCODE
$results = Select-String -LiteralPath $log -Pattern "LogTemp: .*$marker " | Select-Object -ExpandProperty Line
$results
if ($status -ne 0 -or (Get-Item -LiteralPath $log).LastWriteTime -lt $started -or !($results -match "$marker PASSED failures=0") -or
    (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error:|Ensure condition failed')) {
    throw "Verification failed or incomplete. See $log"
}
if ($Views -or $Tuning) {
    $images = Get-ChildItem (Join-Path $root 'Saved\Screenshots') -Recurse -Filter '*.png' |
        Where-Object { $_.LastWriteTime -ge $started -and $_.Length -gt 0 }
    $captures = if ($Inputs) { 'ControllerBench' } elseif ($Tuning) { 'TuningMenu' } else { 'HelmetCenter', 'HelmetLeft', 'HelmetRight', 'HelmetMoving', 'BikeProfile', 'BikeFront', 'BikeRear' }
    if ($ManualRide) { $captures = @('TuningMenu','TuningClutch','TuningHandling') }
    if ($WheelRide) { $captures += 'TuningWheels' }
    if ($CountyRoad) { $captures += 'TuningRoad' }
    foreach ($name in $captures) {
        if (!($images.Name -like "$name*.png")) { throw "Missing $name capture" }
    }
    $images.FullName
}
