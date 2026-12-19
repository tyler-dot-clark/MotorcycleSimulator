param(
    [ValidateSet(30,60,120)][int]$Rate=60,
    [switch]$Views,
    [switch]$Profile,
    [switch]$Short,
    [switch]$Soak,
    [ValidateSet('High','Performance','Showcase')][string]$Quality='High',
    [string]$Engine=$env:UE59_ROOT,
    [switch]$GoldenHour,
    [switch]$DistanceViews,
    [switch]$Graphics,
    [switch]$TSR,
    [switch]$NoTSR,
    [switch]$ReloadGraphics,
    [switch]$ClassicDynamics,
    [switch]$Road18,
    [switch]$PitchView,
    [switch]$TerrainViews
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$editor=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project=Join-Path $root 'MotorcycleSimulator.uproject'
if (@($Views,$TerrainViews,$DistanceViews,$Profile,$Soak,$Short,$Graphics,$PitchView | Where-Object { $_.IsPresent }).Count -gt 1) { throw 'Select one run type' }
if ($PitchView -and ($ClassicDynamics -or $Road18)) {throw 'Pitch replay requires coupled dynamics'}
$name=if ($Short) { 'CountyShort' } elseif ($Profile) { 'CountyProfile' } elseif ($TerrainViews) { 'CountyTerrainViews' } elseif ($Views) { 'CountyViews' } else { "CountyTest-$Rate" }
if ($Graphics) { $name='CountyGraphicsTest' }
if ($PitchView) { $name='CountyPitch19' }
if ($DistanceViews) { $name='CountyDistanceViews' }
$suffix=if ($Quality -ne 'High') { "-$Quality" } else { '' }
$log=Join-Path $root "Saved\Logs\$name$suffix.log"
$extra=if ($Profile -or $Short) {
    '-CountyProfile','-RenderOffscreen','-windowed','-dx12','-ResX=1920','-ResY=1080','-muteaudio','-AudioMixer','-seconds=500','-noraytracing','-ExecCmds="r.AntiAliasingMethod 2,r.Shadow.Virtual.ResolutionLodBiasDirectional 0,r.Shadow.Virtual.SMRT.RayCountDirectional 4,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.ScreenPercentage 100,r.DynamicRes.OperationMode 0,r.VSync 0,t.MaxFPS 0"'
} elseif ($PitchView) {
    '-PitchView','-benchmark',"-fps=$Rate",'-RenderOffscreen','-windowed','-dx12','-ResX=1920','-ResY=1080','-nosound','-seconds=90','-noraytracing'
} elseif ($DistanceViews -or $Graphics) {
    "-$name",'-RenderOffscreen','-windowed','-dx12','-ResX=1920','-ResY=1080','-muteaudio','-AudioMixer','-seconds=160','-noraytracing','-ExecCmds="r.AntiAliasingMethod 2,r.Shadow.Virtual.ResolutionLodBiasDirectional 0,r.Shadow.Virtual.SMRT.RayCountDirectional 4,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.ScreenPercentage 100,r.DynamicRes.OperationMode 0"'
} elseif ($Views -or $TerrainViews) {
    "-$name",'-RenderOffscreen','-windowed','-ResX=1600','-ResY=900','-muteaudio','-AudioMixer','-seconds=160','-noraytracing','-ExecCmds="r.AntiAliasingMethod 2,r.Shadow.Virtual.ResolutionLodBiasDirectional 0,r.Shadow.Virtual.SMRT.RayCountDirectional 4,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0"'
} else {
    '-benchmark',"-fps=$Rate",'-nullrhi','-nosound','-seconds=160'
}
if ($Soak) { $extra+='-CountySoak' }
if ($Road18) {
    if ($ClassicDynamics) { throw 'Select one comparison mode' }
    $extra+='-Road18'
    $log=$log.Replace('.log','-Road18.log')
}
if ($ClassicDynamics) {
    $extra+='-ClassicDynamics'
    $log=$log.Replace('.log','-Classic.log')
}
if ($Short) { $extra+='-CountyShort' }
if ($suffix) { $extra+="-County$Quality" }
if ($GoldenHour) {
    if ($Quality -ne 'Showcase') {throw 'Golden hour requires Showcase'}
    $extra+='-GoldenHour'
    $log=$log.Replace('.log','-Golden.log')
}
$rendered=$Views -or $Profile -or $Short -or $TerrainViews -or $DistanceViews -or $Graphics -or $PitchView
if ($rendered -and $Quality -ne 'Performance') {
    if ($TSR) { $extra+='-CountyTSR' }
    if ($NoTSR) { $extra+='-CountyNoTSR' }
    # Runtime settings own AA, resolution and shadow sampling. Avoid a deferred command overwriting them.
    $extra=$extra -replace ',r.ScreenPercentage 100,r.DynamicRes.OperationMode 0',''
    $extra=$extra -replace 'r.AntiAliasingMethod 2,r.Shadow.Virtual.ResolutionLodBiasDirectional 0,r.Shadow.Virtual.SMRT.RayCountDirectional 4','r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35'
}
if (($TSR -or $NoTSR) -and (!$rendered -or $Quality -eq 'Performance' -or $Profile)) { throw 'Use a rendered enhanced diagnostic to compare TSR' }
if ($Graphics -and $Quality -ne 'Showcase') { throw 'Use Showcase for the F5 test' }
if ($ReloadGraphics) {
    if (!$Graphics -or !$NoTSR -or $TSR -or $GoldenHour) { throw 'Run -Graphics -Quality Showcase first, then add -NoTSR -ReloadGraphics' }
    $extra+='-CountyReloadGraphics'
}
if ($TSR) { $log=$log.Replace('.log','-TSR.log') }
if ($NoTSR) { $log=$log.Replace('.log','-NoTSR.log') }
$started=Get-Date
& $editor $project /Game/Maps/FlintBend -game -ManualRide -WheelRide -BalanceRide -County -CountyTest -unattended -NoLiveCoding -nop4 -nosplash "-abslog=$log" @extra
$status=$LASTEXITCODE
$results=Select-String -LiteralPath $log -Pattern 'LogTemp: .*County' | Select-Object -ExpandProperty Line
$results
if ($status -ne 0 -or (Get-Item $log).LastWriteTime -lt $started -or
    !($results -match 'CountyTest PASSED') -or !($results -match 'County world') -or
    !($results -match "County graphics $Quality") -or
    ($Quality -ne 'Performance' -and !($results -match 'County cockpit finish=1 lens=1')) -or
    ($Quality -eq 'Showcase' -and $rendered -and !($results -match 'mirrors=live')) -or
    (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error:|Ensure condition failed|Failed to compile Material')) {
    throw "County verification failed. See $log"
}
if ($PitchView) {
    $frames=Get-ChildItem (Join-Path $root 'Saved\Screenshots\WindowsEditor\CountyPitch19*.png') |
        Where-Object { $_.LastWriteTime -ge $started -and $_.Length -gt 0 }
    if (!$frames) { throw 'Missing pitch replay screenshot' }
}
if (!$rendered -and !$ClassicDynamics) {
    if (!$Road18) {
        foreach ($marker in 'Dynamics19 steps=\d+ failures=0','Steering19 sustained front','Steering19 sustained rear','CountyTest controls19 .* caught','CountyTest landing19 .* loaded=1') {
            $hit=Select-String -LiteralPath $log -Pattern "LogTemp: .*$marker"
            if (!$hit) { throw "Missing coupled dynamics evidence for $marker" }
            $hit.Line
        }
    }
    foreach ($marker in 'CountyContact stations=\d+ .*failures=0','Road18 steps=\d+ failures=0','Road18 verticalSweep60mph .*unloaded=0','Steering18 samples=\d+ failures=0') {
        $hit = Select-String -LiteralPath $log -Pattern "LogTemp: .*$marker"
        if (!$hit) { throw "Missing road dynamics evidence for $marker" }
        $hit.Line
    }
}
if ($Short -and !$ClassicDynamics) {
    $frames=Get-ChildItem (Join-Path $root 'Saved\Screenshots\WindowsEditor\CountyRoadTelemetry*.png') |
        Where-Object { $_.LastWriteTime -ge $started -and $_.Length -gt 0 }
    if (!$frames) { throw 'Missing post-profile road telemetry capture' }
}
if ($Quality -eq 'Performance') {
    if ($results -match 'County (root shade|clear sky panorama|Showcase detail)') { throw "Unexpected enhanced assets on Performance" }
} else {
    if ($rendered -and (!($results -match 'County root shade 4096x4096') -or !($results -match 'County clear sky panorama ready'))) {
        throw 'Missing County ground shading or sky'
    }
    if (!($results -match 'County outer forest stands=[1-9]') -or !($results -match 'County upland trees=[1-9]\d* field margin plants=[1-9]')) { throw 'Missing extended forest' }
    if (!($results -match 'County thickets=[1-9]\d* riverbank=[1-9]\d*')) { throw 'Missing planted verges or riverbanks' }
    if ($Quality -eq 'Showcase') {
        $light=if ($GoldenHour) { 'golden' } else { 'day' }
        if ($rendered -and !($results -match 'County rear shadow fill ready')) { throw 'Missing rear view shadow fill' }
        if (!($results -match "County cloud shade active sun=$light") -or !($results -match 'County Showcase understory=[1-9]') -or
            !($results -match 'County pavement seals=[1-9]')) {throw 'Missing County lighting, planting or road surface detail'}
    }
    if ($Quality -eq 'Showcase' -and !($results -match 'County Showcase detail twigs and worn pavement')) { throw 'Missing Showcase detail pass' }
}
if ($Views) {
    if ($Quality -eq 'Showcase') {
        Add-Type -AssemblyName System.Drawing
        $roads=@(Get-ChildItem (Join-Path $root 'Saved\Screenshots\WindowsEditor\CountyRoad*.png') | Where-Object LastWriteTime -ge $started)
        # Inside the two straight-ahead panes at the verification camera's 1600 x 900 framing.
        foreach ($x in 340,1260) {
            $detailed=0
            foreach ($file in $roads) {
                $image=[Drawing.Bitmap]::new($file.FullName)
                try {
                    $values=foreach ($j in 0..14) {
                        foreach ($i in 0..20) {
                            $pixel=$image.GetPixel(($x-50+5*$i),(365+4*$j))
                            [int]$pixel.G
                        }
                    }
                    $range=$values | Measure-Object -Maximum -Minimum
                    if ($range.Maximum-$range.Minimum -le 20) { throw "Nearly flat rear pane x=$x at $($file.Name)" }
                    if ($range.Maximum-$range.Minimum -gt 40) { $detailed++ }
                } finally { $image.Dispose() }
            }
            "Rear pane x=$x has contrast at $detailed of $($roads.Count) stations"
            if ($detailed -lt 8) { throw 'Check mirror sampler and capture' }
        }
    }
    $fresh=@(Get-ChildItem (Join-Path $root 'Saved\Screenshots\WindowsEditor\County*.png') | Where-Object LastWriteTime -ge $started)
    foreach ($prefix in @('CountyAtlas') + @(15..23 | ForEach-Object { "CountyPreview$_" })) {
        if (!($fresh.BaseName -like "$prefix*")) { throw "Missing $prefix" }
    }
    if (@($fresh.BaseName -like 'CountyRoad*').Count -ne 15) { throw 'Expected 15 helmet stations' }
}
if ($Graphics) {
    if (!($results -match 'County graphics controls passed') -or !($results -match 'County benchmark CPU=[1-9].* GPU=[1-9]')) {throw 'Graphics or benchmark regression failed'}
    if ($ReloadGraphics -and !(($results -join ' ') -match 'County graphics loaded local profile.*County graphics fallback to TAA.*County adapter .*TSR=0')) {throw 'Saved TSR fallback missing'}
    foreach ($prefix in 'CountyLightingBefore','CountyGraphicsMenu','CountyLightingAfter') {
        $shots=Get-ChildItem (Join-Path $root "Saved\Screenshots\WindowsEditor\$prefix*.png") | Where-Object LastWriteTime -ge $started
        if (!$shots) {throw "Missing fresh capture $prefix"}
    }
    'Verified F5, saved graphics, benchmark and sky switch'
}
if ($DistanceViews) {
    Add-Type -AssemblyName System.Drawing
    $files=@(Get-ChildItem (Join-Path $root 'Saved\Screenshots\WindowsEditor\CountyDistance_*.png') | Where-Object LastWriteTime -ge $started)
    if ($files.Count -ne 19) { throw 'Missing distance views' }
    foreach ($file in $files) {
        $shot=[Drawing.Image]::FromFile($file.FullName)
        try { if ($shot.Width -ne 1920 -or $shot.Height -ne 1080) { throw "Bad dimensions $file" } }
        finally { $shot.Dispose() }
    }
    "Verified $($files.Count) distance views at 1920x1080"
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
