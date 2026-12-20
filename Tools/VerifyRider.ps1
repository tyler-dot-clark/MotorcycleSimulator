# Isolated local comparisons. Run sequentially after a Development build.
param([string]$Engine=$env:UE59_ROOT,[string]$Windows,
    [ValidateSet(30,60,120)][int[]]$Rate=@(30,60,120),
    [switch]$Original,[switch]$Film,[switch]$Crash)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$exe=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$prefix='"'+$root+'\MotorcycleSimulator.uproject" -game '
if ($Windows) {
    $exe=(Resolve-Path "$Windows\MotorcycleSimulator.exe").Path
    $prefix=''
}
$mode=if ($Original) { 'Original' } else { 'New' }
if ($Film) { $mode+='Film'; $Rate=@(30) }
if ($Crash) { $mode='Crash'; $Rate=@(60) }
$base="$root\Saved\RiderExperienceReview"
$session=Join-Path $base ($mode+'-'+(Get-Date -Format yyyyMMdd-HHmmss-fff))
Write-Output "Review $session"
$lock=[IO.File]::Open("$root\Saved\MotorcycleSimulator.lock",'OpenOrCreate','ReadWrite','None')
try {
    foreach ($hz in $Rate) {
        if (Get-Process -Name MotorcycleSimulator,UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool -ErrorAction SilentlyContinue) {
            throw 'Finish other Unreal sessions before verification.'
        }
        $dir="$session\$hz"
        New-Item -ItemType Directory -Path $dir | Out-Null
        $log="$dir\Review.log"
        $check=if($Crash){'CrashReview'}else{'RiderReview'}
        $flags=$prefix+'/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyTest -SkipTitle -CountyShowcase '
        $flags+="-unattended -NoLiveCoding -nop4 -nosplash -nosound -UseFixedTimeStep -FPS=$hz -seconds=160 -$check -RiderHapticsTest "
        $flags+='-UserDir="'+$dir+'" -abslog="'+$log+'" '
        if($Original){$flags+='-OriginalRiderExperience '}
        if($Film){$flags+='-RiderFilm '}
        if($Crash){$flags+='-nullrhi'}
        else {
            $flags+='-RenderOffscreen -windowed -dx12 -noraytracing -ResX=1920 -ResY=1080 '
            $flags+='-ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.VSync 0,t.MaxFPS 0"'
        }
        $run=Start-Process -FilePath $exe -WorkingDirectory $root -ArgumentList $flags -WindowStyle Hidden -Wait -PassThru
        $lines=Get-Content -LiteralPath $log
        $lines -match 'Display: (CrashReview|RiderReview|RiderHapticsTest)|: Error:' | Select-Object -Last 35
        if ($run.ExitCode -or !($lines -match "$check PASSED") -or !($lines -match 'RiderHapticsTest PASSED') -or
            ($lines -match 'Fatal error|: Error:|Ensure condition failed')) { throw "Review failed at $hz Hz. See $log" }
        if($Film -and @(Get-ChildItem $dir -Recurse -Filter 'Rider-*.png').Count -lt 800){throw 'Incomplete film'}
    }
} finally { $lock.Dispose() }
