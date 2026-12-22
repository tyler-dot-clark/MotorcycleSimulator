# A frozen trial series shares one editor and game module. Profiles and logs never overlap.
param([Parameter(Mandatory)][ValidateSet('Original','DDrive','DCycle','DViews','DPace','DUp','DDown',
        'EDrive','ECycle','EViews','EPace','EUp','EDown')][string]$Stage,
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Trial,
    [ValidatePattern('^[A-Za-z0-9_-]*$')][string]$Label='',
    [string]$Selection='Saved\FireTowerM6\Ride',[string]$Engine=$env:UE59_ROOT)
$ErrorActionPreference='Stop'
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$root=Split-Path -Parent $PSScriptRoot
$project=Join-Path $root 'MotorcycleSimulator.uproject'
$editor=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor.exe'
$d=Join-Path $root 'Saved\FireTowerM5\Data02'
$base=Join-Path $root 'Saved\FireTowerM6'
$series=Join-Path $base $Trial
$work=Join-Path $series ($Label+$Stage)
New-Item -ItemType Directory -Path $work | Out-Null
$lock=[IO.File]::Open((Join-Path $root 'Saved\MotorcycleSimulator.lock'),'OpenOrCreate','ReadWrite','None')
try {
    if (Get-Process -Name UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool,MotorcycleSimulator -ErrorAction SilentlyContinue) {
        throw 'Close the existing Unreal session before testing.'
    }
    $freeze=Join-Path $series 'freeze.txt'
    function Get-M6Hashes {
        foreach ($exe in $editor,(Join-Path $root 'Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll')) {
            (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash
        }
    }
    $hashes=Get-M6Hashes
    if (!(Test-Path -LiteralPath $freeze)) {
        if ($Stage -ne 'DDrive') {throw 'Freeze with DDrive first'}
        $hashes | Set-Content -LiteralPath $freeze
    }
    if (Compare-Object (Get-Content -LiteralPath $freeze) $hashes) {throw 'Binaries changed. Restart proof.'}
    $hashes | Set-Content -LiteralPath (Join-Path $work 'hashes.txt')
    $flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash -game -NoLiveCoding -FireTowerRide -SkipTitle -FireTowerBlend -CountyTest -unattended -nosound -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.VSync 0,t.MaxFPS 0"'
    $mode='-FireTowerM5="'+$d+'"'
    $expected='FireTowerM5 QTCELL05 QT-WO'
    if ($Stage.StartsWith('E')) {
        $ride=(Resolve-Path -LiteralPath $Selection).Path
        $mode='-FireTowerM6="'+$ride+'"'
        $id=Get-Content -LiteralPath (Join-Path $ride 'Current.txt') -First 1
        $expected="FireTowerM6 generation=$id "
    }
    if ($Stage -eq 'Original') {
        $mode=''
        $expected='FireTowerTest PASSED'
        $flags=$flags.Replace(' -FireTowerBlend','')
    } elseif ($Stage -match '(Up|Down)$') {
        $mode+=' -FireTowerM3Drive -FireTowerM2Check'
        if ($Stage.EndsWith('Down')) {$mode+=' -FireTowerDown'}
    } elseif ($Stage.EndsWith('Views')) {$mode+=' -FireTowerM6Views'}
    else { $mode+=' -FireTowerM5'+$Stage.Substring(1) }
    if ($Stage -ne 'Original' -and !$Stage.EndsWith('Pace')) {$mode+=' -FireTowerM6Scenery'}
    $log=Join-Path $work 'run.log'
    $options='"'+$project+'" '+$flags+' -UserDir="'+$work+'" -abslog="'+$log+'" '+$mode
    $options | Set-Content -LiteralPath (Join-Path $work 'arguments.txt')
    $timer=[Diagnostics.Stopwatch]::StartNew()
    $proc=Start-Process -FilePath $editor -WorkingDirectory $root -ArgumentList $options -WindowStyle Hidden -PassThru
    Write-Host "Running $Trial $Stage $expected"
    $ready=$null
    $peak=0L
    while (!$proc.WaitForExit(200)) {
        $proc.Refresh()
        if (!$proc.HasExited) {$peak=[Math]::Max($peak,$proc.PeakWorkingSet64)}
        if (!$ready -and (Test-Path -LiteralPath $log) -and (Select-String -LiteralPath $log -Pattern 'Ride ready' -Quiet)) {
            $ready=$timer.Elapsed.TotalSeconds
            if ($Stage.EndsWith('Drive')) {
                $gpu=Get-CimInstance -ClassName Win32_PerfFormattedData_GPUPerformanceCounters_GPUProcessMemory -ErrorAction SilentlyContinue |
                    Where-Object {$_.Name -like "pid_$($proc.Id)_*"} | Measure-Object -Property DedicatedUsage -Sum
            }
        }
        if ($timer.Elapsed.TotalSeconds -gt 480) {throw "Timeout. Inspect $log"}
    }
    $body=Get-Content -LiteralPath $log -Raw
    [pscustomobject]@{startupSec=$ready; runSec=$timer.Elapsed.TotalSeconds; dedicatedBytes=$gpu.Sum;
        peakBytes=$peak; generation=$expected; sha256=$hashes} |
        ConvertTo-Json | Set-Content -LiteralPath (Join-Path $work 'trial.json')
    if ((Compare-Object $hashes (Get-M6Hashes)) -or $proc.ExitCode -ne 0 -or $body -notmatch $expected -or
        $body -notmatch 'Ride ready' -or $body -notmatch 'FireTowerTest PASSED checks=\d+ failures=0' -or
        $body -match ': Error:|Fatal error|Ensure condition failed|Unhandled Exception') {throw "Check $log"}
    Select-String -LiteralPath $log -Pattern 'M5Drive movements|M5Cycle PASSED|M5Pace passes|M6Views captures|FireTowerTest PASSED|M3Drive dir=' |
        ForEach-Object { Write-Host $_.Line }
} finally { $lock.Dispose() }
