# Private post-package step. Never stage recordings under Windows or change the personal ride.
[CmdletBinding(SupportsShouldProcess)]
param(
    [Parameter(Mandatory)][string]$Windows,
    [string]$Bank,
    [switch]$Overnight,
    [switch]$AfterDark
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$Windows=(Resolve-Path -LiteralPath $Windows).Path
if ($Overnight) { $AfterDark=$true }
elseif (!$Bank) { throw 'Supply the existing private impact bank.' }
else { $Bank=(Resolve-Path -LiteralPath $Bank).Path }
$exe=(Resolve-Path -LiteralPath "$Windows\MotorcycleSimulator.exe").Path
$active=& "$PSScriptRoot\Get-RideProfile.ps1"
$personal=$active.Directory
$source=Join-Path $personal 'Saved'
$shell=New-Object -ComObject WScript.Shell
$original=$shell.CreateShortcut((Resolve-Path -LiteralPath "$root\Flint County.lnk").Path)
$folder=Join-Path $root 'LocalBuilds\Shortcuts'
$shortcut=Join-Path $folder 'Flint County - Impact Audition.lnk'
$description='MotorcycleSimulator private impact audition'
if ($AfterDark) {
    $shortcut=Join-Path $folder 'Flint County - After Dark.lnk'
    $description='MotorcycleSimulator private After Dark preview'
}
if ($Overnight) {
    $original=$shell.CreateShortcut((Resolve-Path -LiteralPath $shortcut).Path)
    if ($original.Description -ne $description -or $original.Arguments -notmatch '-UserDir="([^"]+)"') {
        throw 'Expected the current After Dark shortcut and profile.'
    }
    $personal=(Resolve-Path -LiteralPath $Matches[1]).Path
    if ((Split-Path -Parent $personal) -ne (Join-Path $root 'LocalBuilds\AfterDark')) { throw 'Unexpected profile location.' }
    $source=Join-Path $personal 'Saved'
    $Bank=Join-Path $source 'ImpactAudio'
    $shortcut=Join-Path $folder 'Flint County - After Dark Overnight.lnk'
    $description='MotorcycleSimulator private After Dark overnight'
}
if ((Test-Path -LiteralPath $shortcut) -and $shell.CreateShortcut($shortcut).Description -ne $description) {
    throw "Unmanaged shortcut already exists at $shortcut"
}

# Match the actual current manual ride and active engine session. Never run the batch launcher.
$id=[IO.File]::ReadAllText("$source\EngineAudio\AudioV2Session.txt").Trim()
if ($id -cnotmatch '^[A-Za-z0-9_-]{1,64}\z') { throw 'Invalid private engine bank ID.' }
$line=Get-Content -LiteralPath "$Windows\FlintCounty.cmd" | Where-Object { $_ -like '"%~dp0MotorcycleSimulator.exe" *' }
if (@($line).Count -ne 1 -or $line -notmatch '^"%~dp0MotorcycleSimulator.exe" (/Game/Maps/FlintBend -ManualRide .+?) %CHECK%$') {
    throw 'Unexpected launch command in the new package.'
}
$ride=$Matches[1]+' -fullscreen'
$audio=" -MT07AudioV2 -MT07Session=$id"
$expectedDescription=if ($Overnight) { 'MotorcycleSimulator private After Dark preview' } else { 'MotorcycleSimulator personal ride - Flint County' }
$suffix=if ($Overnight) { ' -ImpactAudition' } else { $active.Impact }
if ($original.Description -ne $expectedDescription -or
    !(Test-Path -LiteralPath $original.TargetPath -PathType Leaf) -or $original.TargetPath -eq $exe -or
    $original.Arguments -cne ($ride+' -UserDir="'+$personal+'"'+$audio+$suffix)) {
    throw 'Expected a separate package matching the current personal standalone launch settings.'
}

# Copy only active media and player data. Exclude test output, logs and other banks.
$engine="EngineAudio\Review\$id\Bank"
$files=@('EngineAudio\MT07-v1.wav','EngineAudio\AudioV2Session.txt',"$engine\v2.csv",
    "$engine\Shift.wav","$engine\Lever.wav",'FlintEnvironment\River.wav','MenuMusic\FlintCounty-Menu.wav')
$slots=@()
foreach ($row in Get-Content -LiteralPath "$source\$engine\v2.csv") {
    if (!$row) { continue }
    $slot=$row.Split(',')[0]
    if ($slot -notmatch '^([1-9]|1[0-9]|2[0-4])$' -or $slots -contains $slot) { throw 'Invalid V2 slot.' }
    $slots+=$slot
    $files+="$engine\$slot.wav"
}
if (!$slots.Count) { throw 'Empty engine bank.' }
foreach ($file in 'EngineAudio\AudioV2.json','Config\Windows\GameUserSettings.ini') {
    if (Test-Path -LiteralPath "$source\$file" -PathType Leaf) { $files+=$file }
}
foreach ($folder in 'County','Tuning','Controllers') {
    if (!(Test-Path -LiteralPath "$source\$folder" -PathType Container)) { continue }
    foreach ($file in Get-ChildItem -LiteralPath "$source\$folder" -Recurse -File) {
        if ($file.Extension -in '.json','.txt') { $files+=$file.FullName.Substring($source.Length+1) }
    }
}
$copies=@{}
foreach ($relative in $files) { $copies[$relative]="$source\$relative" }
foreach ($name in 'Chassis','ForkLoad','Trunk','SteelLoad','Soil','RubberChirp') {
    $copies["ImpactAudio\$name.wav"]="$Bank\$name.wav"
}
if ($AfterDark) {
    foreach ($cue in 'Crickets','OwlDeep','OwlFarA','OwlFarB') {
        $night=if ($Overnight) { $source } else { "$root\Saved" }
        $copies["FlintEnvironment\Night\$cue.wav"]="$night\FlintEnvironment\Night\$cue.wav"
    }
}
foreach ($file in $copies.Values) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing $file" }
}

# A repeat gets its own save directory, even if testing the same package again.
$group=if ($Overnight) { 'Overnight' } elseif ($AfterDark) { 'AfterDark' } else { 'ImpactAudition' }
$profile=Join-Path "$root\LocalBuilds\$group" (Get-Date -Format yyyyMMdd-HHmmss-fff)
if (!$PSCmdlet.ShouldProcess($profile, "Stage $($copies.Count) private files and create $shortcut")) { return }
New-Item -ItemType Directory -Path $profile | Out-Null
foreach ($relative in $copies.Keys) {
    $dest=Join-Path "$profile\Saved" $relative
    $hash=(Get-FileHash -LiteralPath $copies[$relative]).Hash
    [IO.Directory]::CreateDirectory((Split-Path -Parent $dest)) | Out-Null
    [IO.File]::Copy($copies[$relative],$dest,$false)
    if (!$hash -or (Get-FileHash -LiteralPath $dest).Hash -ne $hash) { throw "Copy mismatch for $relative" }
}
$options=$ride+' -UserDir="'+$profile+'"'+$audio+' -ImpactAudition'
New-Item -ItemType Directory -Path $folder -Force | Out-Null
$link=$shell.CreateShortcut($shortcut)
$link.TargetPath=$exe
$link.WorkingDirectory=$Windows
$link.Arguments=$options
$link.Description=$description
$link.WindowStyle=1
$link.Save()
$check=$shell.CreateShortcut($shortcut)
if ($check.TargetPath -ne $exe -or $check.Arguments -cne $options -or $check.WorkingDirectory -ne $Windows) {
    throw "Shortcut mismatch at $shortcut"
}
Write-Output "Hash checked $($copies.Count) private files including 6 impact layers and $($slots.Count) engine loops."
Write-Output "Profile: $profile"
Write-Output "Shortcut: $shortcut"
