# Personal Win64 shortcuts only. Never called by PackageDemo or run during cooking.
param(
    [string]$Windows,
    [string]$Engine=$env:UE59_ROOT,
    [switch]$Verify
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
$local=Join-Path $root 'LocalBuilds\FlintCounty'
$wav=Join-Path $root 'Saved\EngineAudio\MT07-v1.wav'
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Missing $exe" }
if ((Get-Item -LiteralPath $wav).Length -ne 384044) { throw 'Expected the original four-second mono PCM recording.' }
# Keep arguments identical to the audited interactive launcher. Never execute a batch file.
$line=Get-Content -LiteralPath "$Windows\FlintCounty.cmd" | Where-Object { $_ -like '"%~dp0MotorcycleSimulator.exe" *' }
if ($line -notmatch '^"%~dp0MotorcycleSimulator.exe" (/Game/Maps/FlintBend -ManualRide .+?) %CHECK%$') {
    throw 'Unexpected packaged launch command. Review before making shortcuts.'
}
$ride=$Matches[1]
$privateRide=$ride+' -UserDir="'+$local+'"'
$shell=New-Object -ComObject WScript.Shell
function Set-RideShortcut([string]$Name,[string]$Target,[string]$Options,[string]$Working) {
    $path=Join-Path $root "$Name.lnk"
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
$copy=Join-Path $save 'EngineAudio\MT07-v1.wav'
New-Item -ItemType Directory -Path (Split-Path -Parent $copy) -Force | Out-Null
if (!(Test-Path -LiteralPath $copy)) { [IO.File]::Copy($wav,$copy,$false) }
if ((Get-FileHash -LiteralPath $wav).Hash -ne (Get-FileHash -LiteralPath $copy).Hash) {
    throw 'Different standalone WAV already present. Back it up and move it aside before repeating setup.'
}
Set-RideShortcut 'Flint County' $exe $privateRide $Windows
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$editor=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor.exe'
if ((Test-Path -LiteralPath $editor) -and (Test-Path -LiteralPath "$root\Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll")) {
    Set-RideShortcut 'Flint County - Editor' $editor ('"'+$root+'\MotorcycleSimulator.uproject" '+$ride+' -game -NoLiveCoding') $root
}
if ($Verify) {
    $lock=[IO.File]::Open("$root\Saved\MotorcycleSimulator.lock",'OpenOrCreate','ReadWrite','None')
    try {
        if (Get-Process -Name MotorcycleSimulator,UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool -ErrorAction SilentlyContinue) {
            throw 'Finish other Unreal builds and rides before verification.'
        }
        $log=Join-Path $save ('AudioCheck-'+[guid]::NewGuid().ToString('N')+'.log')
        # Benchmark mode disables the mixer. Exercise ignition through a real-time keyboard replay.
        $options=$privateRide+' -unattended -CountyTest -PitchView -seconds=90 -RenderOffscreen -muteaudio -AudioMixer -abslog="'+$log+'"'
        $run=Start-Process -FilePath $exe -WorkingDirectory $Windows -ArgumentList $options -WindowStyle Hidden -Wait -PassThru
        $lines=Get-Content -LiteralPath $log
        if ($run.ExitCode -ne 0 -or $lines -match ': Error:|Fatal error:|Ensure condition failed|EngineVoice local recording=0') { throw "Review $log" }
        foreach ($marker in 'EngineVoice local recording=1','CountyTest release19 gear=2','CountyTest landing19 .*loaded=1','CountyTest PASSED') {
            if (!($lines -match $marker)) { throw "Missing $marker in $log" }
        }
        $lines -match 'EngineVoice local|CountyTest (release19|landing19|PASSED)'
        Write-Host "Verified the standalone recording and replay. See $log"
    } finally { $lock.Dispose() }
}
