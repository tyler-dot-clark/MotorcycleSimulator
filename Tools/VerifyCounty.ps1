param(
    [ValidateSet(30,60,120)][int]$Rate=60,
    [switch]$Views,
    [switch]$Profile,
    [switch]$Short,
    [switch]$Soak,
    [string]$Engine=$env:UE59_ROOT,
    [switch]$TerrainViews
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$editor=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project=Join-Path $root 'MotorcycleSimulator.uproject'
if (@($Views,$TerrainViews,$Profile,$Soak,$Short | Where-Object { $_.IsPresent }).Count -gt 1) { throw 'Select one run type' }
$name=if ($Short) { 'CountyShort' } elseif ($Profile) { 'CountyProfile' } elseif ($TerrainViews) { 'CountyTerrainViews' } elseif ($Views) { 'CountyViews' } else { "CountyTest-$Rate" }
$log=Join-Path $root "Saved\Logs\$name.log"
$extra=if ($Profile -or $Short) {
    '-CountyProfile','-RenderOffscreen','-windowed','-dx12','-ResX=1920','-ResY=1080','-muteaudio','-AudioMixer','-seconds=500','-noraytracing','-ExecCmds="r.AntiAliasingMethod 2,r.Shadow.Virtual.ResolutionLodBiasDirectional 0,r.Shadow.Virtual.SMRT.RayCountDirectional 4,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.ScreenPercentage 100,r.DynamicRes.OperationMode 0,r.VSync 0,t.MaxFPS 0"'
} elseif ($Views -or $TerrainViews) {
    "-$name",'-RenderOffscreen','-windowed','-ResX=1600','-ResY=900','-muteaudio','-AudioMixer','-seconds=160','-noraytracing','-ExecCmds="r.AntiAliasingMethod 2,r.Shadow.Virtual.ResolutionLodBiasDirectional 0,r.Shadow.Virtual.SMRT.RayCountDirectional 4,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0"'
} else {
    '-benchmark',"-fps=$Rate",'-nullrhi','-nosound','-seconds=160'
}
if ($Soak) { $extra+='-CountySoak' }
if ($Short) { $extra+='-CountyShort' }
$started=Get-Date
& $editor $project /Game/Maps/FlintBend -game -ManualRide -WheelRide -BalanceRide -County -CountyTest -unattended -NoLiveCoding -nop4 -nosplash "-abslog=$log" @extra
$status=$LASTEXITCODE
$results=Select-String -LiteralPath $log -Pattern 'LogTemp: .*County' | Select-Object -ExpandProperty Line
$results
if ($status -ne 0 -or (Get-Item $log).LastWriteTime -lt $started -or
    !($results -match 'CountyTest PASSED') -or !($results -match 'County world') -or
    (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error:|Ensure condition failed')) {
    throw "County verification failed. See $log"
}
if ($Views) {
    if (@(Get-ChildItem (Join-Path $root 'Saved\Screenshots\WindowsEditor\County*.png') | Where-Object LastWriteTime -ge $started).Count -lt 21) { throw 'Missing views' }
}
if ($TerrainViews) {
    $captures=@(foreach ($line in $results) {
        if ($line -match 'CountyTest terrain capture (CountyTerrain_[0-9a-f]{12}_[A-Z]{2}_[0-4]) ') { $Matches[1] }
    })
    $groups=@($captures | Sort-Object -Unique | Group-Object { ($_ -split '_')[2] })
    if ($groups.Count -ne 24 -or @($groups | Where-Object Count -ne 5).Count) { throw 'Expected five terrain headings on all 24 roads' }
    Add-Type -AssemblyName System.Drawing
    foreach ($capture in $captures) {
        $shot=Get-Item -LiteralPath (Join-Path $root "Saved\Screenshots\WindowsEditor\$capture.png")
        if ($shot.LastWriteTime -lt $started) { throw "Stale terrain image $shot" }
        $image=[System.Drawing.Image]::FromFile($shot.FullName)
        try {
            if ($image.Width -ne 1600 -or $image.Height -ne 900) { throw "Wrong terrain image size $shot" }
        } finally { $image.Dispose() }
    }
    "Verified $($captures.Count) terrain views at 1600x900 in $($shot.DirectoryName)"
}
