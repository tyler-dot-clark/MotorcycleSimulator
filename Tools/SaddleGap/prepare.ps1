# Given an extracted Map C tree, validate first and build a fresh ignored cache.
param([Parameter(Mandatory)][string]$Python,
      [string]$Source='Saved\SaddleGap01\Flint County',
      [ValidatePattern('^[A-Za-z0-9_-]*$')][string]$CacheName='',
      [ValidateSet('Priority','R07')][string]$Section='R07')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$sourceDir=(Resolve-Path -LiteralPath $Source).Path
$leaf=if ($CacheName) {$CacheName} elseif ($Section -eq 'R07') {'SaddleR07'} else {'Data'}
$out=Join-Path $root "Saved\SaddleGap01\$leaf"
if (Test-Path -LiteralPath $out) {throw "Preserving existing cache $out. Choose an unused -CacheName."}
$manifest=Get-Content -LiteralPath (Join-Path $sourceDir 'Manifest.sha256')
$count=0
foreach ($line in $manifest) {
    if ($line -notmatch '^([a-fA-F0-9]{64})  (.+)$') {throw 'Invalid manifest entry'}
    $expected=$Matches[1]
    $path=[IO.Path]::GetFullPath((Join-Path $sourceDir $Matches[2]))
    if (!$path.StartsWith($sourceDir+'\',[StringComparison]::OrdinalIgnoreCase) -or
        (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $expected) {throw "Check $path"}
    $count++
}
if (!$count) {throw 'Missing source checksums'}
Write-Host "Verified $count Map C checksums"
function Invoke-SaddleStage([string]$File,[string[]]$Options=@()) {
    & $Python -B $File @Options
    if ($LASTEXITCODE) { throw "Failed $File" }
}
Invoke-SaddleStage "$sourceDir\Build\county.py"
$opts=@($sourceDir,$out)
if ($Section -eq 'R07') { $opts+=@('--end','7600','--ride-end','7300') }
Invoke-SaddleStage "$PSScriptRoot\bake.py" $opts
Invoke-SaddleStage "$PSScriptRoot\roadtests.py" @($sourceDir,$out)
Invoke-SaddleStage "$PSScriptRoot\woods.py" @('--source',$sourceDir,'--data',$out)
Invoke-SaddleStage "$PSScriptRoot\check_woods.py" @('--data',$out)
Write-Host "Validated $out"
