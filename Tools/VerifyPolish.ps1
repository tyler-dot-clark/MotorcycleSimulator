param([string]$Engine=$env:UE59_ROOT,[string]$Windows,[switch]$Fallback,
    [ValidateRange(640,8192)][int]$Width=1920,[ValidateRange(360,4320)][int]$Height=1080)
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
    $prefix=''
}
$flags=' /Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -CountyTest -ExperienceTest -unattended -NoLiveCoding -nop4 -nosplash -RenderOffscreen -windowed -dx12 -muteaudio -AudioMixer -seconds=145 -noraytracing -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.VSync 0,t.MaxFPS 0" '
$user=Join-Path $root "Saved\Automation\Polish\$Width-$([guid]::NewGuid().ToString('N'))"
New-Item -ItemType Directory -Path $user | ForEach-Object FullName
$log="$user\Polish.log"
if ($Fallback) { $flags+=" -NoCountyMirrors -CountyNoTSR " }
$options=$prefix+$flags+" -CountyDaylight -PolishTest -MT07AudioV2 -ForceRes -ResX=$Width -ResY=$Height "+'-UserDir="'+$user+'" -abslog="'+$log+'"'
$p=Start-Process -FilePath $exe -WorkingDirectory $dir -ArgumentList $options -WindowStyle Hidden -Wait -PassThru
$lines=[IO.File]::ReadAllLines($log)
$lines -match 'PolishSettings|PolishCockpit|ExperienceTest |: Error:|Fatal error:'
if ($p.ExitCode -ne 0 -or !($lines -match 'ExperienceTest PASSED') -or !($lines -match 'County benchmark CPU=') -or ($lines -match ': Error:|Fatal error:|Ensure condition failed|Failed to compile Material')) {
    throw "Polish verification failed. See $log"
}
Add-Type -AssemblyName System.Drawing
$shots=Get-ChildItem "$user\Saved\Screenshots" -Filter 'Polish*.png' -Recurse
foreach($shot in $shots) {
    $img=[Drawing.Image]::FromFile($shot.FullName)
    try { if ($img.Width -ne $Width -or $img.Height -ne $Height) { throw "Wrong size for $shot" } }
    finally { $img.Dispose() }
}
if ($shots.Count -ne 33) { throw "Unexpected capture count $($shots.Count)" }
Write-Host "Polish PASSED $Width x $Height with $($shots.Count) captures in $user"
