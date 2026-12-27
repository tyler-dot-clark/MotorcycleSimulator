# Recheck a verify.ps1 batch, or pass explicit raw logs from earlier automated runs.
# Do not discover runs from the presence of a CSV or successful completion marker.
[CmdletBinding(DefaultParameterSetName='List')]
param(
    [Parameter(Mandatory,ParameterSetName='List')][ValidateNotNullOrEmpty()][string[]]$Logs,
    [Parameter(Mandatory,ParameterSetName='Batch')][string]$Batch
)
$ErrorActionPreference='Stop'
if ($Batch) {
    $plan=Get-Content -Raw -LiteralPath $Batch | ConvertFrom-Json
    $entries=@($plan.Runs)
    if (!$plan.Requested -or $entries.Count -ne $plan.Requested) {throw "Incomplete batch manifest $Batch"}
} else {
    $entries=@(foreach ($log in $Logs) { [pscustomobject]@{Log=$log} })
}

function Get-SaddleProfileIssues($saved, $expected) {
    # UE repeats column names and ends its data with a second header and metadata.
    # Read by column index. Import-Csv rejects profiles with duplicate headers.
    $files=@(Get-ChildItem -LiteralPath "$saved\Profiling\CSV" -File -Filter '*.csv')
    if ($files.Count -ne 1) {return 'expected one VSM profile'}
    Add-Type -AssemblyName Microsoft.VisualBasic
    $reader=[Microsoft.VisualBasic.FileIO.TextFieldParser]::new($files[0].FullName)
    try {
        $reader.SetDelimiters(',')
        $column=$reader.ReadFields().IndexOf('VSM/OVERFLOW_FLAGS')
        if ($column -lt 0) {return 'missing VSM flags'}
        $mark=$pool=0
        for ($i=0;$i -lt $expected;$i++) {
            if ($reader.EndOfData) {return 'short VSM profile'}
            $bits=$reader.ReadFields()[$column]
            if ($bits -notmatch '^\d+$') {return 'incomplete VSM flags'}
            if ([int]$bits -band 1) {$mark++}
            if ([int]$bits -band 4) {$pool++}
        }
        Write-Host "VSM profile frames=$expected marking=$mark pagePool=$pool $($files[0].Name)"
        if ($mark -or $pool) {'VSM profile overflow'}
    } finally {$reader.Close()}
}

function Get-SaddleEvidenceIssues($entry, $body, $path) {
    if (!$body) {return 'empty log'}
    if ($body -notmatch 'Log file open,' -or $body -notmatch 'Log file closed,') {'incomplete log'}
    if ($body -match 'Fatal error|Assertion failed|Ensure condition failed|LogTemp: Error:|FireTowerTest FAILED') {'runtime failure'}
    if ($body -notmatch 'Saddle scene ready' -or $body -notmatch 'FireTowerTest PASSED checks=[1-9]\d* failures=0\b') {'missing scene or pass'}
    if ($body -notmatch 'LogInit: Command Line: (.+)') {return 'no launch flags'}
    $flags=' '+$Matches[1]
    if ($flags -notmatch '\s-Saddle(Check|Traverse|Views|Pace|Film)\b') {return 'not an automated run'}
    $mode=$Matches[1]
    if ($flags -match '\s-SaddleSweep\b') {$mode='Sweep'}
    if ($flags -notmatch '\s-SaddleHour=([\d.]+)') {return 'missing hour'}
    $hour=[double]$Matches[1]
    if ($flags -notmatch '\s-SaddleLayer=([0-4])\b') {return 'missing layer'}
    $layer=$Matches[1]
    if ($Batch -and ($mode -ne $entry.Mode -or $hour -ne $entry.Hour -or $layer -ne $entry.Layer)) {'wrong run'}
    $network=$flags -match '\s-MapCRegion\b'
    $pilot=$flags -match '\s-MapCLand\b'
    $hymnal=$flags -match '\s-Hymnal\b'
    $active=$flags -match '\s-HymnalActive\b'
    $id=if ($hymnal) {'MapC03'} elseif ($pilot) {'MapC02'} elseif ($network) {'MapC01'} else {'FC-0079'}
    if ($body -notmatch "Saddle $id .* layer=$layer\b") {'wrong layer'}
    if ($hymnal -and $body -notmatch "Bellflower closures=2 roads=$(1+2*[int]$active)") {'missing Bellflower window'}
    if ($active -and $body -notmatch 'Hymnal sites=17 hayVertices=[1-9]') {'missing Hymnal sites'}
    if ($network -and !$hymnal -and $body -notmatch 'Map C sites pads=2 closures=3 river sections=[1-9]') {'missing C1 sites'}
    if ($pilot -and $body -notmatch 'Boathouse sites=[1-9]\d* cropVertices=[1-9]') {'missing pilot sites'}
    if ($flags -match '\s-WideProof\b' -and [regex]::Matches($body,'WideProof key=\d+ slot=\d+ contact=\d+ failures=0').Count -ne 4) {'missing identity proof'}
    if ($flags -match '\s-LandPace\b' -and $body -notmatch 'LandPace frames=400 ') {'missing approach timing'}
    $sky=if ($hour -eq 12) {'preset=0 cycle=0'} elseif ($hour -eq 18) {'preset=1 cycle=0'} else {'cycle=1'}
    if ($hour -eq 6 -and $flags -match '\s-FarmViews\b') {$sky='preset=2 cycle=0'}
    if ($hour -eq 22 -and $flags -match '\s-SaddleFixedNight\b') {$sky='preset=3 cycle=0'}
    if ($body -notmatch "County clock .*$sky hour=([\d.]+)" -or [math]::Abs([double]$Matches[1]-$hour) -ge .01) {'incorrect lighting'}
    $saved=Join-Path (Split-Path -Parent $path) 'Saved'
    $file=$null
    $shots=0
    switch ($mode) {
        'Check' {
            if ($network) {
                if ($hymnal -and $flags -match '\s-MapCCheck\b') {
                    if ($body -notmatch 'Bellflower checks recoveries=4 failures=0\b') {'incomplete Bellflower checks'}
                } elseif ($flags -match '\s-MapCCheck\b') {
                    $count=if ($pilot) {3} else {2}
                    if ($body -notmatch "MapCCheck crossings=2 recoveries=4 junction=1 shoulder=1 releases=$count failures=0\b") {'incomplete Map C checks'}
                } elseif ($flags -match '\s-MapCDrive\b' -and $flags -match '\s-MapCRoute=11\b') {
                    $real=[int]($flags -match '\s-MapCReal\b')
                    $sections=[regex]::Matches($body,"MapCLap complete route=11 real=$real .* legs=1 .* shots=(\d+) .* failures=0\b")
                    if (!$pilot -or $sections.Count -ne 4) {'incomplete verge passes'}
                    $ids=-19,19,202,-202
                    foreach ($i in 0..3) {
                        if ($body -notmatch "Verge pass=$i signedRoad=$($ids[$i]) ") {"wrong verge pass $i"}
                        if ($real -and $body -notmatch "MapCLap pace frames=[1-9].* csv=MapCLap_11_$i\.csv") {"missing timing $i"}
                    }
                    if ($flags -match '\s-MapCShots\b') {
                        foreach ($section in $sections) {
                            $count=[int]$section.Groups[1].Value
                            if ($count -lt 9) {'incomplete verge captures'}
                            $shots+=$count
                        }
                    }
                } elseif ($flags -match '\s-MapCDrive\b' -and $flags -match '\s-MapCRoute=([1-9]|10)\b') {
                    $route=$Matches[1]
                    $legs=if ($route -eq '3') {10} elseif ($route -eq '5') {12} else {6}
                    if ($route -in '7','8') {$legs=4}
                    if ($route -in '9','10') {$legs=1+[int]$active}
                    if ($route -eq '6') {$legs=1+[int]$pilot}
                    if ($pilot -and [int]$route -le 3) {$legs++}
                    if (!$pilot -and $route -in '4','5') {'pilot route on control'}
                    $real=[int]($flags -match '\s-MapCReal\b')
                    if ($body -notmatch "MapCLap complete route=$route real=$real .* legs=$legs .* failures=0\b") {'incomplete Map C ride'}
                    if ($flags -match '\s-MapCShots\b') {
                        if ($body -notmatch 'MapCLap complete .+ shots=([1-9]\d*) ') {'missing C1 captures'} else {$shots=[int]$Matches[1]}
                    }
                    if ($real -and $body -notmatch 'MapCLap pace frames=[1-9]') {'missing Map C timings'}
                } else {'unknown Map C check'}
                break
            }
            if ($body -notmatch 'SaddleCheck courses=6 recoveries=6 failures=0\b') {'incomplete check'}
            if ($flags -match '\s-SaddleFast\b') {
                foreach ($case in 0..5) {
                    if ($body -notmatch "SaddleFast case=$case station=") {"missing powered case $case"}
                }
                $fast=[IO.File]::ReadAllLines((Join-Path $saved 'SaddleFast.csv'))
                if ($fast.Count -lt 2 -or $fast[0] -notmatch '^frame,phase,course,' -or
                    $fast[-1] -notmatch '^\d+,5,6,0,') {'incomplete powered ride CSV'}
            }
        }
        'Traverse' {
            foreach ($case in 0..3) {
                if ($body -notmatch "SaddleTraverse case=$case .* failures=0\b") {"missing traversal $case"}
            }
        }
        'Pace' {
            if ($body -notmatch 'SaddlePace start=' -or $body -notmatch 'SaddlePace end=.* frames=(\d+)') {'incomplete pace'}
            else {
                $frames=[int]$Matches[1]
                $rows=[IO.File]::ReadAllLines((Join-Path $saved 'SaddlePace.csv'))
                if ($frames -lt 2 -or $rows.Count -ne $frames -or $rows[0] -notmatch '^frame,seconds,station,') {'incomplete pace CSV'}
            }
        }
        'Sweep' {
            if ($body -notmatch 'Saddle sweep complete frames=(\d+)') {return 'incomplete sweep'}
            $frames=[int]$Matches[1]
            $rows=[IO.File]::ReadAllLines((Join-Path $saved 'SaddleSweep.csv'))
            $header='frame,seconds,ms,station,x,y,z,eyeX,eyeY,eyeZ,pitch,yaw,roll,fov,sunX,sunY,sunZ,mps,lean,dir,cell,chunks,relief,blocks,plants,added,removed,mirror,crash,reset,dropped,warning'
            if ($rows.Count -lt 2 -or $rows[0] -ne $header -or [math]::Abs($rows.Count-$frames) -gt 5) {'incomplete sweep CSV'}
            if ($body -notmatch 'Saddle sweep start frame=\d+ fall=([\d.]+)') {return 'no sweep start'}
            $fall=[double]$Matches[1]
            $goal=if ($fall) {$fall} else {2400}
            if ($body -notmatch 'Saddle sweep complete frames=\d+ station=([\d.]+) recovered=([\d.]+)' -or
                [math]::Abs([double]$Matches[1]-$goal) -gt .01 -or
                [math]::Abs([double]$Matches[2]-$goal) -ge 3) {'incorrect end or recovery'}
            if ($fall -eq 0) {
                if ($body -notmatch 'Saddle sweep turn frame=\d+ station=7300\.00\b') {'missing turn'}
                # Visit each 5 m checkpoint in order, in the correct direction, within 2 m.
                $next=2400
                $sign=1
                $columns=$header.Split(',')
                $dirCol=$columns.IndexOf('dir')
                $stationCol=$columns.IndexOf('station')
                for ($i=1;$i -lt $rows.Count -and $next -ge 2400;$i++) {
                    $sample=$rows[$i].Split(',')
                    if ($sample[$dirCol] -ne $sign -or [math]::Abs([double]$sample[$stationCol]-$next) -gt 2) {continue}
                    if ($next -eq 7300 -and $sign -eq 1) {$sign=-1} else {$next+=5*$sign}
                }
                if ($next -ge 2400) {"sweep missed station=$next sign=$sign"}
            }
        }
        'Views' {
            $shots=[regex]::Matches($body,'SaddleView Saddle_').Count
            if (!$shots -or ($network -and $shots -ne 14)) {'missing views'}
        }
        'Film' {
            if ($flags -match '\s-SaddleNight\b') {
                if ($body -notmatch 'Night complete shots=(\d+)') {return 'incomplete night survey'}
                $shots=[int]$Matches[1]
                if (!$shots -or $shots -ne [regex]::Matches($body,'Night image ').Count) {'missing night samples'}
            } elseif ($flags -match '\s-SaddleContinuity\b') {
                $file='SGPoses.txt'
                # Pose-only runs intentionally skip synchronous readback.
                $shots=[regex]::Matches($body,'SG camera c=').Count
            } elseif ($flags -match '\s-SaddleBeam\b') {$shots=2} else {$shots=16}
        }
    }
    if ($file -and !(Get-Item -LiteralPath (Join-Path $saved $file)).Length) {"empty $file"}
    if ($shots) {
        $format=if ($flags -match '\s-WoodPass\b') {'Living_0_*.jpg'}
            elseif ($flags -match '\s-RiverPass\b') {'Living_?_*.jpg'}
            else {'*.png'}
        $images=Get-ChildItem -LiteralPath "$saved\Screenshots" -Recurse -Filter $format -File | Where-Object Length
        if ($flags -match '\s-RiverPass\b') {
            $expected=[regex]::Matches($body,'Living motion (Living_[012]_\d{4}) ') | ForEach-Object { $_.Groups[1].Value }
            if (@($expected).Count -ne $shots -or @($images).Count -ne $shots -or
                (Compare-Object $expected $images.BaseName)) {'incomplete river motion sequence'}
        }
        if (@($images).Count -lt $shots) {'missing screenshots'}
    }
    if ($flags -match '\s-csvCaptureFrames=(\d+)') {Get-SaddleProfileIssues $saved ([int]$Matches[1])}
}

$failed=0
$seen=@{}
foreach ($entry in $entries) {
    $mark=$pool='unknown'
    $issues=@()
    if ($Batch -and ($null -eq $entry.ExitCode -or $entry.ExitCode -ne 0)) {$issues+='process failed or did not finish'}
    try {
        $path=(Resolve-Path -LiteralPath $entry.Log).Path
        if ($seen.ContainsKey($path)) {$issues+='duplicate evidence'}
        $seen[$path]=$true
        $body=[string](Get-Content -Raw -LiteralPath $path)
        # Count logged messages, not GPU events. Include startup and shutdown.
        $mark=[regex]::Matches($body,'(?i)\bMarking Job Queue overflow\b').Count
        $pool=[regex]::Matches($body,'(?i)\bPage Pool overflow\b').Count
        if ($mark -or $pool) {$issues+='VSM overflow'}
        $issues+=@(Get-SaddleEvidenceIssues $entry $body $path)
    } catch {$issues+=$_.Exception.Message}
    $result=if ($issues.Count) {$failed++; 'FAIL '+($issues -join ', ')} else {'PASS'}
    Write-Host "marking=$mark pagePool=$pool $result $($entry.Log)"
}
if ($failed) {throw "Rendering acceptance failed for $failed of $($entries.Count) requested runs."}
