# Exercises the acceptance gate without launching Unreal. Retain fixtures under Saved.
$ErrorActionPreference='Stop'
$check=Join-Path $PSScriptRoot 'check_render.ps1'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$dir=New-Item -ItemType Directory -Path "$root\Saved\SaddleGap01\Checks\fixture-$([guid]::NewGuid())"
$clean=@'
Log file open, session
LogInit: Command Line: -SaddleCheck -SaddleLayer=4 -SaddleHour=18
County clock preset=1 cycle=0 hour=18.0000
Saddle FC-0079 test layer=4
Saddle scene ready
SaddleCheck courses=6 recoveries=6 failures=0
FireTowerTest PASSED checks=12 failures=0
Log file closed, session
'@
$mark='LogRenderer: Warning: [VSM] Non-Nanite Marking Job Queue overflow. Performance may be affected.'
$pool='LogRenderer: Warning: Virtual Shadow Map Page Pool overflow (2 page allocations were not served)'
$fixtures=[ordered]@{
    clean=$clean
    early=$clean.Replace('County clock',"$mark"+[Environment]::NewLine+'County clock')
    late=$clean.Replace('Log file closed',"$pool"+[Environment]::NewLine+'Log file closed')
    both="$clean$mark$pool"
    missingPass=$clean.Replace('PASSED','FAILED')
    truncated=$clean.Replace('Log file closed','')
    wrongSky=$clean.Replace('preset=1','preset=0')
    missingPace=$clean.Replace('-SaddleCheck','-SaddlePace').Replace('SaddleCheck courses','SaddlePace start=1 SaddlePace end=2 frames=12 courses')
    missingSweep=$clean.Replace('-SaddleCheck','-SaddlePace -SaddleSweep')
}
$logs=@(foreach ($item in $fixtures.GetEnumerator()) {
    $path=Join-Path $dir.FullName ($item.Key+'.log')
    Set-Content -LiteralPath $path -Value $item.Value -Encoding UTF8
    $path
})
$logs+=Join-Path $dir.FullName 'missing.log'
$logs+=$logs[0]
& $check -Logs $logs[0]
$messages=@()
try {
    & $check -Logs $logs 6>&1 | ForEach-Object {$messages+=[string]$_}
    throw 'Mixed batch unexpectedly passed.'
} catch {
    if ($_.Exception.Message -ne 'Rendering acceptance failed for 10 of 11 requested runs.') {throw}
}
if ($messages.Count -ne $logs.Count -or $messages[0] -notmatch 'marking=0 pagePool=0 PASS' -or
    $messages[1] -notmatch 'marking=1 pagePool=0 FAIL' -or $messages[2] -notmatch 'marking=0 pagePool=1 FAIL' -or
    $messages[3] -notmatch 'marking=1 pagePool=1 FAIL' -or $messages[-1] -notmatch 'duplicate evidence') {
    throw "Unexpected check results $messages"
}
$batch=Join-Path $dir.FullName 'batch.json'
$entry=@{Mode='Check';Layer=4;Hour=18;ExitCode=0;Log=$logs[0]}
@{Requested=1;Runs=@($entry)} | ConvertTo-Json -Depth 3 | Set-Content -LiteralPath $batch
& $check -Batch $batch
$entry.ExitCode=$null
@{Requested=1;Runs=@($entry)} | ConvertTo-Json -Depth 3 | Set-Content -LiteralPath $batch
try {
    & $check -Batch $batch 6>$null
    throw 'Interrupted batch unexpectedly passed.'
} catch {
    if ($_.Exception.Message -ne 'Rendering acceptance failed for 1 of 1 requested runs.') {throw}
}
$csv=New-Item -ItemType Directory -Path "$dir\Saved\Profiling\CSV"
Set-Content -LiteralPath "$dir\profile.log" -Value $clean.Replace('-SaddleCheck','-SaddleCheck -csvCaptureFrames=2')
$header='elapsed,elapsed,VSM/OVERFLOW_FLAGS'
Set-Content -LiteralPath "$csv\profile.csv" -Value @($header,'1,1,0','2,2,0',$header)
& $check -Logs "$dir\profile.log"
Set-Content -LiteralPath "$csv\profile.csv" -Value @($header,'1,1,1','2,2,5',$header)
$messages=@()
try {
    & $check -Logs "$dir\profile.log" 6>&1 | ForEach-Object {$messages+=[string]$_}
    throw 'CSV-only overflow unexpectedly passed.'
} catch {
    if ($messages[0] -notmatch 'frames=2 marking=2 pagePool=1' -or $messages[1] -notmatch 'FAIL VSM profile overflow') {throw}
}
$sweep=$clean.Replace('-SaddleCheck','-SaddlePace -SaddleSweep').Replace('SaddleCheck courses=6 recoveries=6 failures=0',@'
Saddle sweep start frame=59 fall=0.00
Saddle sweep turn frame=1000 station=7300.00
Saddle sweep complete frames=1963 station=2400.000 recovered=2400.001
'@)
Set-Content -LiteralPath "$dir\sweep.log" -Value $sweep
$rows=@('frame,seconds,ms,station,x,y,z,eyeX,eyeY,eyeZ,pitch,yaw,roll,fov,sunX,sunY,sunZ,mps,lean,dir,cell,chunks,relief,blocks,plants,added,removed,mirror,crash,reset,dropped,warning')
$rows+=@(foreach ($sign in 1,-1) {
    foreach ($i in 0..980) {
        $station=4850+($i-490)*5*$sign
        "0,0,0,$station,"+('0,'*15)+"$sign,1913,"+('0,'*10)+'0'
    }
})
Set-Content -LiteralPath "$dir\Saved\SaddleSweep.csv" -Value $rows
& $check -Logs "$dir\sweep.log"
Set-Content -LiteralPath "$dir\short.log" -Value $sweep.Replace('station=2400.000 recovered=2400.001','station=7300.000 recovered=7300.001')
try {
    & $check -Logs "$dir\short.log" 6>$null
    throw 'Incorrect recovery unexpectedly passed.'
} catch {
    if ($_.Exception.Message -ne 'Rendering acceptance failed for 1 of 1 requested runs.') {throw}
}
$rows[1200]=$rows[1199]
Set-Content -LiteralPath "$dir\Saved\SaddleSweep.csv" -Value $rows
try {
    & $check -Logs "$dir\sweep.log" 6>$null
    throw 'Missing reverse station unexpectedly passed.'
} catch {
    if ($_.Exception.Message -ne 'Rendering acceptance failed for 1 of 1 requested runs.') {throw}
}
Write-Host "Saddle Gap rendering checker fixtures passed in $dir"
