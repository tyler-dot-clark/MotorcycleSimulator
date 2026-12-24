# Personal Editor A/B only. With no arguments launch Living. -Before selects Edges.
# -CheckOnly validates both bakes without writing. -Shortcuts prepares both direct links.
[CmdletBinding(DefaultParameterSetName='Ride')]
param(
    [Parameter(ParameterSetName='Ride')][switch]$Before,
    [Parameter(ParameterSetName='Check')][switch]$CheckOnly,
    [Parameter(ParameterSetName='Links')][switch]$Shortcuts,
    [string]$Engine=$env:UE59_ROOT
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (!$Engine) {$Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9'}
$editor=(Resolve-Path -LiteralPath "$Engine\Engine\Binaries\Win64\UnrealEditor.exe").Path
$project=(Resolve-Path -LiteralPath "$root\MotorcycleSimulator.uproject").Path
if (!(Test-Path -LiteralPath "$root\Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll" -PathType Leaf)) {
    throw 'Build MotorcycleSimulatorEditor Win64 Development first.'
}

$edges="$root\Saved\Land03\Edges"
$study="$root\Saved\Land04"
$living="$study\Landscape"
# Reuse the published surface pin and both active MapC03 manifest checks.
& "$PSScriptRoot\RideHymnalQuality.ps1" -Engine $Engine -CheckOnly
& "$PSScriptRoot\RideHymnal.ps1" -Data $living -Engine $Engine -CheckOnly
if (Test-Path -LiteralPath "$edges\Living.bin") {throw 'The Edges control contains landscape data.'}
$original=(Get-Content -LiteralPath "$edges\Surface.json" -Raw | ConvertFrom-Json).sha256
$hashes=@{}
foreach ($line in Get-Content -LiteralPath "$living\Living.sha256") {
    if ($line -notmatch '^([a-f0-9]{64})  ([a-z0-9_][a-z0-9_.-]*)$') {throw 'Malformed Living.sha256 entry.'}
    $hash=$Matches[1]
    $name=$Matches[2]
    if ($hashes.ContainsKey($name) -or $name -eq 'Living.sha256' -or
        (Get-FileHash -LiteralPath "$living\$name" -Algorithm SHA256).Hash -ne $hash) {
        throw "Duplicate or altered landscape file $name"
    }
    $hashes[$name]=$hash
}
foreach ($file in Get-ChildItem -LiteralPath $living -File) {
    if ($file.Name -ne 'Living.sha256' -and !$hashes.ContainsKey($file.Name)) {
        throw "Unlisted landscape file $($file.Name)"
    }
}
if (!$hashes['Living.bin'] -or (Get-Item -LiteralPath "$living\Living.bin").Length -eq 0) {
    throw 'Missing Living Landscape payload.'
}
foreach ($property in $original.PSObject.Properties) {
    if ($property.Name -ne 'Woods.bin' -and $hashes[$property.Name] -ne $property.Value) {
        throw "Changed Edges data $($property.Name)"
    }
}

# Seed once from the approved ride. Never point either launch at that profile.
$profile="$root\LocalBuilds\HymnalLiving"
$first=!(Test-Path -LiteralPath $profile)
$saved=if ($first) {"$root\LocalBuilds\HymnalQuality\Saved"} else {"$profile\Saved"}
$session=(Get-Content -LiteralPath "$saved\EngineAudio\AudioV2Session.txt" -First 1).Trim()
if ($session -notmatch '^[0-9-]{1,64}$') {throw 'Check local MT-07 audio session.'}
$bank="EngineAudio\Review\$session\Bank"
$slots=@(Get-Content -LiteralPath "$saved\$bank\v2.csv" | ForEach-Object {($_ -split ',')[0]})
if (!$slots.Count -or ($slots -notmatch '^([1-9]|1[0-9]|2[0-4])$')) {throw 'Check local MT-07 V2 bank.'}
$required=@('County\Graphics.json','County\Player.json','EngineAudio\MT07-v1.wav')
$required+=@($slots+'Shift'+'Lever' | ForEach-Object {"$bank\$_.wav"})
$required+=@('Chassis','ForkLoad','RubberChirp','Soil','SteelLoad','Trunk' | ForEach-Object {"ImpactAudio\$_.wav"})
foreach ($item in $required) {
    if ((Get-Item -LiteralPath "$saved\$item").Length -eq 0) {throw "Empty profile file $item"}
}
Write-Host "Hymnal Lane | Edges and Living data verified | shared profile $profile"
if ($CheckOnly) {return}
if (Get-Process -Name UnrealEditor,UnrealEditor-Cmd,MotorcycleSimulator,UnrealBuildTool -ErrorAction SilentlyContinue) {
    throw 'Finish the current Unreal session first.'
}
if ($first) {
    New-Item -ItemType Directory -Path "$profile\Saved\County" | Out-Null
    foreach ($item in 'EngineAudio','Tuning','Controllers','MenuMusic','ImpactAudio','FlintEnvironment','Config') {
        if (Test-Path -LiteralPath "$saved\$item") {
            Copy-Item -LiteralPath "$saved\$item" -Destination "$profile\Saved" -Recurse
        }
    }
    foreach ($file in 'Graphics.json','Player.json') {
        Copy-Item -LiteralPath "$saved\County\$file" -Destination "$profile\Saved\County"
    }
}
$flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash -game -NoLiveCoding -SkipTitle -fullscreen -MT07AudioV2 -ImpactAudition -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0"'
function Get-HymnalArguments([string]$Data) {
    return '"'+$project+'" '+$flags+' -MT07Session='+$session+' -SaddleGap="'+$Data+'" -UserDir="'+$profile+'"'
}
if ($Shortcuts) {
    $shell=New-Object -ComObject WScript.Shell
    $rides=[ordered]@{'A - Hymnal Lane - Before (Edges)'=$edges;'B - Hymnal Lane - After (Living Landscape)'=$living}
    foreach ($ride in $rides.GetEnumerator()) {
        $path=Join-Path $study ($ride.Key+'.lnk')
        $options=Get-HymnalArguments $ride.Value
        if (!(Test-Path -LiteralPath $path)) {
            $link=$shell.CreateShortcut($path)
            $link.TargetPath=$editor
            $link.WorkingDirectory=$root
            $link.Arguments=$options
            $link.WindowStyle=1
            $link.Description=$ride.Key+' | Manual MT-07 | Close the other ride first.'
            $link.Save()
        }
        $check=$shell.CreateShortcut($path)
        if ($check.TargetPath -ne $editor -or $check.WorkingDirectory -ne $root -or
            $check.WindowStyle -ne 1 -or $check.Arguments -cne $options) {
            throw "Unexpected shortcut. Left untouched at $path"
        }
        Write-Host "Verified $path"
    }
    return
}
$data=if ($Before) {$edges} else {$living}
$options=Get-HymnalArguments $data
$ride=Start-Process -FilePath $editor -ArgumentList $options -WorkingDirectory $root -WindowStyle Normal -PassThru
Write-Host "Hymnal PID $($ride.Id) | $data"
