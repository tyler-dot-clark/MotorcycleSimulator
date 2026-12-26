# Personal Development Editor -game comparison. Never edit an existing ride.
param([string]$Engine=$env:UE59_ROOT, [switch]$CheckOnly, [string]$Bake='Yard07',
      [string]$SurfaceSkin)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (!$Engine) {$Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9'}
$editor=(Resolve-Path -LiteralPath "$Engine\Engine\Binaries\Win64\UnrealEditor.exe").Path
$project=(Resolve-Path -LiteralPath "$root\MotorcycleSimulator.uproject").Path
$study="$root\Saved\Land11"
if ($Bake -notmatch '^[A-Za-z0-9_-]+$') {throw 'Expected a single approved bake name'}
$data="$study\$Bake"
$manifest=Get-Content -Raw -LiteralPath "$data\Surface.json" | ConvertFrom-Json
foreach ($property in $manifest.sha256.PSObject.Properties) {
    $file=$property.Name
    if ((Get-FileHash -LiteralPath "$data\$file").Hash -ne $property.Value) {throw "Stale $file"}
}
if (!$manifest.paddles -or !(Test-Path -LiteralPath "$data\Paddles.txt")) {throw 'Expected approved outfitter output'}
foreach ($file in 'Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll','Content\County\M_Waterfront.uasset','Content\County\M_PaintedBoard.uasset') {
    if (!(Test-Path -LiteralPath "$root\$file")) {throw "Build $file first"}
}
$flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash -game -NoLiveCoding -SkipTitle -fullscreen -MT07AudioV2 -ImpactAudition -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0"'
$flags+=' -DisablePython'
$links="$study\Rides"
if ($SurfaceSkin) {
    $skin=(Resolve-Path -LiteralPath $SurfaceSkin).Path
    foreach ($name in 'Kickstand','LandingSeal') {
        if (!(Test-Path -LiteralPath "$root\Content\County\M_$name.uasset")) {throw "Build $name first"}
    }
    $links="$root\Saved\Land12\Rides"
    $flags+=' -PaddlesParking -PaddlesMargins -RoadSkin="'+$skin+'"'
}
if (!$CheckOnly -and !(Test-Path -LiteralPath $links)) {
    New-Item -ItemType Directory -Path $links | Out-Null
}
$rides=[ordered]@{
    '1 Motor Works to Paddles and Bait'=@(0,'-FireTowerDown')
    '2 Return from Canoe Landing'=@(0,'-SaddleStart=2609.22659 -PaddlesReturn')
    '3 Golden hour at the fork'=@(1,'-SaddleStart=1476')
    '4 Night at the fork'=@(3,'-SaddleStart=1476')
}
$shell=New-Object -ComObject WScript.Shell
foreach ($ride in $rides.GetEnumerator()) {
    $light=$ride.Value[0]
    $seed="$root\LocalBuilds\WaterfrontPacing$light\Saved"
    $profile="$root\LocalBuilds\PaddlesBait$light"
    if ($SurfaceSkin) {
        if (Test-Path -LiteralPath "$profile\Saved\County\Player.json") {$seed="$profile\Saved"}
        $profile="$root\LocalBuilds\LandingSurfaces$light"
    }
    $saved="$profile\Saved"
    if (!(Test-Path -LiteralPath $profile) -and !$CheckOnly) {
        New-Item -ItemType Directory -Path "$saved\County" | Out-Null
        foreach ($item in 'County\Player.json','EngineAudio','FlintEnvironment','Tuning','Controllers','MenuMusic','ImpactAudio','Config') {
            if (Test-Path -LiteralPath "$seed\$item") {Copy-Item -LiteralPath "$seed\$item" -Destination "$saved\$item" -Recurse}
        }
        $graphics=Get-Content -Raw -LiteralPath "$seed\County\Graphics.json" | ConvertFrom-Json
        $graphics.light=$light
        $graphics.cycle=0
        $graphics | ConvertTo-Json | Set-Content -Encoding UTF8 -LiteralPath "$saved\County\Graphics.json"
    }
    $session=(Get-Content -LiteralPath "$saved\EngineAudio\AudioV2Session.txt" -First 1).Trim()
    if ($session -notmatch '^[0-9-]{1,64}$') {throw 'Check local Audio V2 session'}
    foreach ($file in 'County\Player.json','County\Graphics.json','EngineAudio\MT07-v1.wav',
        "EngineAudio\Review\$session\Bank\v2.csv",'FlintEnvironment\River.wav') {
        if (!(Test-Path -LiteralPath "$saved\$file")) {throw "Missing $saved\$file"}
    }
    $path=Join-Path $links ($ride.Key+'.lnk')
    $argsLine='"'+$project+'" '+$flags+' -MT07Session='+$session+' -SaddleGap="'+$data+'" -UserDir="'+$profile+'" '+$ride.Value[1]
    $link=$shell.CreateShortcut($path)
    if (!(Test-Path -LiteralPath $path) -and !$CheckOnly) {
        $link.TargetPath=$editor
        $link.WorkingDirectory=$root
        $link.Arguments=$argsLine
        $link.WindowStyle=1
        $link.Description=$ride.Key+' | Manual MT-07 | Exit the other ride first.'
        $link.Save()
    }
    $check=$shell.CreateShortcut($path)
    if ($check.TargetPath -ne $editor -or $check.WorkingDirectory -ne $root -or
        $check.Arguments -cne $argsLine -or $check.WindowStyle -ne 1) {throw "Unexpected or missing $path"}
    Write-Host "Verified $path"
}
