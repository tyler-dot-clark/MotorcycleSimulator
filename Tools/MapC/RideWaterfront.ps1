# Personal Development Editor -game comparison. Never edit an existing ride.
param([string]$Engine=$env:UE59_ROOT, [switch]$CheckOnly, [switch]$FramePacing)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (!$Engine) {$Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9'}
$editor=(Resolve-Path -LiteralPath "$Engine\Engine\Binaries\Win64\UnrealEditor.exe").Path
$project=(Resolve-Path -LiteralPath "$root\MotorcycleSimulator.uproject").Path
$study="$root\Saved\Land10"
$data="$study\ReviewBanks"
$manifest=Get-Content -Raw -LiteralPath "$data\Surface.json" | ConvertFrom-Json
foreach ($file in 'Water.txt','Surface.bin','Shore.txt','FaceInfo.bin','Woods.bin','Living.bin') {
    if ((Get-FileHash -LiteralPath "$data\$file").Hash -ne $manifest.sha256.$file) {throw "Stale $file"}
}
foreach ($file in 'Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll','Content\County\M_Waterfront.uasset') {
    if (!(Test-Path -LiteralPath "$root\$file")) {throw "Build $file first"}
}
$seed="$root\LocalBuilds\CanoeCrossing\Saved"
$session=(Get-Content -LiteralPath "$seed\EngineAudio\AudioV2Session.txt" -First 1).Trim()
if ($session -notmatch '^[0-9-]{1,64}$') {throw 'Check local Audio V2 session'}
$flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash -game -NoLiveCoding -SkipTitle -fullscreen -MT07AudioV2 -ImpactAudition -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0"'
$road='-SaddleStart=2609.22659'
$links=$study
if ($FramePacing) {
    # Editor -game only. Keep Python available to the editor, asset tools and commandlets.
    $flags+=' -DisablePython'
    $links="$root\Saved\FramePacing\Rides"
    if (!$CheckOnly -and !(Test-Path -LiteralPath $links)) {
        New-Item -ItemType Directory -Path $links -Force | Out-Null
    }
}
$rides=[ordered]@{
    '1 Motor Works to Canoe Landing'=@(0,'-FireTowerDown')
    '2 Canoe Landing waterfront'=@(0,"$road -ShoreStart")
    '3 Timber creek crossing'=@(0,"$road -CreekStart")
    '4 Golden hour waterfront'=@(1,"$road -ShoreStart")
    '5 Nighttime waterfront'=@(3,"$road -ShoreStart")
}
$shell=New-Object -ComObject WScript.Shell
foreach ($ride in $rides.GetEnumerator()) {
    $light=$ride.Value[0]
    $profile="$root\LocalBuilds\Waterfront$light"
    if ($FramePacing) {
        $seed="$profile\Saved"
        if (!(Test-Path -LiteralPath "$seed\County\Graphics.json")) {throw 'Create the accepted waterfront comparison first.'}
        $profile="$root\LocalBuilds\WaterfrontPacing$light"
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
