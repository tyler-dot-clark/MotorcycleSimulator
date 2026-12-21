param([string]$Engine=$env:UE59_ROOT,[string]$Windows)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$where=Join-Path $root ('Saved\Automation\EveningRoutes\'+[guid]::NewGuid().ToString('N'))
$log=Join-Path $where 'Routes.log'
$dir=$root
$exe=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$prefix='"'+$root+'\MotorcycleSimulator.uproject" -game '
$render='-nullrhi'
if ($Windows) {
    $dir=(Resolve-Path -LiteralPath $Windows).Path
    $exe=Join-Path $dir 'MotorcycleSimulator.exe'
    $prefix=''
    $render='-RenderOffscreen -windowed -dx12 -noraytracing -ResX=1280 -ResY=720'
}
$flags=$prefix+'/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyTest -EveningRoutes '
$flags+='-unattended -NoLiveCoding -nop4 -nosplash -nosound -UseFixedTimeStep -FPS=60 -seconds=160 '
$flags+=$render+' -UserDir="'+$where+'" -abslog="'+$log+'"'
New-Item -ItemType Directory -Path $where | Out-Null
Write-Host "Batched 60 Hz rides from Valley Store. See $log"
$lock=[IO.File]::Open((Join-Path $root 'Saved\MotorcycleSimulator.lock'),'OpenOrCreate','ReadWrite','None')
try {
    $run=Start-Process -FilePath $exe -WorkingDirectory $dir -ArgumentList $flags -WindowStyle Hidden -PassThru -Wait
} finally { $lock.Dispose() }
$lines=[IO.File]::ReadAllLines($log)
$lines -match 'LogTemp: .*EveningRoute |CountyTest (FAILED|PASSED)|: Error:'
if ($run.ExitCode -or !($lines -match 'CountyTest PASSED') -or
    $lines -match ': Error:|Fatal error:|Ensure condition failed|Failed to compile Material') {
    throw "Ride failed. See $log"
}
foreach ($route in 'ABCJD','ABNJD') {
    foreach ($mark in 'enter edge=AB','bridge edge=AB','arrival edge=JD') {
        if (@($lines -match "EveningRoute $route $mark ").Count -ne 1) { throw "Missing $route $mark in $log" }
    }
    if (@($lines -match "EveningRoute $route station ").Count -lt 20) { throw "Incomplete $route in $log" }
}
