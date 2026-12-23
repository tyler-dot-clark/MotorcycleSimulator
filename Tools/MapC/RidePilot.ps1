# Developer command for an isolated MapC02 ride. Never edits a shortcut or C1 data.
param([string]$Data='Saved\Land01\R7',[string]$Engine=$env:UE59_ROOT,[switch]$CheckOnly)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (!$Engine) {$Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9'}
$editor=(Resolve-Path -LiteralPath "$Engine\Engine\Binaries\Win64\UnrealEditor.exe").Path
if (![IO.Path]::IsPathRooted($Data)) {$Data=Join-Path $root $Data}
$path=(Resolve-Path -LiteralPath $Data).Path
$manifest=Get-Content -Raw -LiteralPath "$path\Surface.json" | ConvertFrom-Json
if ($manifest.version -ne 2 -or $manifest.case -notin 'proposal','revision' -or
    (Get-Content "$path\Route.txt" -First 1) -ne 'MapC02') {throw 'Expected one completed Boathouse bake.'}
foreach ($name in 'Surface.bin','FaceInfo.bin','Address.bin','Cover.bin','Woods.bin','PlaceKeys.txt','SegmentKeys.txt',
    'Roads.txt','Ends.txt','Route.txt','Limits.txt','Junctions.txt','Grid.txt','Pads.txt','Closures.txt','River.txt',
    'Banks.txt','Rails.txt','FarmSites.txt','FieldRows.txt','Access.json','LandAudit.json') {
    if ((Get-FileHash -LiteralPath "$path\$name").Hash -ne $manifest.sha256.$name) {throw "Pilot data changed in $name"}
}
if (!(Select-String -LiteralPath "$path\SegmentKeys.txt" -Quiet -Pattern '^20 20 ')) {
    throw 'Identity-test fixture cannot be used as the review ride.'
}
$source="$root\LocalBuilds\MotorWorksC1\Saved"
$profile="$root\LocalBuilds\Boathouse-$($manifest.case)"
if (!(Test-Path -LiteralPath $profile)) {
    $session=(Get-Content -LiteralPath "$source\EngineAudio\AudioV2Session.txt" -First 1).Trim()
    if ($session -notmatch '^[0-9-]+$') {throw 'Check the local Motor Works audio session.'}
    if (!$CheckOnly) {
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
} else {
    $session=(Get-Content -LiteralPath "$profile\Saved\EngineAudio\AudioV2Session.txt" -First 1).Trim()
    if ($session -notmatch '^[0-9-]+$') {throw 'Check the local Boathouse audio session.'}
}
Write-Host "Boathouse $($manifest.case) | $path | profile $profile"
if ($CheckOnly) { return }
if (Get-Process -Name UnrealEditor,UnrealEditor-Cmd,MotorcycleSimulator -ErrorAction SilentlyContinue) {
    throw 'Another Unreal session is active. Finish that session first.'
}
$log="$profile\Saved\Logs\Pilot-$(Get-Date -Format yyyyMMdd-HHmmss-fff).log"
$flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash -game -NoLiveCoding -SkipTitle -fullscreen -MT07AudioV2 -ImpactAudition -FireTowerDown -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0"'
$options='"'+$root+'\MotorcycleSimulator.uproject" '+$flags+' -MT07Session='+$session+' -SaddleGap="'+$path+'" -UserDir="'+$profile+'" -abslog="'+$log+'"'
$ride=Start-Process -FilePath $editor -ArgumentList $options -WorkingDirectory $root -WindowStyle Normal -PassThru
Write-Host "Pilot PID $($ride.Id) | $log"
