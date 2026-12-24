# Personal Editor comparison. Default C, -Before B. Preflight never writes.
[CmdletBinding(DefaultParameterSetName='Ride')]
param(
    [Parameter(ParameterSetName='Ride')][switch]$Before,
    [Parameter(ParameterSetName='Check')][switch]$CheckOnly,
    [Parameter(ParameterSetName='Links')][switch]$Shortcuts,
    [Parameter(ParameterSetName='Dogwood')][switch]$DogwoodPair,
    [Parameter(ParameterSetName='Margins')][switch]$MarginsPair,
    [string]$Engine=$env:UE59_ROOT
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (!$Engine) {$Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9'}
$editor=(Resolve-Path -LiteralPath "$Engine\Engine\Binaries\Win64\UnrealEditor.exe").Path
$project=(Resolve-Path -LiteralPath "$root\MotorcycleSimulator.uproject").Path
$living="$root\Saved\Land04\Landscape"
$study="$root\Saved\Land05"
$woodland="$study\Woodland"

# A/B controls, pinned pavement, B manifest, editor build and original personal bank.
& "$PSScriptRoot\RideLivingLandscape.ps1" -Engine $Engine -CheckOnly
foreach ($control in "$root\Saved\Land03\Edges",$living) {
    if (Test-Path -LiteralPath "$control\Woodland.bin") {throw "Unexpected woodland data in $control"}
}
& "$PSScriptRoot\RideHymnal.ps1" -Data $woodland -Engine $Engine -CheckOnly
$expected=@{}
foreach ($line in Get-Content -LiteralPath "$living\Living.sha256") {
    $hash,$name=$line -split '  ',2
    $expected[$name]=$hash
}
$expected['Woodland.bin']=$null
$actual=@(Get-ChildItem -LiteralPath $woodland -File | Where-Object Name -ne 'Living.sha256')
if (Compare-Object -ReferenceObject @($expected.Keys) -DifferenceObject @($actual.Name) -CaseSensitive) {
    throw 'Expected the Living file set plus Woodland.bin.'
}
$manifest=foreach ($file in $actual) {
    $name=$file.Name
    $hash=(Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($name -in 'Woods.bin','Surface.json') {
        if ($hash -eq $expected[$name]) {throw "Missing woodland changes in $name"}
    } elseif ($name -ne 'Woodland.bin' -and $hash -ne $expected[$name]) {
        throw "Changed protected file $name"
    }
    "$hash  $name"
}
if (Compare-Object $manifest @(Get-Content -LiteralPath "$woodland\Living.sha256") -CaseSensitive) {
    throw 'Woodland manifest does not match its files.'
}
$reader=[IO.BinaryReader]::new([IO.File]::OpenRead("$woodland\Woodland.bin"))
try {
    if ([Text.Encoding]::ASCII.GetString($reader.ReadBytes(8)) -cne 'LLWOODS1' -or $reader.BaseStream.Length -ne 12) {
        throw 'Missing or unsupported woodland payload.'
    }
    $count=$reader.ReadUInt32()
    if (!$count -or (Get-Item -LiteralPath "$woodland\Woods.bin").Length -ne (12+28*$count)) {
        throw 'Woodland population does not match the marker.'
    }
} finally {$reader.Dispose()}

# Each pair shares an isolated profile seeded once from its control.
$rideProfile="$root\LocalBuilds\HymnalWoodland"
$seed="$root\LocalBuilds\HymnalLiving\Saved"
if ($DogwoodPair) {
    $seed="$rideProfile\Saved"
    $rideProfile="$root\LocalBuilds\HymnalDogwood"
    $study="$root\Saved\Land06"
}
if ($MarginsPair) {
    $seed="$root\LocalBuilds\HymnalDogwood\Saved"
    $rideProfile="$root\LocalBuilds\HymnalMargins"
    $study="$root\Saved\Land07"
    $skin=(Resolve-Path -LiteralPath "$study\RoadSkin.bin").Path
    $reader=[IO.BinaryReader]::new([IO.File]::OpenRead($skin))
    try {
        if ([Text.Encoding]::ASCII.GetString($reader.ReadBytes(8)) -cne 'ROADCUT1') {throw 'Missing road skin header.'}
        $reader.BaseStream.Position=16
        if ((24+44*$reader.ReadUInt32()) -ne $reader.BaseStream.Length) {throw 'Truncated road skin.'}
    } finally {$reader.Dispose()}
}
$first=!(Test-Path -LiteralPath $rideProfile)
$saved=if ($first) {$seed} else {"$rideProfile\Saved"}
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
Write-Host "Hymnal Lane | Living 01 and Woodland 02 verified | shared profile $rideProfile"
if ($CheckOnly) {return}
if (Get-Process -Name UnrealEditor,UnrealEditor-Cmd,MotorcycleSimulator,UnrealBuildTool -ErrorAction SilentlyContinue) {
    throw 'Finish the current Unreal session first.'
}
if ($first) {
    New-Item -ItemType Directory -Path "$rideProfile\Saved\County" | Out-Null
    foreach ($item in 'EngineAudio','Tuning','Controllers','MenuMusic','ImpactAudio','FlintEnvironment','Config') {
        if (Test-Path -LiteralPath "$saved\$item") {
            Copy-Item -LiteralPath "$saved\$item" -Destination "$rideProfile\Saved" -Recurse
        }
    }
    foreach ($file in 'Graphics.json','Player.json') {
        Copy-Item -LiteralPath "$saved\County\$file" -Destination "$rideProfile\Saved\County"
    }
}
$flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash -game -NoLiveCoding -SkipTitle -fullscreen -MT07AudioV2 -ImpactAudition -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0"'
function Get-WoodlandArguments([string]$Data) {
    return '"'+$project+'" '+$flags+' -MT07Session='+$session+' -SaddleGap="'+$Data+'" -UserDir="'+$rideProfile+'"'
}
if ($Shortcuts -or $DogwoodPair -or $MarginsPair) {
    $shell=New-Object -ComObject WScript.Shell
    $rides=[ordered]@{
        'B - Hymnal Lane - Before (Living Landscape 01)'=$living
        'C - Hymnal Lane - After (Woodland 02)'=$woodland
    }
    if ($DogwoodPair) {
        New-Item -ItemType Directory -Path $study -Force | Out-Null
        $candidate='D - Hymnal Lane - Flowering Dogwood'
        $rides=[ordered]@{'C - Hymnal Lane - Woodland 02'=$woodland; $candidate=$woodland}
    }
    if ($MarginsPair) {
        New-Item -ItemType Directory -Path $study -Force | Out-Null
        $candidate='E - Hymnal Lane - Woodland and road edges'
        $rides=[ordered]@{'D - Hymnal Lane - Dogwood control'=$woodland; $candidate=$woodland}
    }
    foreach ($ride in $rides.GetEnumerator()) {
        $path=Join-Path $study ($ride.Key+'.lnk')
        $options=Get-WoodlandArguments $ride.Value
        if ($DogwoodPair -and $ride.Key -eq $candidate) {$options+=' -HymnalDogwood'}
        if ($MarginsPair) {
            $options+=' -HymnalDogwood'
            if ($ride.Key -eq $candidate) {$options+=' -HymnalMargins -RoadSkin="'+$skin+'"'}
        }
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
$data=if ($Before) {$living} else {$woodland}
$options=Get-WoodlandArguments $data
$ride=Start-Process -FilePath $editor -ArgumentList $options -WorkingDirectory $root -WindowStyle Normal -PassThru
Write-Host "Hymnal PID $($ride.Id) | $data"
