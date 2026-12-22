# Text review only. Works during play or after closing the ride.
param([string]$LogPath,[switch]$Show)
$ErrorActionPreference='Stop'
if ($Show) {
    try { $message=(& $PSCommandPath -LogPath $LogPath | Out-String -Width 144) }
    catch { $message=$_.Exception.Message }
    Add-Type -AssemblyName PresentationFramework
    $window=New-Object Windows.Window
    $window.Title='Fire Tower E  |  Last ride'
    $window.Width=800
    $window.Height=560
    $box=New-Object Windows.Controls.TextBox
    $box.Text=$message
    $box.FontFamily='Consolas'
    $box.IsReadOnly=$true
    $box.VerticalScrollBarVisibility='Auto'
    $box.HorizontalScrollBarVisibility='Auto'
    $box.Padding='14'
    $window.Content=$box
    [void]$window.ShowDialog()
    return
}
if (!$LogPath) {
    $root=Split-Path -Parent $PSScriptRoot
    $LogPath=(Get-ChildItem -Path (Join-Path $root 'LocalBuilds\FireTowerM6\*\Saved\Logs\FireTowerM6.log') |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1).FullName
}
if (!$LogPath) {throw 'Launch Fire Tower E first.'}
$lines=Get-Content -LiteralPath $LogPath
$generation=$lines -match 'FireTowerM6 generation=' |Select-Object -Last 1
if (!$generation -or !($lines -match 'FireTowerM5 QTCELL05 QT-WO') -or !($lines -match 'Ride ready')) {throw 'No verified E ride in this log.'}
'Fire Tower E  /  Last ride'
$generation -replace '^.*FireTowerM6 ',''
$seen=@{}
foreach ($line in $lines) {
    if ($line -match 'M5Tire wheel=(\w+) road=(\S+) dir=(-?1) s=([\d.]+) tile=(\w+) gen=(\d+) role=(\d+) material=(\d+) grip=([\d.]+)') {
        $key=$Matches[1]+' '+$Matches[2]+' '+$Matches[3]+' '+$Matches[5]+' '+$Matches[6]+' '+$Matches[9]
        $s=[double]$Matches[4]
        if (!$seen.ContainsKey($key)) {
            $seen[$key]=[pscustomobject]@{Tire=$Matches[1]; Road=$Matches[2]; Direction=$Matches[3]; Tile=$Matches[5]; Generation=$Matches[6]; Grip=$Matches[9]; MinM=$s; MaxM=$s}
        }
        $seen[$key].MinM=[math]::Min($seen[$key].MinM,$s)
        $seen[$key].MaxM=[math]::Max($seen[$key].MaxM,$s)
    }
}
if ($seen.Count) { $seen.Values | Sort-Object Road,Tire,Direction,Tile | Format-Table -AutoSize }
else { 'Waiting for both wheels to touch down.' }
'Station ranges use sampled contacts in metres. +1 travels away from the start of each road.'
foreach ($name in 'release_requested','active','hold','rejected','stale') {
    '{0,-24} {1}' -f $name,@($lines -match ("TowerStream event="+$name+" ")).Count
}
$lines | Select-String -Pattern 'M5Recovery edge=' | Select-Object -Last 8 | ForEach-Object {$_.Line}
$LogPath
