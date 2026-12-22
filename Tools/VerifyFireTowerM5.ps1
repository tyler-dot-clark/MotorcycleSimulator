# Run serialized Development Editor checks with fresh local profiles.
param([string]$Data='Saved\FireTowerM5\Data02',
    [ValidateSet('Build','Regression','Drive','Views','Cycle','M3Up','M3Down','M5Up','M5Down','Control','Pace','All')]
    [string]$Stage='All', [string]$Engine=$env:UE59_ROOT)
$ErrorActionPreference='Stop'
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$root=Split-Path -Parent $PSScriptRoot
$work=Join-Path $root ('Saved\FireTowerM5\{0}-{1:yyyyMMdd-HHmmss}-{2}' -f $Stage,(Get-Date),$PID)
New-Item -ItemType Directory -Path $work | Out-Null
Write-Host "M5 evidence $work"
if ($Stage -ne 'Build' -and $Stage -ne 'Regression') { $Data=(Resolve-Path -LiteralPath $Data).Path }
if ($Stage -in 'All','Regression') {
    & (Join-Path $PSScriptRoot 'VerifyRegression.ps1') -Only County60,Pitch -Engine $Engine -Build:($Stage -eq 'All') *>&1 |
        Tee-Object -FilePath (Join-Path $work 'regression.txt')
    if ($LASTEXITCODE) { throw "Regression failed. See $work" }
    if ($Stage -eq 'Regression') {return}
}
$lock=[IO.File]::Open((Join-Path $root 'Saved\MotorcycleSimulator.lock'),'OpenOrCreate','ReadWrite','None')
try {
    if (Get-Process -Name UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool,MotorcycleSimulator -ErrorAction SilentlyContinue) {
        throw 'Close the existing Unreal session before testing.'
    }
    $project=Join-Path $root 'MotorcycleSimulator.uproject'
    if ($Stage -eq 'Build') {
        & (Join-Path $Engine 'Engine\Build\BatchFiles\Build.bat') MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=4 |
            Tee-Object -FilePath (Join-Path $work 'build.txt')
        if ($LASTEXITCODE) {throw "Editor build failed. See $work"}
        return
    }
    $m3=Join-Path $root 'Saved\FireTowerM2\20261221-210533-16680\A'
    $editor=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor.exe'
    $flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash -game -NoLiveCoding -FireTowerRide -SkipTitle -FireTowerBlend -CountyTest -unattended -nosound -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.VSync 0,t.MaxFPS 0"'
    $steps=if($Stage -eq 'All'){'Cycle','Drive','Views','M3Up','M5Up','M3Down','M5Down','Control','Pace'}else{$Stage}
    foreach ($case in $steps) {
        $folder=Join-Path $work $case
        New-Item -ItemType Directory -Path $folder | Out-Null
        $control=$case -in 'M3Up','M3Down','Control'
        $mode=if ($control) { '-FireTowerM3="'+$m3+'"' } else { '-FireTowerM5="'+$Data+'"' }
        $test=if ($case -like 'M?*Up' -or $case -like 'M?*Down') {'-FireTowerM3Drive -FireTowerM2Check'} elseif ($case -eq 'Control') {'-FireTowerM5Pace'} else {"-FireTowerM5$case"}
        if ($case -like '*Down') { $test+=' -FireTowerDown' }
        $log=Join-Path $folder 'run.log'
        $options='"'+$project+'" '+$flags+' -UserDir="'+$folder+'" -abslog="'+$log+'" '+$mode+' '+$test
        $options | Set-Content -LiteralPath (Join-Path $folder 'arguments.txt')
        Write-Host "Testing $case"
        $proc=Start-Process -FilePath $editor -WorkingDirectory $root -ArgumentList $options -WindowStyle Hidden -PassThru
        if (!$proc.WaitForExit(480000)) {throw "Timed out. Check $log and existing process before continuing."}
        $body=Get-Content -LiteralPath $log -Raw
        $expected=if ($control) {'FireTowerM2 resident QTCELL02'}else{'FireTowerM5 QTCELL05 QT-WO'}
        if ($proc.ExitCode -ne 0 -or $body -notmatch $expected -or $body -notmatch 'Ride ready' -or
            $body -notmatch 'FireTowerTest PASSED checks=\d+ failures=0' -or
            $body -match ': Error:|Fatal error|Ensure condition failed|Unhandled Exception') {
            throw "$case failed. See $log"
        }
        Select-String -Path $log -Pattern 'M5Drive movements|M5Cycle PASSED|M5Pace passes|M5Views captures|FireTowerTest PASSED|M3Drive dir=' |
            ForEach-Object { Write-Host $_.Line }
    }
} finally { $lock.Dispose() }
