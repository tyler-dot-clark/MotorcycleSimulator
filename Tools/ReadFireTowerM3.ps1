# After closing the ride, review the latest C launch or pass an explicit log.
param([string]$LogPath,[switch]$Show)
$ErrorActionPreference='Stop'
if ($Show) {
    Add-Type -AssemblyName PresentationFramework
    try {
        $rows=@(& $PSCommandPath -LogPath $LogPath 3>&1)
        $events=@($rows | Select-Object -Skip 2 -First ([Math]::Max(0,$rows.Count-4)))
        if ($events.Count -gt 16) { $events=@('Latest events') + @($events | Select-Object -Last 16) }
        $message=(@($rows[-1],$rows[-2],'',$rows[1]) + $events) -join [Environment]::NewLine
    } catch { $message=$_.Exception.Message }
    [void][System.Windows.MessageBox]::Show($message,'Fire Tower C  |  Last ride')
    return
}
if (!$LogPath) {
    $base=Join-Path $PSScriptRoot '..\LocalBuilds\FireTowerM3'
    $latest=Get-ChildItem -Path "$base\*\M3\Saved\Logs\FireTowerM3-*.log" -File -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -match '^FireTowerM3-(up|down)\.log$' } |
        Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
    if (!$latest) { throw 'No C ride found yet. Launch Fire Tower C, ride and exit first.' }
    $LogPath=$latest.FullName
}
$file=Get-Item -LiteralPath $LogPath
Write-Output "Fire Tower C    $($file.LastWriteTime)    $($file.FullName)"
Write-Output 'Distances in metres along the road from The Fork, even on descent.'

# Require a zero-resource release, another request, successful decode and
# registered detail for the same tile and newer generation, in that order.
# Tires on the initial four resident tiles do not establish streaming.
$tiles=@{}
foreach ($id in 'NE','SE','NW','SW') {
    $tiles[$id]=@{active=0; released=0; request=0; ready=0; returned=0; front=$false; rear=$false}
}
$drops=$loads=$rides=$holds=$rejects=$stale=0
$issues=0
foreach ($line in [System.IO.File]::ReadLines($file.FullName)) {
    if ($line -match 'LogTemp: Error: (TowerStream|FireTowerM[23])') {
        Write-Warning ($line -replace '^.*LogTemp: Error: ','')
        ++$issues
    }
    if ($line -notmatch 'TowerStream event=(\w+) tile=(NE|SE|NW|SW) gen=(\d+) reason=(\w+) station=([\d.-]+)') { continue }
    $eventName=$Matches[1]
    $id=$Matches[2]
    $gen=[int]$Matches[3]
    $reason=$Matches[4]
    $station=$Matches[5]
    $state=$tiles[$id]
    $at="$id  g$gen  $station m"
    switch ($eventName) {
        'released' {
            if ($state.active -ne $gen -or $line -notmatch ' parts=0 instances=0 bytes=0 faces=0 panels=0\b') {
                Write-Warning "$at  Release could not be verified."
                ++$issues
                continue
            }
            $state.active=0
            $state.released=$gen
            $state.returned=$state.request=$state.ready=0
            ++$drops
            Write-Output "$at  Released all tile detail ($reason)."
        }
        'request' {
            if ($state.released -and $gen -gt $state.released) {
                $state.request=$gen
                $state.ready=0
                Write-Output "$at  Requested from disk ($reason)."
            }
        }
        'ready' {
            if ($state.request -eq $gen -and $line -match ' decodeMs=([\d.]+)') {
                $state.ready=$gen
                Write-Output "$at  Read and decoded in $($Matches[1]) ms."
            }
        }
        'active' {
            $state.active=$gen
            if ($gen -eq 1) { continue }
            if ($state.ready -ne $gen -or $line -notmatch ' parts=[1-9]\d* instances=[1-9]\d* bytes=[1-9]\d* .* elapsedMs=([\d.]+)') {
                Write-Warning "$at  Incomplete reload evidence."
                ++$issues
                continue
            }
            $state.released=$state.request=$state.ready=0
            $state.returned=$gen
            $state.front=$state.rear=$false
            ++$loads
            Write-Output "$at  Detail active again after $($Matches[1]) ms."
        }
        'tire' {
            if ($state.returned -eq $gen -and $reason -in 'front','rear' -and !$state[$reason]) {
                $state[$reason]=$true
                Write-Output "$at  First $reason tire contact after reload."
                if ($state.front -and $state.rear) { ++$rides }
            }
        }
        'hold' { ++$holds; Write-Warning "$at  Safety hold ($reason)." }
        'rejected' { ++$rejects; Write-Warning "$at  Cell rejected ($reason)." }
        'stale' { ++$stale; Write-Output "$at  Obsolete read discarded." }
    }
}
if (!($drops + $loads) -and !($tiles.Values | Where-Object { $_.active })) {
    throw 'No active Fire Tower M3 cells in this log. Verify the selected ride.'
}
Write-Output "Releases $drops    Returns $loads    Both tires after return $rides    Holds $holds    Rejections $rejects    Stale reads $stale"
if ($issues -or $holds -or $rejects) { Write-Warning 'Inspect the events above and retain the log for review.' }
elseif ($rides) { Write-Output 'Streaming confirmed through release, disk reload and both tires.' }
elseif ($loads) { Write-Output 'Reload confirmed. No two-tire traversal of a reloaded tile yet.' }
elseif ($drops) { Write-Output 'Release only. To see the return, continue uphill from The Fork toward the tower.' }
else { Write-Output 'Resident only. No complete release observed on this ride.' }
