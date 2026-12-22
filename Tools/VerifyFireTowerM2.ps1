# Single local experiment. Never write the control tiles or a personal profile.
param([string]$Engine=$env:UE59_ROOT)
$ErrorActionPreference='Stop'
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$Engine=(Resolve-Path -LiteralPath $Engine).Path
$root=Split-Path -Parent $PSScriptRoot
$tool=Join-Path $PSScriptRoot 'FireTowerM2'
$python=(Get-ChildItem (Join-Path $Engine 'Engine\Binaries\ThirdParty\Python3') -Recurse -Filter python.exe |
    Where-Object FullName -Match '\\Win64\\python.exe$' | Select-Object -First 1).FullName
if (!$python) { throw 'Set -Engine to the UE 5.9 installation with its bundled Win64 Python.' }
$vswhere=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'MSVC x64 build tools required.' }
$envSetup=Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
$work=Join-Path $root ('Saved\FireTowerM2\{0:yyyyMMdd-HHmmss}-{1}' -f (Get-Date),$PID)
New-Item -ItemType Directory -Path $work | Out-Null
Write-Host "M1 evidence $work"
Push-Location $work
try {
    $src=Join-Path $root 'Source\MotorcycleSimulator'
    $cpp=Join-Path $tool 'Split.cpp'
    $compile='call "{0}" >nul && cl /nologo /O2 /EHsc /fp:precise /std:c++17 /I"{1}" "{2}"' -f $envSetup,$src,$cpp
    & cmd.exe /d /c $compile
    if ($LASTEXITCODE) { throw 'QT offline compiler failed.' }
    & $python -B (Join-Path $tool 'compare.py') build $Engine
    if ($LASTEXITCODE) { throw "QT resident build failed. Inspect $work" }
    $regression=Join-Path $PSScriptRoot 'VerifyRegression.ps1'
    & $regression -Only County60,Pitch -Build -Engine $Engine *>&1 | Tee-Object -FilePath regression.txt
    if ($LASTEXITCODE) { throw "Regression failed. Inspect $work\regression.txt" }
    $report=(Select-String -Path regression.txt -Pattern 'Regression report at (.+results.json)' |
        Select-Object -First 1).Matches[0].Groups[1].Value
    Copy-Item -LiteralPath $report -Destination 'regression.json'
    $lock=[IO.File]::Open((Join-Path $root 'Saved\MotorcycleSimulator.lock'),'OpenOrCreate','ReadWrite','None')
    try {
        if (Get-Process -Name UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool,MotorcycleSimulator -ErrorAction SilentlyContinue) {
            throw 'Close the existing Unreal session before running the experiment.'
        }
        & $python -B (Join-Path $tool 'compare.py') ride $Engine
        if ($LASTEXITCODE) { throw "M2 verification failed. Inspect $work" }
    } finally { $lock.Dispose() }
} finally { Pop-Location }
