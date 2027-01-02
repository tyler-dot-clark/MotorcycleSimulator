# Invoke via DevelopmentStorage Run. The test owns only the temporary profile.
param([Parameter(Mandatory)][string]$Output, [ValidateSet('Menu','Road')][string]$Mode='Menu')
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$editorRoot = if ($env:UE59_ROOT) { $env:UE59_ROOT } else { "$HOME\Epic Games\UE_5.9" }
$editor = "$editorRoot\Engine\Binaries\Win64\UnrealEditor.exe"
$seed = "$root\Saved\Garage05\Player"
$gate = [Threading.Mutex]::new($false,'Local\MotoPerformanceCheck')
if (!$gate.WaitOne(0)) { throw 'Another performance check is active' }
try {
    if (Get-Process UnrealEditor*,MotorcycleSimulator*,UnrealBuildTool*,blender* -ErrorAction Ignore) { throw 'Simulator or editor busy' }
    if (!(Test-Path "$Output\origin.json") -or (Test-Path "$Output\Saved")) { throw 'Expected fresh managed output' }
    $flags = (Get-Content "$root\Saved\Garage05\GarageLaunch.txt" -Raw).Trim()
    if (!$flags.Contains($seed) -or !$flags.Contains("$root\MotorcycleSimulator.uproject") -or !$flags.Contains(' -Town03 ')) { throw 'Unexpected launch setup' }
    $flags = $flags.Replace($seed,$Output).Replace('-fullscreen','-windowed') + ' -abslog="' + $Output + '\run.log" -unattended -RenderOffscreen -NoScreenMessages'
    New-Item -ItemType Directory -Path "$Output\Saved\Automation" | Out-Null
    if ($Mode -eq 'Menu') {
        foreach ($bank in 'EngineAudio','MenuMusic','FlintEnvironment','ImpactAudio') {
            Copy-Item -LiteralPath "$seed\Saved\$bank" -Destination "$Output\Saved" -Recurse
        }
        if ($flags -match ' -RanchStart| -SaddleStart=') { throw 'Motor Works entry overridden' }
        $flags += ' -GarageCheck -GaragePolish -GarageNoCaptures -CheckMotorWorks'
        $expected = 'GarageCheck done errors=0'
    } else {
        $flags += ' -RanchStart -SaddleStart=66696.56702004216'
        $flags = $flags -replace ' -MT07AudioV2| -ImpactAudition| -MT07Session=\S+',''
        $flags += ' -CountyTest -LiveTest -SkipTitle -nosound -SaddleLayer=4 -MapCLand -MapCRegion -SaddleCheck -MapCDrive -MapCRoute=25 -MillTrip=50 -MillLast=54 -GapFast -AfterDarkHour=12 -TerraceProbe -HRProbe'
        $expected = 'FireTowerTest PASSED'
    }
    $gpu = (& nvidia-smi.exe --query-gpu=temperature.gpu --format=csv,noheader,nounits | Select-Object -First 1)
    if ([int]$gpu -gt 84) { throw 'GPU hot before run' }
    $job = Start-Process $editor -ArgumentList $flags -WorkingDirectory $root -WindowStyle Hidden -PassThru
    while (!$job.WaitForExit(2500)) {
        $gpu = (& nvidia-smi.exe --query-gpu=temperature.gpu,clocks_event_reasons.hw_thermal_slowdown --format=csv,noheader,nounits | Select-Object -First 1) -split ', '
        if ([int]$gpu[0] -ge 86 -or $gpu[1] -eq 'Active' -or (Get-PSDrive C).Free -lt 30GB) {
            $job.CloseMainWindow() | Out-Null
            throw 'Resource warning'
        }
    }
    if ($Mode -eq 'Menu' -and !(Select-String "$Output\run.log" -Pattern 'GarageCheck Motor Works road=19 direction=-1' -Quiet)) {
        throw 'Motor Works departure missing'
    }
    if ($job.ExitCode -or !(Select-String "$Output\run.log" -Pattern $expected -Quiet) -or
        !(Select-String "$Output\run.log" -Pattern 'MT07 r09 components=19 triangles=1208499 stance=1375 mm live=1' -Quiet) -or
        (Select-String "$Output\run.log" -Pattern 'LogTemp: Error:|Fatal error:|GPU Crashed' -Quiet)) {
        throw "Failed $Mode regression"
    }
} catch {
    $_ | Out-String | Set-Content "$Output\diagnostic.log"
    throw
} finally {
    $gate.ReleaseMutex()
    $gate.Dispose()
}
