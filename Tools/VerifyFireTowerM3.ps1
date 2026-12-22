# One fresh evidence folder per invocation. Never launch on a personal profile.
param([ValidateSet('A','B')][string]$Stage='A', [switch]$SkipBuild, [string]$Engine=$env:UE59_ROOT)
$ErrorActionPreference='Stop'
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$Engine=(Resolve-Path -LiteralPath $Engine).Path
$root=Split-Path -Parent $PSScriptRoot
$scriptPath=Join-Path $PSScriptRoot 'FireTowerM3\stream.py'
$python=(Get-ChildItem (Join-Path $Engine 'Engine\Binaries\ThirdParty\Python3') -Recurse -Filter python.exe |
    Where-Object FullName -Match '\\Win64\\python.exe$' | Select-Object -First 1).FullName
if (!$python) { throw 'Set -Engine to the UE 5.9 installation with bundled Win64 Python.' }
$work=Join-Path $root ('Saved\FireTowerM3\{0:yyyyMMdd-HHmmss}-{1}' -f (Get-Date),$PID)
New-Item -ItemType Directory -Path $work | Out-Null
Write-Host "M3$Stage evidence $work"
Push-Location $work
try {
    $lock=[IO.File]::Open((Join-Path $root 'Saved\MotorcycleSimulator.lock'),'OpenOrCreate','ReadWrite','None')
    try {
        if (Get-Process -Name UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool,MotorcycleSimulator -ErrorAction SilentlyContinue) {
            throw 'Close the existing Unreal session before running the experiment.'
        }
        & $python -B $scriptPath prepare $Engine $Stage
        if ($LASTEXITCODE) { throw 'M2 reference check failed.' }
        if (!$SkipBuild) {
            $build=Join-Path $Engine 'Engine\Build\BatchFiles\Build.bat'
            $project=Join-Path $root 'MotorcycleSimulator.uproject'
            & $build MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=4 |
                Tee-Object -FilePath build.txt
            if ($LASTEXITCODE) { throw "Editor build failed. Inspect $work\build.txt" }
        }
        & $python -B $scriptPath run $Engine $Stage
        if ($LASTEXITCODE) { throw "M3$Stage verification failed. Inspect $work" }
    } finally { $lock.Dispose() }
} finally { Pop-Location }
