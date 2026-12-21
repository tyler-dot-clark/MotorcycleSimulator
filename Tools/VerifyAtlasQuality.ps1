# Run -Audit [-HD] for 27 rendered views or -Endurance [-Quick] for the High ride.
param(
    [switch]$Audit,
    [switch]$HD,
    [switch]$Endurance,
    [switch]$Quick,
    [ValidatePattern('^[A-Za-z0-9][A-Za-z0-9_-]{0,47}\z')][string]$Name,
    [string]$Engine=$env:UE59_ROOT,
    [string]$Windows
)
$ErrorActionPreference='Stop'
if ([bool]$Audit -eq [bool]$Endurance -or ($Quick -and !$Endurance)) {
    throw 'Select -Audit [-HD] or -Endurance [-Quick].'
}
if (!$Name) { $Name=[Guid]::NewGuid().ToString('N') }
if ($Name -match '^(CON|PRN|AUX|NUL|COM[0-9]|LPT[0-9])$') { throw 'Reserved Windows folder name' }
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$exe=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$work=$root
$prefix='"'+$root+'\MotorcycleSimulator.uproject" -game '
$platform='WindowsEditor'
if ($Windows) {
    $work=(Resolve-Path -LiteralPath $Windows).Path
    $exe=Join-Path $work 'MotorcycleSimulator.exe'
    $prefix=''
    $platform='Windows'
}
$saved=Join-Path $root 'Saved'
$dir=Join-Path $saved "Automation\QA221\$Name"
$log=Join-Path $dir 'QA.log'
if ($HD -or $Endurance) { $width=1920; $height=1080 } else { $width=1600; $height=900 }
$limit=if ($Endurance -and !$Quick) { 2200 } else { 180 }
$quality=if ($Audit) { 'Showcase' } else { 'High' }
$flags=$prefix+'/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyTest -AtlasTest '
$flags+='-unattended -NoLiveCoding -nop4 -nosplash -RenderOffscreen -windowed -dx12 -noraytracing -muteaudio -AudioMixer '
$flags+="-ResX=$width -ResY=$height -seconds=$limit "
# CountyProfile selects native scale. Keep atlas anisotropy and sharpening.
# Use VerifyCounty -Profile for the separately comparable PL09 run.
$flags+='-ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.VSync 0,t.MaxFPS 0" '
$flags+='-UserDir="'+$dir+'" -abslog="'+$log+'" '
if ($Audit) { $flags+='-CountyShowcase -AtlasAudit' }
else {
    $flags+='-CountyProfile -AtlasEndurance'
    if ($Quick) { $flags+=' -AtlasQuick' }
}

$null=[IO.Directory]::CreateDirectory($saved)
$lock=[IO.File]::Open((Join-Path $saved 'MotorcycleSimulator.lock'),'OpenOrCreate','ReadWrite','None')
try {
    if (Get-Process -Name UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool,MotorcycleSimulator -ErrorAction SilentlyContinue) {
        throw 'An Unreal session or build is already active'
    }
    # No -Force. Every run needs a fresh profile, log and screenshot directory.
    New-Item -ItemType Directory -Path $dir | Out-Null
    Write-Host "Running $quality ${width}x$height. See $log"
    # For packaged verification include child processes launched by the bootstrapper.
    $run=Start-Process -FilePath $exe -WorkingDirectory $work -ArgumentList $flags -WindowStyle Hidden -PassThru -Wait:([bool]$Windows)
    try {
        $null=$run.Handle
        if (!$run.WaitForExit($limit*1000)) {
            # Only this invocation's offscreen test process may be stopped.
            $run.Kill()
            $run.WaitForExit()
            throw "Exceeded $limit seconds. See $log"
        }
        if ($run.ExitCode -ne 0) { throw "Unreal exited $($run.ExitCode). See $log" }
    } finally { $run.Dispose() }
} finally { $lock.Dispose() }

$lines=[IO.File]::ReadAllLines($log)
$lines -match 'LogTemp: .*(AtlasAudit|QA221|AtlasTest PASSED)|: Error:'
if (!($lines -match "County graphics $quality\b") -or !($lines -match 'AtlasTest PASSED\b') -or
    $lines -match ': Error:|Fatal error:|Ensure condition failed|Failed to compile Material|Missing county atlas') {
    throw "Atlas verification failed. See $log"
}
if ($Endurance) {
    if (!($lines -match 'QA221 PASS\b')) { throw "Missing endurance completion. See $log" }
} else {
    $views=@(foreach ($line in $lines) {
        if ($line -match 'AtlasAudit ([A-Za-z0-9_-]+) ok=1\b') { $Matches[1] }
    })
    $shots=Join-Path $dir "Saved\Screenshots\$platform"
    $files=@(Get-ChildItem -LiteralPath $shots -Filter 'SurveyQA_*.png' -File)
    if (!($lines -match 'AtlasAudit views=27 converged=1\b') -or
        @($views | Sort-Object -Unique).Count -ne 27 -or $files.Count -ne 27) {
        throw "Expected 27 converged views and 27 captures. See $log"
    }
    Add-Type -AssemblyName System.Drawing
    foreach ($file in $files) {
        if ($file.Name -notmatch '^SurveyQA_(.+)_\d+\.png$' -or $views -notcontains $Matches[1]) {
            throw "Unexpected capture $file"
        }
        $views=@($views -ne $Matches[1])
        $image=[Drawing.Image]::FromFile($file.FullName)
        try {
            if ($image.Width -ne $width -or $image.Height -ne $height) { throw "Wrong resolution for $file" }
        } finally { $image.Dispose() }
    }
    Write-Host "Verified 27 atlas captures in $shots"
}
