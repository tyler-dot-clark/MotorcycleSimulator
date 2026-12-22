# One-time personal setup after VerifyFireTowerM3.ps1. B remains the control.
param([Parameter(Mandatory=$true)][string]$RunDirectory)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$run=(Resolve-Path -LiteralPath $RunDirectory).Path
if ((Split-Path $run) -ne (Join-Path $root 'Saved\FireTowerM3')) { throw 'Choose a local M3 run directory.' }
$report=Get-Content -Raw -LiteralPath (Join-Path $run 'report.json') | ConvertFrom-Json
$accepted='df933e61a624c1941d59eaab923a1b15b032bb5c99cf5b755e22c764c3faffcb'
if ($report.stage -ne 'C' -or $report.passed -ne $true -or $report.manifest_sha256 -ne $accepted) {
    throw 'Choose a passing M3C run with the accepted M2 manifest.'
}
$source=(Resolve-Path -LiteralPath $report.source).Path
if ((Split-Path (Split-Path $source)) -ne (Join-Path $root 'Saved\FireTowerM2') -or
    (Split-Path $source -Leaf) -ne 'A') { throw 'Expected the verified M2 A data folder.' }
$profile=Join-Path $root ('LocalBuilds\FireTowerM3\'+(Split-Path $run -Leaf)+'\M3')
$saved=Join-Path $profile 'Saved'
$data=Join-Path $profile 'Data'
$shortcuts=Join-Path $root 'LocalBuilds\Shortcuts'
$resident='Fire Tower B - M2 Four Tiles'
$stream='Fire Tower C - M3 Streaming'
$summary=Join-Path $shortcuts 'Fire Tower C - Last Ride Report.lnk'
if (Test-Path -LiteralPath $summary) { throw "Preserving existing shortcut $summary" }
$shell=New-Object -ComObject WScript.Shell
function Get-LaunchPath([string]$Name,[string]$Direction) {
    if ($Direction -eq 'up') { return Join-Path $root ($Name+'.lnk') }
    return Join-Path $shortcuts ($Name+' - Downhill.lnk')
}
if (Test-Path -LiteralPath $profile) { throw 'Preserving the existing M3 profile.' }
$flags=@{}
foreach ($dir in 'up','down') {
    $path=Get-LaunchPath $stream $dir
    if (Test-Path -LiteralPath $path) { throw "Preserving existing shortcut $path" }
    $link=$shell.CreateShortcut((Resolve-Path -LiteralPath (Get-LaunchPath $resident $dir)).Path)
    $flags[$dir]=$link.Arguments
    if ($dir -eq 'up') {
        $editor=(Resolve-Path -LiteralPath $link.TargetPath).Path
        if ((Split-Path $editor -Leaf) -ne 'UnrealEditor.exe' -or
            $flags.up -notmatch '-ManualRide\b' -or $flags.up -notmatch '-FireTowerBlend\b' -or
            $flags.up -notmatch '-MT07AudioV2\b' -or
            $flags.up -match '-(CountyTest|FireTowerM[13]|FireTowerDown|FireTowerFacePitch|FireTowerCoarseDeck|nosound|abslog)\b' -or
            $flags.up -notmatch '-UserDir="([^"]+)"') { throw 'Expected the personal manual M2 launcher.' }
        $control=(Resolve-Path -LiteralPath $Matches[1]).Path
        if ((Split-Path (Split-Path $control)) -ne (Join-Path $root 'LocalBuilds\FireTowerM2') -or
            (Split-Path $control -Leaf) -ne 'M2' -or
            !$flags.up.Contains('-FireTowerM2="'+$control+'\Data"') -or
            !$flags.up.Contains('-UserDir="'+$control+'"')) { throw 'Unexpected B data or profile path.' }
    } elseif ($link.TargetPath -ne $editor -or $flags.down -cne ($flags.up+' -FireTowerDown')) {
        throw 'Check the two resident launchers. Their settings should match.'
    }
}
function Test-FileDigest([string]$File,[string]$Digest) {
    if ((Get-FileHash -LiteralPath $File -Algorithm SHA256).Hash -ne $Digest) { throw "Changed input $File" }
}
$manifest=Join-Path $source 'manifest.json'
Test-FileDigest $manifest $accepted
$info=Get-Content -Raw -LiteralPath $manifest | ConvertFrom-Json
$files=@{'manifest.json'=$accepted; 'QT.route'=$info.route.sha256}
foreach ($id in 'NW','NE','SW','SE') { $files["$id.cell"]=$info.cells.$id.sha256 }
foreach ($name in $files.Keys) {
    Test-FileDigest (Join-Path $source $name) $files[$name]
    Test-FileDigest (Join-Path $control "Data\$name") $files[$name]
}

# Copy only the rider's private banks and settings. Do not copy old logs,
# discovery state, screenshots or the rest of the editor configuration.
$from=Join-Path $control 'Saved'
$copy=@{}
foreach ($folder in 'EngineAudio','ImpactAudio','FlintEnvironment','MenuMusic','Tuning','Controllers','County','Config\WindowsEditor\GameUserSettings.ini') {
    $item=Join-Path $from $folder
    if (Test-Path -LiteralPath $item) {
        Get-ChildItem -LiteralPath $item -File -Recurse | Where-Object { $_.Name -notlike 'Visited*' } | ForEach-Object {
            $copy[$_.FullName.Substring($from.Length+1)]=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash
        }
    }
}
foreach ($file in 'EngineAudio\MT07-v1.wav','County\Player.json','County\Graphics.json') {
    if (!$copy.ContainsKey($file)) { throw "Missing B profile file $file" }
}
New-Item -ItemType Directory -Path $data,(Join-Path $saved 'Logs') | Out-Null
foreach ($name in $files.Keys) {
    $to=Join-Path $data $name
    Copy-Item -LiteralPath (Join-Path $source $name) -Destination $to
    Test-FileDigest $to $files[$name]
}
foreach ($file in $copy.Keys) {
    $to=Join-Path $saved $file
    New-Item -ItemType Directory -Path (Split-Path $to) -Force | Out-Null
    Copy-Item -LiteralPath (Join-Path $from $file) -Destination $to
    Test-FileDigest $to $copy[$file]
}
Write-Output "Matched $($files.Count) verified mountain files and $($copy.Count) private B settings and audio files."
foreach ($dir in 'up','down') {
    $path=Get-LaunchPath $stream $dir
    $log=Join-Path $saved "Logs\FireTowerM3-$dir.log"
    $options=$flags[$dir].Replace($control,$profile).Replace('-FireTowerM2=','-FireTowerM3=')+' -abslog="'+$log+'"'
    $new=$shell.CreateShortcut($path)
    $new.TargetPath=$editor
    $new.WorkingDirectory=$root
    $new.Arguments=$options
    $new.Description="$stream | Manual MT-07 | $dir"
    $new.Save()
    $check=$shell.CreateShortcut($path)
    if ($check.Arguments -cne $options -or $check.TargetPath -ne $editor) { throw "Check shortcut $path" }
    Write-Output $path
}
$reportTool=Join-Path $PSScriptRoot 'ReadFireTowerM3.ps1'
$link=$shell.CreateShortcut($summary)
$link.TargetPath=(Get-Command powershell.exe -CommandType Application | Select-Object -First 1).Source
$link.WorkingDirectory=$root
$link.Arguments='-NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -File "'+$reportTool+'" -Show'
$link.Description='Check the last streaming ride for disk reloads and tire contacts'
$link.Save()
Write-Output $summary
