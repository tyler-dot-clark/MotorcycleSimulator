param([string]$PythonQgis = 'C:\Program Files\QGIS 3.44.16\bin\python-qgis-ltr.bat')
$ErrorActionPreference='Stop'
Push-Location -LiteralPath $PSScriptRoot
try {
    & $PythonQgis -B 'Generate.py'
    if ($LASTEXITCODE -ne 0) { throw "Road build or geometry verification failed with code $LASTEXITCODE" }
} finally {
    Pop-Location
}
