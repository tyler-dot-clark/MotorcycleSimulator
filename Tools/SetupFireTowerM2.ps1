# Personal, console-free editor A/B. Set up once after VerifyFireTowerM2.ps1.
param([Parameter(Mandatory=$true)][string]$RunDirectory)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$run=(Resolve-Path -LiteralPath $RunDirectory).Path
$evidence=(Resolve-Path (Join-Path $root 'Saved\FireTowerM2')).Path
if ((Split-Path $run) -ne $evidence) { throw 'Select a local FireTowerM2 evidence folder.' }
$report=Get-Content -Raw -LiteralPath (Join-Path $run 'report.json') | ConvertFrom-Json
if (!$report.passed) { throw 'Select a passing M2 comparison.' }
$shell=New-Object -ComObject WScript.Shell
$link=$shell.CreateShortcut((Resolve-Path (Join-Path $root 'LocalBuilds\Shortcuts\Fire Tower - Blended Uphill.lnk')).Path)
$editor=(Resolve-Path $link.TargetPath).Path
$flags=$link.Arguments
if ((Split-Path $editor -Leaf) -ne 'UnrealEditor.exe' -or
    $flags -notmatch '-FireTowerBlend\b' -or $flags -notmatch '-ManualRide\b' -or
    $flags -match '-(CountyTest|FireTowerM[12]|FireTowerDown|FireTowerFacePitch|FireTowerCoarseDeck|nosound)\b' -or
    $flags -notmatch '-UserDir="([^"]+)"') { throw 'Expected the personal manual blended uphill launcher.' }
$original=$Matches[1]
$from=(Resolve-Path -LiteralPath (Join-Path $original 'Saved')).Path
$destination=Join-Path $root ('LocalBuilds\FireTowerM2\'+(Split-Path $run -Leaf))
$names=@('Fire Tower A - M1 One Piece','Fire Tower B - M2 Four Tiles')
$shortcuts=Join-Path $root 'LocalBuilds\Shortcuts'
function Get-RidePath([int]$Index,[bool]$Down) {
    if ($Down) { return Join-Path $shortcuts ($names[$Index]+' - Downhill.lnk') }
    return Join-Path $root ($names[$Index]+'.lnk')
}
foreach ($i in 0,1) {
    foreach ($down in $false,$true) {
        $path=Get-RidePath $i $down
        if (Test-Path -LiteralPath $path) { throw "Preserving existing shortcut $path" }
    }
}
if (Test-Path -LiteralPath $destination) { throw 'Preserving existing comparison profiles.' }
function Copy-VerifiedFile([string]$File,[string]$Target,[string]$Expected) {
    if ((Get-FileHash -LiteralPath $File).Hash -ne $Expected) { throw "Changed input $File" }
    Copy-Item -LiteralPath $File -Destination $Target
    if ((Get-FileHash -LiteralPath $Target).Hash -ne $Expected) { throw "Copy mismatch $Target" }
}
foreach ($i in 0,1) {
    $mode=@('M1','M2')[$i]
    $profile=Join-Path $destination $mode
    $saved=(New-Item -ItemType Directory -Path (Join-Path $profile 'Saved')).FullName
    $data=(New-Item -ItemType Directory -Path (Join-Path $profile 'Data')).FullName
    foreach ($folder in 'EngineAudio','ImpactAudio','FlintEnvironment','MenuMusic','Tuning','Controllers','County') {
        $item=Join-Path $from $folder
        if (Test-Path -LiteralPath $item) {
            Copy-Item -LiteralPath $item -Destination $saved -Recurse -Exclude 'Visited*'
        }
    }
    if ($i -eq 0) {
        Copy-VerifiedFile (Join-Path $report.source 'QT.road') (Join-Path $data 'QT.road') $report.data.source_sha256
        Copy-VerifiedFile (Join-Path $report.source 'manifest.json') (Join-Path $data 'manifest.json') $report.data.source_manifest_sha256
    } else {
        Copy-VerifiedFile (Join-Path $run 'A\manifest.json') (Join-Path $data 'manifest.json') $report.manifest_sha256
        Copy-VerifiedFile (Join-Path $run 'A\QT.route') (Join-Path $data 'QT.route') $report.data.route.sha256
        foreach ($id in 'NW','NE','SW','SE') {
            Copy-VerifiedFile (Join-Path $run "A\$id.cell") (Join-Path $data "$id.cell") $report.data.cells.$id.sha256
        }
    }
}
function Get-ProfileInventory([string]$Mode) {
    $dir=Join-Path $destination "$Mode\Saved"
    Get-ChildItem -LiteralPath $dir -File -Recurse | ForEach-Object {
        $_.FullName.Substring($dir.Length)+' '+(Get-FileHash -LiteralPath $_.FullName).Hash
    }
}
if (Compare-Object (Get-ProfileInventory 'M1') (Get-ProfileInventory 'M2')) { throw 'Personal A/B profiles differ.' }
foreach ($i in 0,1) {
    $mode=@('M1','M2')[$i]
    $profile=Join-Path $destination $mode
    foreach ($down in $false,$true) {
        $path=Get-RidePath $i $down
        $new=$shell.CreateShortcut($path)
        $new.TargetPath=$editor
        $new.WorkingDirectory=$root
        $options=$flags.Replace($original,$profile)+' -FireTower'+$mode+'="'+(Join-Path $profile 'Data')+'"'
        if ($down) { $options+=' -FireTowerDown' }
        $new.Arguments=$options
        $new.Description=$names[$i]+' | Manual MT-07 | isolated comparison profile'
        $new.Save()
        $check=$shell.CreateShortcut($path)
        if ($check.Arguments -cne $options -or $check.TargetPath -ne $editor) { throw "Check shortcut $path" }
        Write-Output $path
    }
}
