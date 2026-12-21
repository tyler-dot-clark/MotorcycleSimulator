# Personal Win64 shortcuts only. Never called by PackageDemo or run during cooking.
param(
    [string]$Windows,
    [string]$Engine=$env:UE59_ROOT,
    [switch]$Verify,
    [string]$AudioV2Session
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Windows) {
    $candidate=Get-ChildItem -LiteralPath "$root\Packaged" -Directory |
        Sort-Object Name -Descending | Where-Object {
            $log=Join-Path $_.FullName 'Audit\Replay.log'
            if (Test-Path -LiteralPath $log) {
                $lines=Get-Content -LiteralPath $log
                ($lines -match 'CountyTest PASSED') -and !($lines -match ': Error:|Ensure condition failed|Fatal error:')
            }
        } | Select-Object -First 1
    if (!$candidate) { throw 'Run Tools\PackageDemo.ps1 -Verify first or specify -Windows.' }
    $Windows=Join-Path $candidate.FullName 'Windows'
}
$Windows=(Resolve-Path -LiteralPath $Windows).Path
$exe=Join-Path $Windows 'MotorcycleSimulator.exe'
$active=& "$PSScriptRoot\Get-RideProfile.ps1"
$local=$active.Directory
$wav=Join-Path $root 'Saved\EngineAudio\MT07-v1.wav'
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Missing $exe" }
if ((Get-Item -LiteralPath $wav).Length -ne 384044) { throw 'Expected the original four-second mono PCM recording.' }
# Keep arguments identical to the audited interactive launcher. Never execute a batch file.
$line=Get-Content -LiteralPath "$Windows\FlintCounty.cmd" | Where-Object { $_ -like '"%~dp0MotorcycleSimulator.exe" *' }
if ($line -notmatch '^"%~dp0MotorcycleSimulator.exe" (/Game/Maps/FlintBend -ManualRide .+?) %CHECK%$') {
    throw 'Unexpected packaged launch command. Review before making shortcuts.'
}
# Older verified packages embedded the fixed replay size in the interactive line.
$ride=($Matches[1] -replace ' -windowed -ResX=1600 -ResY=900\b','')+' -fullscreen'
$privateRide=$ride+' -UserDir="'+$local+'"'
$shell=New-Object -ComObject WScript.Shell
function Set-RideShortcut([string]$Name,[string]$Target,[string]$Options,[string]$Working) {
    $folder=$root
    if ($Name -ne 'Flint County') {
        $folder=Join-Path $root 'LocalBuilds\Shortcuts'
        New-Item -ItemType Directory -Path $folder -Force | Out-Null
    }
    $path=Join-Path $folder "$Name.lnk"
    $link=$shell.CreateShortcut($path)
    $label='MotorcycleSimulator personal ride - '+$Name
    if ((Test-Path -LiteralPath $path) -and $link.Description -ne $label) { throw "Existing shortcut is not managed by this script: $path" }
    $link.TargetPath=$Target
    $link.Arguments=$Options
    $link.WorkingDirectory=$Working
    $link.Description=$label
    $link.WindowStyle=1
    $link.Save()
    $check=$shell.CreateShortcut($path)
    if ($check.TargetPath -ne $Target -or $check.Arguments -cne $Options) { throw "Shortcut mismatch: $path" }
    Write-Host "Ready: $path"
}

# Keep the standalone profile outside the distributable Windows folder, across package revisions.
$save=Join-Path $local 'Saved'
if (!(Test-Path -LiteralPath $save)) {
    New-Item -ItemType Directory -Path $save -Force | Out-Null
    foreach ($folder in 'County','Tuning','Controllers') {
        $prior=Join-Path $Windows "MotorcycleSimulator\Saved\$folder"
        if (Test-Path -LiteralPath $prior -PathType Container) {
            Copy-Item -LiteralPath $prior -Destination $save -Recurse
        }
    }
}
function Copy-PrivateAudio([string]$Source,[string]$Destination) {
    if (!(Test-Path -LiteralPath $Destination)) { [IO.File]::Copy($Source,$Destination,$false) }
    if ((Get-FileHash -LiteralPath $Source).Hash -ne (Get-FileHash -LiteralPath $Destination).Hash) {
        throw "Different private file already present. Use a fresh bank ID or check the existing file: $Destination"
    }
}
$audio=Join-Path $save 'EngineAudio'
New-Item -ItemType Directory -Path $audio -Force | Out-Null
Copy-PrivateAudio $wav (Join-Path $audio 'MT07-v1.wav')

# These are the only personal world and score assets accepted by this setup.
function Install-OptionalSound([string]$Relative,[string]$Hash) {
    $source=Join-Path "$root\Saved" $Relative
    $target=Join-Path $save $Relative
    if (Test-Path -LiteralPath $source -PathType Leaf) {
        if ((Get-FileHash -LiteralPath $source).Hash -ne $Hash) { throw "Unexpected source for $Relative. Original preserved." }
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $target) | Out-Null
        Copy-PrivateAudio $source $target
    }
    if (!(Test-Path -LiteralPath $target -PathType Leaf)) { return $false }
    if ((Get-FileHash -LiteralPath $target).Hash -ne $Hash) { throw "Different $Relative already present. Original preserved." }
    return $true
}
$score=Install-OptionalSound 'MenuMusic\FlintCounty-Menu.wav' '5d3a5cb3d425eb3631648dbfbfcb2dcc22745c197d9df7cd06b443f1e5415c67'
$river=Install-OptionalSound 'FlintEnvironment\River.wav' 'e2ccab7f4816c33a31439c1cfc2b2a3008060fff9059eedb24d2e2c247e4f2f2'
Write-Host "Personal media verified: score=$score river=$river"

# Only the personal standalone profile remembers a selected bank. Never copy
# the review directory, source recordings, other sessions or Editor preferences.
$selection=Join-Path $audio 'AudioV2Session.txt'
if (!$AudioV2Session -and (Test-Path -LiteralPath $selection)) {
    $AudioV2Session=[IO.File]::ReadAllText($selection).Trim()
}
if ($AudioV2Session) {
    if ($AudioV2Session -cnotmatch '^[A-Za-z0-9_-]{1,64}\z') { throw 'Invalid private bank ID.' }
    $bank=Join-Path $root "Saved\EngineAudio\Review\$AudioV2Session\Bank"
    $manifest=Join-Path $bank 'v2.csv'
    if ((Get-Item -LiteralPath $manifest).Length -gt 4096) { throw 'Oversized V2 manifest.' }
    $slots=@()
    foreach ($row in Get-Content -LiteralPath $manifest) {
        if (!$row) { continue }
        $fields=$row.Split(',')
        if ($fields.Count -ne 4 -or $fields[0] -notmatch '^([1-9]|1[0-9]|2[0-4])$' -or $slots -contains $fields[0]) {
            throw 'Expected unique V2 slots 1 through 24, with RPM, load and gain.'
        }
        $slots+=$fields[0]
    }
    if (!$slots.Count) { throw 'Empty V2 manifest.' }
    $privateBank=Join-Path $audio "Review\$AudioV2Session\Bank"
    New-Item -ItemType Directory -Path $privateBank -Force | Out-Null
    $files=@('Shift.wav','Lever.wav') + @($slots | ForEach-Object { "$_.wav" })
    foreach ($file in $files) {
        Copy-PrivateAudio (Join-Path $bank $file) (Join-Path $privateBank $file)
    }
    Copy-PrivateAudio $manifest (Join-Path $privateBank 'v2.csv')
    $privateRide+=" -MT07AudioV2 -MT07Session=$AudioV2Session"
}
$privateRide+=$active.Impact
if ($Verify) {
    $lock=[IO.File]::Open("$root\Saved\MotorcycleSimulator.lock",'OpenOrCreate','ReadWrite','None')
    try {
        if (Get-Process -Name MotorcycleSimulator,UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool -ErrorAction SilentlyContinue) {
            throw 'Finish other Unreal builds and rides before verification.'
        }
        $log=Join-Path $save ('AudioCheck-'+[guid]::NewGuid().ToString('N')+'.log')
        # Benchmark mode disables the mixer. Exercise ignition through a real-time keyboard replay.
        $replay=$privateRide.Replace(' -fullscreen',' -windowed -ResX=1600 -ResY=900')
        $options=$replay+' -unattended -CountyTest -PitchView -seconds=90 -RenderOffscreen -muteaudio -AudioMixer -abslog="'+$log+'"'
        $run=Start-Process -FilePath $exe -WorkingDirectory $Windows -ArgumentList $options -WindowStyle Hidden -Wait -PassThru
        $lines=Get-Content -LiteralPath $log
        if ($run.ExitCode -ne 0 -or $lines -match ': Error:|Fatal error:|Ensure condition failed|EngineVoice local recording=0') { throw "Review $log" }
        $markers=@('EngineVoice local recording=1','CountyTest release19 gear=2','CountyTest landing19 .*loaded=1','CountyTest PASSED')
        if ($river) { $markers+='FlintEnvironment active=1 river=1' }
        if ($AudioV2Session) {
            $markers+="EngineVoice optional preview=1 loops=$($slots.Count)\b"
            $markers+='EngineVoice V2 enabled=1'
            $markers+='EngineVoice V2 recorded layer active'
        }
        foreach ($marker in $markers) {
            if (!($lines -match $marker)) { throw "Missing $marker in $log" }
        }
        $lines -match 'EngineVoice (local|optional|V2)|CountyTest (release19|landing19|PASSED)'
        Write-Host "Verified the standalone recording and replay. See $log"
    } finally { $lock.Dispose() }
}

# A failed verification must leave the previous launcher and selection intact.
Set-RideShortcut 'Flint County' $exe $privateRide $Windows
if ($AudioV2Session) { [IO.File]::WriteAllText($selection,$AudioV2Session) }
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$editor=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor.exe'
if ((Test-Path -LiteralPath $editor) -and (Test-Path -LiteralPath "$root\Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll")) {
    Set-RideShortcut 'Flint County - Editor' $editor ('"'+$root+'\MotorcycleSimulator.uproject" '+$ride+' -game -NoLiveCoding') $root
}
