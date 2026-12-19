param([string]$Engine=$env:UE59_ROOT,[string]$Windows,[switch]$HD)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$project=Join-Path $root 'MotorcycleSimulator.uproject'
$exe=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$dir=$root
$prefix='"'+$project+'" -game'
if ($Windows) {
    $dir=(Resolve-Path -LiteralPath $Windows).Path
    $exe=Join-Path $dir 'MotorcycleSimulator.exe'
    $prefix='-UserDir="'+$root+'\Saved\Automation\Standalone21"'
}
$size=if ($HD) { '-ResX=1920 -ResY=1080' } else { '-ResX=1600 -ResY=900' }
$flags=' /Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -CountyTest -ExperienceTest -unattended -NoLiveCoding -nop4 -nosplash -RenderOffscreen -windowed -dx12 -muteaudio -AudioMixer -seconds=145 -noraytracing -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.VSync 0,t.MaxFPS 0" '
foreach ($pass in 'ExperienceTest','ExperienceReload') {
    $log=Join-Path $root "Saved\Logs\$pass.log"
    $options=$prefix+$flags+$size+' -abslog="'+$log+'"'
    if ($Windows) { $options=$flags+$prefix+' '+$size+' -abslog="'+$log+'"' }
    if ($pass -eq 'ExperienceReload') { $options+=' -ExperienceReload' }
    $start=Get-Date
    $process=Start-Process -FilePath $exe -WorkingDirectory $dir -ArgumentList $options -WindowStyle Hidden -Wait -PassThru
    $lines=[IO.File]::ReadAllLines($log)
    $lines -match 'LogTemp: .*(Ride21|ExperienceTest |EngineVoice local|Flint County title)'
    if ($process.ExitCode -ne 0 -or (Get-Item $log).LastWriteTime -lt $start -or
        !($lines -match 'ExperienceTest PASSED') -or ($lines -match ': Error:|Fatal error:|Ensure condition failed|Failed to compile Material') -or
        ($pass -eq 'ExperienceReload' -and !($lines -match 'ExperienceTest reload steering=1.05 master=0.95'))) {
        throw "Player verification failed. See $log"
    }
}
