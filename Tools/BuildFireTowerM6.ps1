# Publish an edit only to local E. Close/reopen E to pick up the new selection.
[CmdletBinding(DefaultParameterSetName='Edit')]
param([Parameter(Position=0,Mandatory,ParameterSetName='Edit')][string]$Line,
    [Parameter(Mandatory,ParameterSetName='Rollback')][switch]$Rollback,
    [Parameter(ParameterSetName='Edit')][switch]$CompareFull,
    [Parameter(ParameterSetName='Edit')][switch]$InterruptBeforeActivation,
    [string]$QgisPython)
$ErrorActionPreference='Stop'
if (!$QgisPython) {
    $QgisPython=(Get-ChildItem -Path "$env:ProgramFiles\QGIS *\bin\python-qgis*.bat" |
        Sort-Object FullName -Descending | Select-Object -First 1).FullName
}
if (!$QgisPython) {throw 'Specify the existing QGIS Python batch file with -QgisPython'}
$opts=@('-B',(Join-Path $PSScriptRoot 'FireTowerM6\publisher.py'))
if ($Rollback) { $opts+='--rollback' }
else {
    $inputFile=(Resolve-Path -LiteralPath $Line).Path
    $stream=[IO.File]::OpenRead($inputFile)
    try {
        $header=New-Object byte[] 16
        if ($stream.Read($header,0,16) -ne 16 -or [Text.Encoding]::ASCII.GetString($header) -cne "SQLite format 3`0") {
            throw "Invalid GeoPackage header in $inputFile. Save a copy of the complete M4 GeoPackage."
        }
    } finally { $stream.Dispose() }
    # Preflight the saved copy read-only in a separate process. Otherwise a SQLite
    # handle in a validation exception can mask its cause during Windows cleanup.
    if ((Test-Path -LiteralPath "$inputFile-wal") -or (Test-Path -LiteralPath "$inputFile-journal")) {
        throw 'Save and close the edited GeoPackage before generation.'
    }
    & $QgisPython -B -c "import sys; sys.path.insert(0,sys.argv[1]); import engineer; engineer.inspect(sys.argv[2])" (Join-Path $PSScriptRoot 'FireTowerM6') $inputFile
    if ($LASTEXITCODE) {throw 'Invalid M6 input. Correct the reported issue and retry. E is unchanged.'}
    $opts+=@('--source',$inputFile)
    if ($CompareFull) {$opts+='--full'}
    if ($InterruptBeforeActivation) {$opts+='--interrupt'}
}
& $QgisPython @opts
if ($LASTEXITCODE) {throw 'M6 generation failed. See the diagnostic above. Check the last good ride before retrying.'}
Write-Output "Relaunch: $(Split-Path -Parent $PSScriptRoot)\Fire Tower E - M6 Editable.lnk"
Write-Output 'Undo: powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\BuildFireTowerM6.ps1 -Rollback'
