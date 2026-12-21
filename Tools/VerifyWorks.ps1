# Run one instrumented manual motorcycle at a time with disposable settings.
param([ValidateSet(30,60,120)][int[]]$Rate=@(30,60,120),
    [switch]$Views,[switch]$Night,[switch]$GoldenHour,[string]$Windows,[string]$Engine=$env:UE59_ROOT)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$exe=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$prefix='"'+$root+'\MotorcycleSimulator.uproject" -game '
if ($Windows) {
    $exe=(Resolve-Path (Join-Path $Windows 'MotorcycleSimulator.exe')).Path
    $prefix=''
}
if ($Views) { $Rate=@(60) }
$saved=Join-Path $root 'Saved'
$suite=Join-Path $saved ('Automation\Works\'+[Guid]::NewGuid().ToString('N'))
$lock=[IO.File]::Open((Join-Path $saved 'MotorcycleSimulator.lock'),'OpenOrCreate','ReadWrite','None')
try {
    Write-Host "Motor Works evidence $suite"
    foreach ($hz in $Rate) {
        if (Get-Process -Name UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool,MotorcycleSimulator -ErrorAction SilentlyContinue) {
            throw 'An Unreal session is already active'
        }
        $dir=Join-Path $suite "$hz"
        $null=New-Item -ItemType Directory -Path $dir
        $log=Join-Path $dir 'Works.log'
        $flags=$prefix+'/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyTest -WorksTest -SkipTitle -CountyShowcase '
        $flags+='-unattended -NoLiveCoding -nop4 -nosplash -RenderOffscreen -windowed -dx12 -noraytracing -nosound '
        $flags+="-UseFixedTimeStep -FPS=$hz -ResX=1920 -ResY=1080 -seconds=120 "
        $flags+='-ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.VSync 0,t.MaxFPS 0" '
        $flags+='-UserDir="'+$dir+'" -abslog="'+$log+'"'
        if ($Views) { $flags+=' -WorksViews' }
        if ($GoldenHour) { $flags+=' -GoldenHour' }
        if ($Night) { $flags+=' -WorksNight -AfterDarkHour=22' }
        $run=Start-Process -FilePath $exe -WorkingDirectory $root -ArgumentList $flags -WindowStyle Hidden -Wait -PassThru
        $lines=[IO.File]::ReadAllLines($log)
        $lines -match 'Display: WorksTest|: Error:' | Select-Object -Last 38
        if ($run.ExitCode -or !($lines -match 'WorksTest PASSED checks=') -or
            ($lines -match 'Fatal error|: Error:|Ensure condition failed|WorksTest FAILED')) {
            throw "Motor Works ride failed at $hz Hz. See $log"
        }
        $expected=if ($Night) { 31 } else { 21 }
        if ($Views -and @(Get-ChildItem $dir -Recurse -Filter 'Works-*.png').Count -ne $expected) {
            throw 'Incomplete helmet or overhead shots'
        }
    }
} finally { $lock.Dispose() }
