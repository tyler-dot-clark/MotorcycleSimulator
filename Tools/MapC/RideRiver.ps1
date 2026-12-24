# Prepare the two direct UE game shortcuts. Never start a ride here.
# -CheckOnly verifies inputs and any existing links without writing.
param([string]$Engine=$env:UE59_ROOT, [switch]$CheckOnly)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (!$Engine) {$Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9'}
$editor=(Resolve-Path -LiteralPath "$Engine\Engine\Binaries\Win64\UnrealEditor.exe").Path
$project=(Resolve-Path -LiteralPath "$root\MotorcycleSimulator.uproject").Path
if (!(Test-Path -LiteralPath "$root\Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll" -PathType Leaf)) {
    throw 'Build MotorcycleSimulatorEditor Win64 Development first.'
}
$study="$root\Saved\Land08"
$control="$root\Saved\Land01\R7"
$review="$study\Review"
$rides=[ordered]@{'A - Boathouse Lane - Original'=$control; 'B - Boathouse Lane - Living Landscape'=$review}

# R7 and its independent repeat have the same manifest. The added layers and
# Woods.bin are the only allowed data differences in this opt-in comparison.
if ((Get-FileHash -LiteralPath "$control\Surface.json").Hash -ne
    '812D4681F94265D0C75A82BDB73070202F0C628A90A58EA91B91EFB0053E5FBD') {
    throw 'Expected the original Boathouse R7 manifest.'
}
$original=(Get-Content -LiteralPath "$control\Surface.json" -Raw | ConvertFrom-Json).sha256
$additions=@('Living.bin','Woodland.bin','RiverDetails.json','RiverDetails.txt','RiverAudit.json')
foreach ($folder in $control,$review) {
    $manifest=Get-Content -LiteralPath "$folder\Surface.json" -Raw | ConvertFrom-Json
    $files=@($original.PSObject.Properties.Name)
    if ($folder -eq $review) {$files+=$additions}
    if ($manifest.version -ne 2 -or $manifest.case -ne 'revision' -or
        (Compare-Object $files @($manifest.sha256.PSObject.Properties.Name) -CaseSensitive)) {
        throw "Unexpected Boathouse manifest in $folder"
    }
    foreach ($name in $files) {
        $hash=(Get-FileHash -LiteralPath "$folder\$name" -Algorithm SHA256).Hash
        if ($hash -ne $manifest.sha256.$name) {throw "Stale payload $folder\$name"}
        if ($name -in $additions) {
            if ((Get-Item -LiteralPath "$folder\$name").Length -eq 0) {throw "Empty $name"}
        } elseif ($folder -eq $review) {
            if ($name -eq 'Woods.bin') {
                if ($hash -eq $original.$name) {throw 'The review still uses R7 vegetation.'}
            } elseif ($hash -ne $original.$name) {
                throw "Changed protected R7 data in $name"
            }
        }
    }
}
foreach ($name in $additions) {
    if (Test-Path -LiteralPath "$control\$name") {throw "Unexpected landscape data in R7: $name"}
}
Write-Host 'Verified R7 and Living Landscape payloads.'

# Seed once from the same personal source as SaddleGap/verify.ps1 -Personal.
# Re-running setup after riding must not roll back the comparison settings.
$rideProfile="$root\LocalBuilds\BoathouseLiving"
$first=!(Test-Path -LiteralPath $rideProfile)
$saved=if ($first) {"$root\LocalBuilds\SaddleGap01\Saved"} else {"$rideProfile\Saved"}
$session=(Get-Content -LiteralPath "$saved\EngineAudio\AudioV2Session.txt" -First 1).Trim()
if ($session -notmatch '^[0-9-]{1,64}$') {throw 'Check the local MT-07 session.'}
$bank="EngineAudio\Review\$session\Bank"
$slots=@(Get-Content -LiteralPath "$saved\$bank\v2.csv" | ForEach-Object {($_ -split ',')[0]})
if (!$slots.Count -or ($slots -notmatch '^([1-9]|1[0-9]|2[0-4])$')) {throw 'Invalid MT-07 audio bank.'}
$required=@('County\Graphics.json','County\Player.json','EngineAudio\MT07-v1.wav')
$required+=@($slots+'Shift'+'Lever' | ForEach-Object {"$bank\$_.wav"})
$required+=@('Chassis','ForkLoad','RubberChirp','Soil','SteelLoad','Trunk' | ForEach-Object {"ImpactAudio\$_.wav"})
foreach ($name in $required) {
    if ((Get-Item -LiteralPath "$saved\$name").Length -eq 0) {throw "Empty profile file $name"}
}
if (!$CheckOnly -and $first) {
    $destination="$rideProfile\Saved"
    New-Item -ItemType Directory -Path "$destination\County" | Out-Null
    $items=@('EngineAudio','Tuning','Controllers','MenuMusic','ImpactAudio','FlintEnvironment','Config',
             'County\Graphics.json','County\Player.json')
    $count=0
    foreach ($item in $items) {
        if (!(Test-Path -LiteralPath "$saved\$item")) {continue}
        # Start in the same light and quality as the latest approved E ride.
        $source=$saved
        if ($item -eq 'County\Graphics.json' -and (Test-Path -LiteralPath "$root\LocalBuilds\HymnalMargins\Saved\$item")) {
            $source="$root\LocalBuilds\HymnalMargins\Saved"
        }
        Copy-Item -LiteralPath "$source\$item" -Destination "$destination\$item" -Recurse
        foreach ($file in Get-ChildItem -LiteralPath "$source\$item" -File -Recurse) {
            $relative=$file.FullName.Substring($source.Length+1)
            if ((Get-FileHash -LiteralPath $file.FullName).Hash -ne
                (Get-FileHash -LiteralPath "$destination\$relative").Hash) {
                throw "Profile copy mismatch in $relative"
            }
            $count++
        }
    }
    Write-Host "Verified $count copied profile files."
}

$flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash -game -NoLiveCoding -SkipTitle -fullscreen -MT07AudioV2 -ImpactAudition -FireTowerDown -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0"'
$shell=New-Object -ComObject WScript.Shell
foreach ($ride in $rides.GetEnumerator()) {
    $path=Join-Path $study ($ride.Key+'.lnk')
    $options='"'+$project+'" '+$flags+' -MT07Session='+$session+' -SaddleGap="'+$ride.Value+'" -UserDir="'+$rideProfile+'"'
    if (!(Test-Path -LiteralPath $path)) {
        if ($CheckOnly) {Write-Host "Ready to create $path"; continue}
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
        throw "Unexpected shortcut left untouched at $path"
    }
    Write-Host "Verified $path"
}
