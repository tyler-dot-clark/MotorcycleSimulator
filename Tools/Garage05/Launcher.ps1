[CmdletBinding()]
param([string]$EngineRoot = $env:UE59_ROOT)
$ErrorActionPreference = 'Stop'
if (!$EngineRoot) { $EngineRoot = "$HOME\Epic Games\UE_5.9" }
$editor = (Resolve-Path -LiteralPath "$EngineRoot\Engine\Binaries\Win64\UnrealEditor.exe").Path
$root = (Resolve-Path -LiteralPath "$PSScriptRoot\..\..").Path
$bin = "$root\Binaries\Win64"
$exe = "$bin\Garage.exe"
$compiler = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if (!(Test-Path "$bin\UnrealEditor-MotorcycleSimulator.dll")) { throw 'Build MotorcycleSimulatorEditor first' }
& $compiler /nologo /target:winexe /reference:System.Windows.Forms.dll "/out:$exe" "$PSScriptRoot\Garage.cs" "$PSScriptRoot\StartupFocus.cs"
if ($LASTEXITCODE) { throw 'Launcher build failed' }
$options = '"' + $editor + '"'
$check = Start-Process -FilePath $exe -WorkingDirectory $bin -ArgumentList ($options + ' -Verify') -WindowStyle Hidden -Wait -PassThru
if ($check.ExitCode) { throw 'Preflight failed. Close active rides and verify the private inputs using Restore.py.' }
$path = "$root\LATEST - Garage 05.lnk"
$link = (New-Object -ComObject WScript.Shell).CreateShortcut($path)
$link.TargetPath = $exe
$link.WorkingDirectory = $bin
$link.Arguments = $options
$link.Description = 'Garage 05 with Hemingway Town 03 • Start at Motor Works'
$link.Save()
Write-Output $path
