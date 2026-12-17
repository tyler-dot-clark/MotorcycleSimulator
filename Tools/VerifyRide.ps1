param(
    [ValidateSet(30, 60, 120)][int]$Rate = 60,
    [switch]$Views,
    [string]$Engine = $env:UE59_ROOT
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine = Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = Join-Path $root 'MotorcycleSimulator.uproject'
$mode = if ($Views) { 'RideViews' } else { 'RideTest' }
$log = Join-Path $root "Saved\Logs\$mode-$Rate.log"
$options = if ($Views) {
    '-RenderOffscreen', '-windowed', '-ResX=1440', '-ResY=810', '-seconds=10'
} else {
    '-nullrhi', '-seconds=450'
}

$started = Get-Date
& $editor $project -game -unattended -NoLiveCoding -nop4 -nosound -nosplash "-abslog=$log" -benchmark "-fps=$Rate" "-$mode" @options
$status = $LASTEXITCODE
$results = Select-String -LiteralPath $log -Pattern 'LogTemp: .*RideTest ' | Select-Object -ExpandProperty Line
$results
if ($status -ne 0 -or (Get-Item -LiteralPath $log).LastWriteTime -lt $started -or !($results -match 'RideTest PASSED failures=0') -or
    (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error:|Ensure condition failed')) {
    throw "Verification failed or incomplete. See $log"
}
if ($Views) {
    $images = Get-ChildItem (Join-Path $root 'Saved\Screenshots') -Recurse -Filter '*.png' |
        Where-Object { $_.LastWriteTime -ge $started }
    foreach ($name in 'HelmetCenter', 'HelmetLeft', 'HelmetRight', 'HelmetMoving', 'BikeProfile') {
        if (!($images.Name -like "$name*.png")) { throw "Missing $name capture" }
    }
    $images.FullName
}
