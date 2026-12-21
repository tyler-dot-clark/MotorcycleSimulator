param([string]$Engine=$env:UE59_ROOT,[string]$Windows,[switch]$AfterDark,[switch]$Route,[switch]$Soak)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$dir=$root
$exe=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$prefix='"'+$root+'\MotorcycleSimulator.uproject" -game '
$profileDir=Join-Path $root ('Saved\Automation\Beam\'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $profileDir | ForEach-Object FullName
$user=' -UserDir="'+$profileDir+'"'
$images=Join-Path $profileDir 'Saved\Screenshots\WindowsEditor'
if ($Windows) {
    $dir=(Resolve-Path -LiteralPath $Windows).Path
    $exe=Join-Path $dir 'MotorcycleSimulator.exe'
    $prefix=''
    $images=Join-Path $profileDir 'Saved\Screenshots\Windows'
}
$log=Join-Path $root 'Saved\Logs\BeamTest.log'
$flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -CountyTest -BeamTest -unattended -NoLiveCoding -nop4 -nosplash -RenderOffscreen -windowed -dx12 -nosound -seconds=120 -noraytracing -ResX=1920 -ResY=1080 -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.VSync 0,t.MaxFPS 0"'
if ($Soak) {
    $flags=$flags.Replace('-seconds=120','-seconds=3900').Replace('t.MaxFPS 0','t.MaxFPS 30')+' -AfterDarkSoak -AfterDarkHour=18'
    $log=Join-Path $root 'Saved\Logs\AfterDarkSoak.log'
} elseif ($Route) {
    $flags=$flags.Replace('-seconds=120','-seconds=240')+' -EveningBeams -AfterDarkHour=18'
    $log=Join-Path $root 'Saved\Logs\EveningBeams.log'
} elseif ($AfterDark) {
    $flags+=' -AfterDarkBeams -AfterDarkHour=18'
    $log=Join-Path $root 'Saved\Logs\AfterDarkBeam.log'
}
$log=Join-Path $profileDir (Split-Path -Leaf $log)
$options=$prefix+$flags+$user+' -abslog="'+$log+'"'
$start=Get-Date
$lock=[IO.File]::Open("$root\Saved\MotorcycleSimulator.lock",'OpenOrCreate','ReadWrite','None')
try {
    $run=Start-Process -FilePath $exe -WorkingDirectory $dir -ArgumentList $options -WindowStyle Hidden -Wait -PassThru
} finally { $lock.Dispose() }
$lines=Get-Content -LiteralPath $log
$lines -match 'BeamTest (DayOff|ShadeOff|braking|peaks|PASSED|FAILED)|: Error:'
if ($run.ExitCode -or !($lines -match 'BeamTest PASSED') -or $lines -match ': Error:|Fatal error:|Ensure condition failed|Failed to compile Material') {
    throw "Beam test failed. See $log"
}
if ($Route) {
    $pairs=Get-ChildItem $images -Filter 'Beam*Off*.png'
    if ($pairs.Count -ne 30) { throw 'Incomplete route frames' }
    foreach ($pair in $pairs) {
        if (!(Test-Path -LiteralPath ($pair.FullName.Replace('Off00000.png','Low00000.png')))) { throw "Missing match for $pair" }
    }
    Write-Output "Inspect $images"
    return
}
if ($Soak) {
    $lines -match 'BeamTest parked'
    if (@($lines -match 'BeamTest parked').Count -ne 25) { throw 'Missing hourly samples' }
    if (@(Get-ChildItem $images -Filter 'AfterDark*.png').Count -ne 25) { throw 'Missing hourly frames' }
    $samples=@($lines -match 'BeamTest parked')
    for ($i=0;$i -le 24;$i++) {
        if ($samples[$i] -notmatch 'parked (\d+) game=([\d.]+)s wall=([\d.]+)s hour=([\d.]+)' -or
            [int]$Matches[1] -ne $i -or [math]::Abs([double]$Matches[2]-150*$i) -gt 1 -or
            [math]::Abs([double]$Matches[3]-150*$i) -gt 3 -or
            [math]::Abs([double]$Matches[4] - ((18+$i)%24)) -gt .01) { throw "Unexpected hour $i" }
    }
    return
}
if ($AfterDark) {
    $lines -match 'BeamTest (profile|chevron|BeamMidnight)'
    foreach ($name in 'YardLow','StoreLow','StoreWestLow','StoreEastLow','StoreEastDayLow','MilltownLow','EveningLow','MidnightOff','MidnightLow','MidnightHigh','BlueLow','DawnLow','PorchLow','RiverDuskLow','RiverDawnLow','RidgeLow','Drive','Brake') {
        if (!(Get-ChildItem -LiteralPath $images -Filter "Beam$name*.png" | Where-Object LastWriteTime -gt $start)) { throw "Missing fresh $name" }
    }
    Write-Output "Inspect $images"
    return
}
foreach ($name in @('Day','Shade','Golden','Dark','Left','Right') | ForEach-Object { "$($_)Off","$($_)Low","$($_)High" }) {
    if (!(Get-ChildItem -LiteralPath $images -Filter "Beam$name*.png" | Where-Object LastWriteTime -gt $start)) { throw "Missing fresh $name" }
}
$rows=& "$PSScriptRoot\MeasureHeadlights.ps1" -Directory $images
$rows | Format-Table -AutoSize
# Display-code tolerances for this particular helmet, course and renderer.
foreach ($scene in 'Day','Shade','Golden','Dark') {
    $low=$rows | Where-Object { $_.Scene -eq $scene -and $_.Delta -eq 'Low-Off' }
    $main=$rows | Where-Object { $_.Scene -eq $scene -and $_.Delta -eq 'High-Low' }
    if (($scene -eq 'Day' -and ([Math]::Abs($low.Mid) -gt 8 -or [Math]::Abs($low.Near) -gt 7)) -or
        ($scene -eq 'Dark' -and ($low.Mid -lt 15 -or $low.Near -ge $low.Mid)) -or
        ($scene -in 'Shade','Golden' -and $low.Mid -lt 6) -or
        $main.Far -lt 12 -or [Math]::Abs($main.Near) -gt 5) { throw "Inspect road illumination in $scene" }
}
foreach ($mode in 'Low-Off','High-Low') {
    $x=($rows | Where-Object Delta -eq $mode | Where-Object Scene -eq 'Left').Xpct
    $y=($rows | Where-Object Delta -eq $mode | Where-Object Scene -eq 'Right').Xpct
    if (!$x -or !$y -or $x -gt 35 -or $y -lt 65) { throw "Inspect $mode steering" }
}
