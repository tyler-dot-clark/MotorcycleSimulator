# One isolated, rendered County ride per cadence. The fixed timestep specifies
# game time, not measured wall FPS. Run VerifyRegression -Tier Full for PL09.
param(
    [ValidateSet(30,60,120)][int[]]$Rate=@(30,60,120),
    [string]$Windows,
    [switch]$Shots,
    [string]$Engine=$env:UE59_ROOT
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$exe=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$prefix='"'+$root+'\MotorcycleSimulator.uproject" -game '
if ($Windows) {
    $exe=(Resolve-Path -LiteralPath (Join-Path $Windows 'MotorcycleSimulator.exe')).Path
    $prefix=''
}
$saved=Join-Path $root 'Saved'
$suite=Join-Path $saved ('Automation\QA23\'+[Guid]::NewGuid().ToString('N'))
$null=New-Item -ItemType Directory -Path $suite
$lock=[IO.File]::Open((Join-Path $saved 'MotorcycleSimulator.lock'),'OpenOrCreate','ReadWrite','None')
$reference=@{}
try {
    Write-Host "Live verification $suite"
    foreach ($hz in $Rate) {
        if (Get-Process -Name UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool,MotorcycleSimulator -ErrorAction SilentlyContinue) {
            throw 'An Unreal session or build is already active'
        }
        $dir=Join-Path $suite "$hz"
        $null=New-Item -ItemType Directory -Path $dir
        $log=Join-Path $dir 'QA.log'
        $flags=$prefix+'/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyTest -LiveTest -CountyShowcase '
        $flags+='-unattended -NoLiveCoding -nop4 -nosplash -RenderOffscreen -windowed -dx12 -noraytracing -nosound '
        $flags+="-UseFixedTimeStep -FPS=$hz -ResX=1600 -ResY=900 -seconds=210 "
        $flags+='-ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.VSync 0,t.MaxFPS 0" '
        $flags+='-UserDir="'+$dir+'" -abslog="'+$log+'"'
        if ($Shots) { $flags+=' -LiveShots' }
        $run=Start-Process -FilePath $exe -WorkingDirectory $root -ArgumentList $flags -WindowStyle Hidden -Wait -PassThru
        $lines=[IO.File]::ReadAllLines($log)
        $lines -match 'LiveTest (PASSED|FAILED|phase=)|: Error:' | Select-Object -Last 10
        if ($run.ExitCode -or !($lines -match 'LiveTest PASSED checks=') -or
            ($lines -match 'Fatal error|: Error:|Ensure condition failed|LiveTest FAILED')) {
            throw "Live ride failed at $hz Hz. See $log"
        }
        if ($Shots -and @(Get-ChildItem $dir -Recurse -Filter 'Live23*.png').Count -lt 20) {
            throw "Incomplete screenshot sequence at $hz Hz"
        }
        $points=@{}
        $max=0.
        foreach ($line in $lines) {
            if ($line -match 'LiveTest (\d+) t=(\d+) p=([\d.,-]+).* slide=([\d.]+) impact=([\d.]+)') {
                $id=$Matches[1]+'.'+$Matches[2]
                if ([int]$Matches[1] -notin 2,3,4,7,8,13,14,15,19,31) { continue }
                $values=@($Matches[3].Split(',')) + @($Matches[4],$Matches[5])
                $points[$id]=$values
                if (!$reference.Count) { continue }
                if (!$reference.ContainsKey($id)) { throw "Cadence changed at $id" }
                for ($i=0; $i -lt 5; $i++) {
                    $max=[Math]::Max($max,[Math]::Abs([double]$values[$i]-[double]$reference[$id][$i]))
                }
            }
        }
        if ($points.Count -lt 50 -or ($reference.Count -and $reference.Count -ne $points.Count) -or $max -gt .02) {
            throw "Trace mismatch at $hz Hz. Max delta $max"
        }
        if (!$reference.Count) { $reference=$points }
        Write-Host "$hz Hz matched $($points.Count) fixed samples, maximum component difference $max m or m/s"
    }
} finally {
    $lock.Dispose()
}
