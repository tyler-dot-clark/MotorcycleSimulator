# Developer comparison only. The accepted H5 launch and its saved profile are read-only.
param([switch]$Original, [switch]$CheckOnly, [string]$Engine=$env:UE59_ROOT)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (!$Engine) {$Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9'}
$editor=(Resolve-Path -LiteralPath "$Engine\Engine\Binaries\Win64\UnrealEditor.exe").Path
if ($Original) {
    $path="$root\Saved\Land02\H5"
    $expected='976b74ddf12334f125f96aea2949f20bc4701cb735e2c83f78706f8cedb16ea1'
} else {
    $path="$root\Saved\Land03\Edges"
    $expected='6c2c57a8ba167c1e06fee9ce89f4000c2a76af9d0da72b2e04020fac45212132'
}
# Reuse the existing active MapC03 manifest and dependency checks. Also pin
# the surface so a copied, internally consistent H5 cannot masquerade as B.
& "$PSScriptRoot\RideHymnal.ps1" -Data $path -Engine $Engine -CheckOnly
if ((Get-FileHash -LiteralPath "$path\Surface.bin").Hash -ne $expected) {throw 'Unexpected comparison surface.'}
$profile="$root\LocalBuilds\HymnalQuality"
$source="$root\LocalBuilds\HymnalLaneR2\Saved"
if (!(Test-Path -LiteralPath $source)) {$source="$root\LocalBuilds\MotorWorksC1\Saved"}
$first=!(Test-Path -LiteralPath $profile)
if (!$first) {$source="$profile\Saved"}
$session=(Get-Content -LiteralPath "$source\EngineAudio\AudioV2Session.txt" -First 1).Trim()
if ($session -notmatch '^[0-9-]+$') {throw 'Check local MT-07 audio.'}
foreach ($file in 'Graphics.json','Player.json') {
    if (!(Test-Path -LiteralPath "$source\County\$file")) {throw "Missing $file"}
}
Write-Host "Hymnal comparison | $path | shared A/B profile $profile"
if ($CheckOnly) {return}
if (Get-Process -Name UnrealEditor,UnrealEditor-Cmd,MotorcycleSimulator,UnrealBuildTool -ErrorAction SilentlyContinue) {
    throw 'Finish the current ride or build first.'
}
if ($first) {
    New-Item -ItemType Directory -Path "$profile\Saved\County" | Out-Null
    foreach ($item in 'EngineAudio','Tuning','Controllers','MenuMusic','ImpactAudio','FlintEnvironment','Config') {
        if (Test-Path -LiteralPath "$source\$item") {
            Copy-Item -LiteralPath "$source\$item" -Destination "$profile\Saved" -Recurse
        }
    }
    foreach ($file in 'Graphics.json','Player.json') {
        Copy-Item -LiteralPath "$source\County\$file" -Destination "$profile\Saved\County"
    }
}
$log="$profile\Saved\Logs\Compare-$(Get-Date -Format yyyyMMdd-HHmmss-fff).log"
$flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash -game -NoLiveCoding -SkipTitle -fullscreen -MT07AudioV2 -ImpactAudition -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0"'
$options='"'+$root+'\MotorcycleSimulator.uproject" '+$flags+' -MT07Session='+$session+' -SaddleGap="'+$path+'" -UserDir="'+$profile+'" -abslog="'+$log+'"'
$ride=Start-Process -FilePath $editor -ArgumentList $options -WorkingDirectory $root -WindowStyle Normal -PassThru
Write-Host "Hymnal comparison PID $($ride.Id) | $log"
