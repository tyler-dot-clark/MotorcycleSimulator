# Local offline generation only. Works from any current directory.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string] $Line,
    [string] $Terrain,
    [string] $Preset,
    [string] $Master,
    [string] $Output,
    [string] $QgisPython,
    [switch] $Verify
)
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent
$tools = Join-Path $PSScriptRoot 'FireTowerM4'
$Line = (Resolve-Path -LiteralPath $Line).Path
if (!$Terrain) { $Terrain = Join-Path (Split-Path $Line -Parent) 'Terrain.json' }
if (!$Preset) { $Preset = Join-Path $tools 'gravel_local.json' }
if (!$Master) {
    $expected = 'df933e61a624c1941d59eaab923a1b15b032bb5c99cf5b755e22c764c3faffcb'
    $matchesMaster = Get-ChildItem -Path (Join-Path $repo 'Saved\FireTowerM2\*\A\manifest.json') -File -ErrorAction SilentlyContinue |
        Sort-Object FullName -Descending |
        Where-Object { (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash -eq $expected } |
        Select-Object -First 1
    if (!$matchesMaster) { throw 'Supply -Master with the accepted QT.route and four M2 cells.' }
    $Master = $matchesMaster.DirectoryName
}
if (!$QgisPython) {
    $runner = Get-ChildItem -Path "$env:ProgramFiles\QGIS *\bin\python-qgis*.bat" -File -ErrorAction SilentlyContinue |
        Sort-Object FullName -Descending | Select-Object -First 1
    if (!$runner) { throw 'Supply -QgisPython with the existing QGIS python-qgis batch launcher.' }
    $QgisPython = $runner.FullName
}
$task = if ($Verify) { 'verify' } else { 'build' }
if (!$Output) {
    $stamp = Get-Date -Format 'yyyyMMdd-HHmmss-fff'
    $Output = Join-Path $repo "Saved\FireTowerM4\$task-$stamp-$PID"
}
if (Test-Path -LiteralPath $Output) { throw 'Select a fresh output folder. Existing studies are preserved.' }
$Output = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
$arguments = @('-B', (Join-Path $tools "$task.py"), '--line', $Line,
    '--terrain', (Resolve-Path -LiteralPath $Terrain).Path,
    '--master', (Resolve-Path -LiteralPath $Master).Path,
    '--preset', (Resolve-Path -LiteralPath $Preset).Path, '--output', $Output)
& $QgisPython @arguments
if ($LASTEXITCODE) { throw "M4 $task failed. Review the diagnostic above." }
if ($Verify) { $Output = Join-Path $Output 'A' }
Write-Host (Join-Path $Output 'Review.html')
