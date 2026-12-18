param(
    [ValidateSet(30,60,120)][int]$Rate=60,
    [switch]$Views,
    [switch]$Motion,
    [string]$Engine=$env:UE59_ROOT
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$editor=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project=Join-Path $root 'MotorcycleSimulator.uproject'
if ($Views -and $Motion) { throw 'Choose Views or Motion' }
$name=if ($Motion) { 'ValleyMotion' } elseif ($Views) { 'ValleyViews' } else { "ValleyLap-$Rate" }
$log=Join-Path $root "Saved\Logs\$name.log"
$extra=if ($Views -or $Motion) {
    '-ManualViews','-RenderOffscreen','-windowed','-ResX=1600','-ResY=900','-muteaudio','-AudioMixer','-seconds=110','-ExecCmds="r.AntiAliasingMethod 2"'
} else {
    '-BalanceLap','-benchmark',"-fps=$Rate",'-nullrhi','-nosound','-seconds=850'
}
if ($Motion) { $extra += '-BalanceLap','-NoCaptures' }
$started=Get-Date
& $editor $project /Game/Maps/FlintBend -game -ManualRide -WheelRide -BalanceRide -Valley -ManualTest -unattended -NoLiveCoding -nop4 -nosplash "-abslog=$log" @extra
$status=$LASTEXITCODE
$results=Select-String -LiteralPath $log -Pattern 'LogTemp: .*(Valley|ManualTest|BalanceTest lap=)' | Select-Object -ExpandProperty Line
$results
if ($status -ne 0 -or (Get-Item $log).LastWriteTime -lt $started -or
    !($results -match 'ManualTest PASSED failures=0') -or !($results -match 'Valley length=') -or
    (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error:|Ensure condition failed')) {
    throw "Valley verification failed. See $log"
}
if ($Motion) {
    if (!($results -match "ValleyTest bridge frames=")) { throw "Bridge run incomplete" }
} elseif ($Views) {
    if (@($results -match 'ValleyTest station=').Count -ne 12) { throw 'Missing stops' }
    foreach ($n in 0..10) {
        $pattern='Saved\Screenshots\WindowsEditor\Valley{0:d2}_*.png' -f $n
        if (!(Get-ChildItem (Join-Path $root $pattern) | Where-Object LastWriteTime -ge $started)) { throw "Missing view $n" }
    }
} elseif (!($results -match 'BalanceTest lap=1 .*dropped=0') -or !($results -match 'ValleyTest elevation=')) {
    throw 'Incomplete Valley lap'
}
