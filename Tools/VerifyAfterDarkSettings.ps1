param([string]$Engine=$env:UE59_ROOT,[string]$Windows)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$exe=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$dir=$root
$prefix='"'+(Join-Path $root 'MotorcycleSimulator.uproject')+'" -game'
if ($Windows) {
    $dir=(Resolve-Path -LiteralPath $Windows).Path
    $exe=Join-Path $dir 'MotorcycleSimulator.exe'
    $prefix=''
}
$user=Join-Path $root "Saved\Automation\AfterDarkSettings\$([guid]::NewGuid().ToString('N'))"
New-Item -ItemType Directory -Path $user | ForEach-Object FullName
$flags=' /Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -CountyTest -ExperienceTest -unattended -NoLiveCoding -nop4 -nosplash -RenderOffscreen -windowed -dx12 -muteaudio -AudioMixer -seconds=90 -noraytracing -ResX=1280 -ResY=720'
$profilePath=Join-Path $user 'Saved\Automation\CountyGraphics.json'
foreach ($pass in @(
    @{Name='Matrix'; Id=0; Save=2},
    @{Name='Sunrise'; Id=2; Save=3},
    @{Name='DayOverride'; Id=0; Save=3; Override='-CountyDaylight'},
    @{Name='GoldenOverride'; Id=1; Save=3; Override='-GoldenHour'},
    @{Name='Night'; Id=3; Save=3}
)) {
    $log=Join-Path $user ($pass.Name+'.log')
    $options=$prefix+$flags+' -UserDir="'+$user+'" -abslog="'+$log+'" -AfterDarkSettings='+$pass.Id
    if ($pass.Name -ne 'Matrix') { $options+=' -CountyReloadGraphics' }
    if ($pass.Override) { $options+=' '+$pass.Override }
    $process=Start-Process -FilePath $exe -WorkingDirectory $dir -ArgumentList $options -WindowStyle Hidden -Wait -PassThru
    $lines=[IO.File]::ReadAllLines($log)
    $lines -match 'AfterDarkSettings |ExperienceTest |: Error:|Fatal error:'
    if ($process.ExitCode -ne 0 -or !($lines -match 'ExperienceTest PASSED') -or !($lines -match "AfterDarkSettings started preset=$($pass.Id)") -or
        ($lines -match ': Error:|Fatal error:|Ensure condition failed|Failed to compile Material')) { throw "Settings test failed. See $log" }
    $saved=Get-Content -LiteralPath $profilePath -Raw | ConvertFrom-Json
    if ($saved.light -ne $pass.Save -or $saved.cycle -ne 1) { throw "Unexpected profile after $($pass.Name). See $profilePath" }
}
Write-Host "After Dark settings PASSED. Evidence at $user"
