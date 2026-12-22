# Personal Development Editor ride. Run once after building and copying the verified tile.
param([string]$EngineRoot = (Join-Path $env:USERPROFILE 'Epic Games\UE_5.9'))
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$project = (Resolve-Path (Join-Path $root 'MotorcycleSimulator.uproject')).Path
$editor = (Resolve-Path (Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe')).Path
$mesh = Join-Path $root 'Saved\FireTowerRide\FireTower.ftm'
if ((Get-FileHash -LiteralPath $mesh).Hash -ne '54A80905609AF770FF2EFA79664759E7CA6B2ABCCD45A41B1EC5F1C88B264F60') {
    throw 'Expected the original Fire-Tower-Smoothed FireTower.ftm'
}
$shell = New-Object -ComObject WScript.Shell
$county = $shell.CreateShortcut((Resolve-Path (Join-Path $root 'Flint County.lnk')).Path)
if ($county.Arguments -notmatch '-UserDir="([^"]+)"') { throw 'Missing personal Flint County profile' }
$original = $Matches[1]
$profileDir = Join-Path $root 'LocalBuilds\FireTower'
$options = $county.Arguments.Replace($original, $profileDir)
$names = @('Fire Tower', 'LocalBuilds\Shortcuts\Fire Tower - Uphill', 'LocalBuilds\Shortcuts\Fire Tower - Downhill')
foreach ($name in $names) {
    if (Test-Path -LiteralPath (Join-Path $root "$name.lnk")) { throw "Preserving existing $name.lnk" }
}
if (!(Test-Path -LiteralPath $profileDir)) {
    $saved = New-Item -ItemType Directory -Path (Join-Path $profileDir 'Saved')
    foreach ($folder in 'EngineAudio','ImpactAudio','FlintEnvironment','MenuMusic','Tuning','Controllers','County') {
        $from = Join-Path $original "Saved\$folder"
        if (Test-Path -LiteralPath $from) {
            Copy-Item -LiteralPath $from -Destination $saved.FullName -Recurse -Exclude 'Visited*'
        }
    }
}
[void][IO.Directory]::CreateDirectory((Join-Path $root 'LocalBuilds\Shortcuts'))
foreach ($name in $names) {
    $link = $shell.CreateShortcut((Join-Path $root "$name.lnk"))
    $link.TargetPath = $editor
    $link.WorkingDirectory = $root
    $link.Arguments = '"'+$project+'" '+$options+' -game -NoLiveCoding -FireTowerRide -SkipTitle'
    if ($name.EndsWith('Downhill')) { $link.Arguments += ' -FireTowerDown' }
    $link.Description = 'Forest Service Road 2 | manual MT-07 | isolated Fire Tower ride'
    $link.Save()
}
