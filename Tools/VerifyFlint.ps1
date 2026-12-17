param(
    [ValidateSet(30,60,120)][int]$Rate = 60,
    [switch]$Views,
    [string]$Engine = $env:UE59_ROOT
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine = Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = Join-Path $root 'MotorcycleSimulator.uproject'
$name = if ($Views) { 'FlintViews' } else { 'FlintTest' }
$log = Join-Path $root "Saved\Logs\$name-$Rate.log"
$extra = if ($Views) {
    '-FlintViews','-RenderOffscreen','-windowed','-ResX=1600','-ResY=900','-seconds=40'
} else {
    '-nullrhi','-seconds=520'
}
$started = Get-Date
& $editor $project /Game/Maps/FlintBend -game -FlintTest -unattended -NoLiveCoding -nop4 -nosound -nosplash "-abslog=$log" -benchmark "-fps=$Rate" @extra
$status = $LASTEXITCODE
$results = Select-String -LiteralPath $log -Pattern "LogTemp: .*Flint" | Select-Object -ExpandProperty Line
$results
if ($status -ne 0 -or (Get-Item -LiteralPath $log).LastWriteTime -lt $started -or
    !($results -match 'FlintTest PASSED failures=0') -or !($results -match 'Flint Bend length=') -or
    (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error:|Ensure condition failed|Failed to compile Material')) {
    throw "Flint Bend verification incomplete. See $log"
}
if ($Views) {
    $images = Get-ChildItem (Join-Path $root 'Saved\Screenshots') -Recurse -Filter 'Flint*.png' |
        Where-Object { $_.LastWriteTime -ge $started -and $_.Length -gt 0 }
    foreach ($label in 'Farm','Bridge','Landing','Homes','Truss','Woods','West') {
        if (!($images.Name -like "Flint$label*.png")) { throw "Missing $label" }
    }
    $images.FullName
}
