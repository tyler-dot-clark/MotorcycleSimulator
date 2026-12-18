param(
    [ValidateSet(30,60,120)][int]$Rate=60,
    [switch]$Views,
    [string]$Engine=$env:UE59_ROOT
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$editor=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project=Join-Path $root 'MotorcycleSimulator.uproject'
$name=if ($Views) { 'CountyViews' } else { "CountyTest-$Rate" }
$log=Join-Path $root "Saved\Logs\$name.log"
$extra=if ($Views) {
    '-CountyViews','-RenderOffscreen','-windowed','-ResX=1600','-ResY=900','-muteaudio','-AudioMixer','-seconds=160','-ExecCmds="r.AntiAliasingMethod 2"'
} else {
    '-benchmark',"-fps=$Rate",'-nullrhi','-nosound','-seconds=160'
}
$started=Get-Date
& $editor $project /Game/Maps/FlintBend -game -ManualRide -WheelRide -BalanceRide -County -CountyTest -unattended -NoLiveCoding -nop4 -nosplash "-abslog=$log" @extra
$status=$LASTEXITCODE
$results=Select-String -LiteralPath $log -Pattern 'LogTemp: .*County' | Select-Object -ExpandProperty Line
$results
if ($status -ne 0 -or (Get-Item $log).LastWriteTime -lt $started -or
    !($results -match 'CountyTest PASSED') -or !($results -match 'County world') -or
    (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error:|Ensure condition failed')) {
    throw "County verification failed. See $log"
}
if ($Views) {
    if (@(Get-ChildItem (Join-Path $root 'Saved\Screenshots\WindowsEditor\County*.png') | Where-Object LastWriteTime -ge $started).Count -lt 16) { throw 'Missing views' }
}
