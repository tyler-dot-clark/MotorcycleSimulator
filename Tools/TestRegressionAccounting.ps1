# Offline fixtures. Never run the real verifiers or touch existing Saved evidence.
$ErrorActionPreference='Stop'
function Assert-Accounting($ok,$message) { if (!$ok) {throw "Regression accounting failed: $message"} }
function Get-Process {return $null}
$parent=Join-Path (Split-Path -Parent $PSScriptRoot) 'Saved\WorkflowTests'
$id=[guid]::NewGuid().ToString('N')
$lab=Join-Path $parent $id
$saved="$lab\Saved"
New-Item -ItemType Directory -Path $lab | Out-Null
try {
    foreach ($dir in 'Tools','Source','Binaries\Win64','Saved\Logs','Saved\Screenshots\WindowsEditor','Saved\Automation\Atlas22\session') {
        New-Item -ItemType Directory -Path "$lab\$dir" | Out-Null
    }
    foreach ($file in 'VerifyRegression.ps1','TestArtifacts.ps1','StorageBudget.ps1','DevelopmentStorage.ps1','RegressionInventory.ps1') {
        Copy-Item -LiteralPath "$PSScriptRoot\$file" -Destination "$lab\Tools"
    }
    [IO.File]::WriteAllText("$lab\Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll",'fixture')
    $prior="$saved\Screenshots\WindowsEditor\previous.png"
    [IO.File]::WriteAllBytes($prior,[byte[]]::new(101))
    [IO.File]::SetLastWriteTimeUtc($prior,[datetime]::UtcNow.AddHours(1))
    $log="$saved\Logs\InputTest-60.log"
    @'
param($Engine,[switch]$Inputs)
$location=Join-Path (Split-Path -Parent $PSScriptRoot) 'Saved'
[IO.File]::WriteAllBytes("$location\Screenshots\WindowsEditor\$scenario.png",[byte[]]::new(151))
[IO.File]::WriteAllBytes("$location\Automation\Atlas22\session\$scenario.bgra.part",[byte[]]::new(251))
$log="$location\Logs\InputTest-60.log"
if ($scenario -in 'Missing','Stale') {return}
if ($scenario -eq 'Timeout') {throw 'Timed out'}
if ($scenario -eq 'Crash') {throw 'Synthetic crash'}
if ($scenario -eq 'Partial') {[IO.File]::WriteAllText($log,'partial');return}
if ($scenario -eq 'Success') {[IO.File]::Move($log,"$location\Logs\InputTest-60-backup-2026.01.01-12.01.01.log")}
if ($scenario -eq 'Unknown') {
    $baseline=(Get-ChildItem "$location\DevelopmentStorage\regression-*.tsv" -File).FullName
    [IO.File]::Move($baseline,"$location\DevelopmentStorage\backup.tsv")
}
@('calibration cases=2','buffer checks=2','synthetic disconnect a kill=1',
  'simulated gamepad after flush b kill=2 valid=1','PASSED failures=0') |
    ForEach-Object {"LogTemp: Display: InputTest $_"} | Set-Content -LiteralPath $log
'@ | Set-Content -LiteralPath "$lab\Tools\VerifyRide.ps1"
    $cli="$lab\Tools\DevelopmentStorage.ps1"
    $total=0L
    foreach ($scenario in 'Missing','Stale','Partial','Timeout','Crash','Success','Unknown') {
        if ($scenario -eq 'Stale') {
            [IO.File]::WriteAllText($log,'stale')
            [IO.File]::SetLastWriteTimeUtc($log,[datetime]::UtcNow.AddHours(-1))
        }
        $thrown=$false
        try {& "$lab\Tools\VerifyRegression.ps1" -Only Input -Engine "$lab\Mock" 6>$null} catch {$thrown=$true}
        $recent=Get-ChildItem "$saved\Automation\Regression" -Directory | Sort-Object Name -Descending | Select-Object -First 1
        $result=Get-Content -Raw -LiteralPath "$($recent.FullName)\results.json" | ConvertFrom-Json
        $check=$result.tests | Where-Object id -eq 'Input'
        $pass=$scenario -in 'Success','Unknown'
        Assert-Accounting (($check.status -eq 'Passed') -eq $pass) "$scenario verdict"
        Write-Host "$scenario observed $($check.outputBytes) bytes ($($check.reason))"
        if ($scenario -eq 'Unknown') {
            Assert-Accounting ($thrown -and $check.storage -eq 'Incomplete' -and $null -eq $check.outputBytes) 'unknown without losing test result'
            $pending=(Get-Content -Raw "$saved\DevelopmentStorage\current.json" | ConvertFrom-Json).Entries[-1]
            Assert-Accounting ($pending.Open -and $pending.Regression) 'retain unmeasured reservation'
            $state=& $cli Status 3>$null
            Assert-Accounting ($state.State -eq 'PendingReview' -and $state.OpenOrIncomplete -eq 1 -and
                $state.ChargedBytes -eq ($total+$pending.Estimate)) 'unknown measurement blocks clean completion'
            [IO.File]::Move("$saved\DevelopmentStorage\backup.tsv","$saved\DevelopmentStorage\regression-$($pending.Id).tsv")
            $total+=$pending.Estimate
            $status=& $cli Status
            Assert-Accounting (!$status.OpenOrIncomplete -and $status.ChargedBytes -eq $total) 'recover incomplete measurement conservatively'
            continue
        }
        Assert-Accounting ($thrown -ne $pass -and $check.storage -eq 'Measured') "$scenario finalization"
        Assert-Accounting ($check.outputs -contains "$saved\Screenshots\WindowsEditor\$scenario.png" -and
            $check.outputs -contains "$saved\Automation\Atlas22\session\$scenario.bgra.part" -and
            $check.outputBytes -ge 402) "$scenario captures"
        Assert-Accounting ($prior -notin $check.outputs -and @($check.outputs -like '*.png').Count -eq 1) "$scenario excludes unchanged files"
        if ($scenario -eq 'Stale') {Assert-Accounting ($log -notin $check.outputs -and $check.reason -like '*Stale*') 'stale log excluded'}
        if ($scenario -eq 'Success') {
            Assert-Accounting ($log -in $check.outputs -and !($check.outputs -like '*-backup-*')) 'log rotation excluded'
        }
        $total+=$check.outputBytes
        $status=& $cli Status
        Assert-Accounting (!$status.OpenOrIncomplete -and $status.ChargedBytes -eq $total) "$scenario charged once"
    }
    . "$lab\Tools\TestArtifacts.ps1"
    # Simulate a stopped shell between launch and finally. The next status must
    # recover the nested file even though it exceeds the original estimate.
    $ticket=Start-MotoOutput $recent.FullName 32 'Synthetic interruption' -Regression
    $blocked=$false
    try {Start-MotoOutput $recent.FullName 128 'Concurrent case' -Regression} catch {$blocked=$true}
    Assert-Accounting $blocked 'shared capture roots held until reconciliation'
    $interrupted="$saved\Automation\Atlas22\session\abandoned.bgra"
    [IO.File]::WriteAllBytes($interrupted,[byte[]]::new(2048))
    Invoke-MotoLedger {$book.Entries[-1].Writer=0}
    $status=& $cli Status
    $total+=2048L
    Assert-Accounting (!$status.OpenOrIncomplete -and $status.ChargedBytes -eq $total) 'abandoned oversized output'
    Assert-Accounting ((& $cli Status).ChargedBytes -eq $total) 'idempotent reconciliation'
    $row=(Get-Content -Raw "$saved\DevelopmentStorage\current.json" | ConvertFrom-Json).Entries[-1]
    Assert-Accounting ($row.Kept -eq 2048 -and $row.OutputPaths -contains $interrupted) 'interrupted recording registered'
    Assert-Accounting (!(Get-ChildItem "$saved\DevelopmentStorage" -File -Filter 'regression-*.tsv')) 'settled snapshots retired'
    $refused=$false
    try {Start-MotoOutput $recent.FullName (5GB-$total+1L) 'Synthetic next case' 'test overflow'} catch {$refused=$true}
    Assert-Accounting $refused 'subsequent cumulative budget'
    Write-Host 'Offline regression accounting fixtures passed.'
} finally {
    if ($id -match '^[0-9a-f]{32}$' -and (Resolve-Path -LiteralPath $lab).Path -ceq "$parent\$id" -and
        !((Get-Item -LiteralPath $lab).Attributes -band [IO.FileAttributes]::ReparsePoint) -and
        !(Get-ChildItem -LiteralPath $lab -Recurse -Force -Attributes ReparsePoint)) {
        Remove-Item -LiteralPath $lab -Recurse -Force
    }
}
