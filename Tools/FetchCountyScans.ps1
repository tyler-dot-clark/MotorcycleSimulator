# Authoring only. The game reads imported assets and never needs a network connection.
$ErrorActionPreference='Stop'
$folder=New-Item -ItemType Directory -Force (Join-Path (Split-Path $PSScriptRoot) 'Saved/CountyScans')
foreach ($line in Get-Content (Join-Path $PSScriptRoot 'CountyScans.sha256')) {
    if ($line -notmatch '^(([a-z0-9_]+)_(diff|nor_dx|rough)_1k\.jpg) ([a-f0-9]{64})$') {throw 'Invalid manifest entry'}
    $file,$name,$digest=$Matches[1],$Matches[2],$Matches[4]
    $path=Join-Path $folder.FullName $file
    if (!(Test-Path -LiteralPath $path)) {
        Invoke-WebRequest "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/$name/$file" -UseBasicParsing -OutFile $path
    }
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $digest) {throw "Review changed scan $file"}
}
