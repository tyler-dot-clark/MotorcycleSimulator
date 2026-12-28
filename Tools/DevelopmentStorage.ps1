# Explicit assignment boundary. Individual tests share current.json across processes.
[CmdletBinding()]
param(
    [Parameter(Position=0)][ValidateSet('Begin','Status','End','Extend','Run')][string]$Action='Status',
    [ValidatePattern('^[a-zA-Z0-9_-]{1,80}$')][string]$Assignment,
    [ValidateSet('Interactive','Integration','Overnight')][string]$Mode='Interactive',
    [ValidateRange(1,1024)][int]$LimitGiB,[string]$Authorization,[string]$Python,
    [string]$FilePath,[string]$Arguments,[string]$Purpose,[string]$Justification,[string]$ChecksRoot,
    [ValidateRange(1,1048576)][int]$EstimateMiB
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\TestArtifacts.ps1"

function Invoke-MotoReviews($Book) {
    if (!$Python) {
        $bundled=if ($env:UE59_ROOT) {$env:UE59_ROOT} else {"$env:USERPROFILE\Epic Games\UE_5.9"}
        $Python="$bundled\Engine\Binaries\ThirdParty\Python3\3.13\Win64\python.exe"
        if (!(Test-Path -LiteralPath $Python)) {$Python='python'}
    }
    # Pass this locked transaction's scope, including newly reconciled writers.
    $scope="$script:BudgetHome\scope-$([guid]::NewGuid().ToString('N')).json"
    $snapshot=@{assignment=$Book.Id;opened=([datetime]$Book.Opened).ToUniversalTime().ToString('o');entries=$Book.Entries}
    [IO.File]::WriteAllText($scope,($snapshot | ConvertTo-Json -Depth 6))
    try {
        $result=& $Python -B "$PSScriptRoot\RecordingLifecycle.py" housekeeping --apply --scope $scope
        if ($LASTEXITCODE -ne 0) {throw "Recording review incomplete: $result"}
    } finally {[IO.File]::Delete($scope)}
    $result | ConvertFrom-Json
}

if ($Action -eq 'Run') {
    # The child must write to the named fresh directory and wait for its own work.
    if (!$FilePath -or !$EstimateMiB -or !$Purpose -or (!$ChecksRoot -and !$Arguments.Contains('{Output}'))) {
        throw 'Provide a synchronous producer, {Output} placeholder, purpose and estimate.'
    }
    $id=[guid]::NewGuid().ToString('N')
    if ($ChecksRoot) {
        $folder=(Resolve-Path -LiteralPath $ChecksRoot).Path
        if (!$folder.EndsWith('\Support\Checks') -or !$folder.StartsWith("$script:BudgetRoot\Saved\")) {
            throw 'Use a local private Support\Checks directory'
        }
        if (Get-Process UnrealEditor*,MotorcycleSimulator*,UnrealBuildTool* -ErrorAction SilentlyContinue) {throw 'Unreal busy'}
    } else {
        $folder="$script:BudgetRoot\Saved\TestRecordings\$id"
        Assert-MotoLocal "$script:BudgetRoot\Saved"
        [void][IO.Directory]::CreateDirectory((Split-Path -Parent $folder))
        Assert-MotoLocal (Split-Path -Parent $folder)
        New-Item -ItemType Directory -Path $folder | Out-Null
    }
    if ($Arguments -match '-P021Capture\b' -and $EstimateMiB -lt 888) {throw 'Reserve at least 888 MiB for a P021 capture'}
    try {$ticket=Start-MotoOutput $folder ($EstimateMiB*1MB) $Purpose $Justification -Private:([bool]$ChecksRoot)}
    catch {
        if (!$ChecksRoot) {[IO.Directory]::Delete($folder,$false)}
        throw
    }
    $status='Failed'
    $child=$null
    try {
        if (!$ChecksRoot) {
            $owner=Invoke-MotoLedger {$book.Id}
            $origin=@{id=$id;producer='MotoSim-RecordingLifecycle';assignment=$owner;purpose=$Purpose}
            [IO.File]::WriteAllText("$folder\origin.json",($origin | ConvertTo-Json))
        }
        $child=Start-Process -FilePath $FilePath -ArgumentList $Arguments.Replace('{Output}',$folder) -WorkingDirectory $script:BudgetRoot -WindowStyle Hidden -PassThru
        Set-MotoChild $ticket $child
        while (!$child.WaitForExit(250)) {Watch-MotoOutput $ticket $child -Measure}
        if ($child.ExitCode -ne 0) {throw "Producer failed $($child.ExitCode)"}
        $actual=Measure-MotoTicket $ticket
        if (!$actual -or $actual -gt $ticket.Estimate) {throw "Unexpected output size $actual"}
        $status='Completed'
    } finally {
        $bytes=Measure-MotoTicket $ticket
        Complete-MotoOutput $ticket $status $bytes $bytes -Incomplete:($child -and !$child.HasExited)
        Write-Host "Output $folder ($bytes bytes)"
    }
    return
}

$settled=[Collections.Generic.List[object]]::new()
Invoke-MotoLedger {
    if ($Action -eq 'Begin') {
        if (!$Assignment) {throw 'Specify a unique assignment ID'}
        if ($book -and !$book.Closed -and ($book.Id -ne $Assignment -or $book.Mode -ne $Mode)) {
            throw "Finish $($book.Id) first. Do not reset a budget during an assignment."
        }
        if (!$book -or $book.Closed) {
            if (Test-Path -LiteralPath "$script:BudgetHome\closed-$Assignment.json") {throw 'Assignment already closed'}
            $book=New-MotoAssignment $Assignment $Mode
        }
    }
    if (!$book) {
        if ($Action -ne 'Status') {throw 'Begin an assignment first'}
        return [pscustomobject]@{State='No assignment';FreeBytes=Get-MotoFreeBytes}
    }
    if ($Assignment -and $book.Id -ne $Assignment) {throw 'Different assignment active'}
    if ($Action -eq 'Extend') {
        if ($book.Closed -or !$Assignment -or !$Authorization.Trim() -or $LimitGiB*1GB -le $book.Limit) {
            throw 'Specify active ID, larger limit and explicit owner approval reference'
        }
        $book.Limit=$LimitGiB*1GB
        $book.Approvals+=@([pscustomobject]@{Reference=$Authorization;Limit=$book.Limit;Utc=[datetime]::UtcNow.ToString('o')})
    }
    $pending=0
    $retained=0L
    foreach ($entry in $book.Entries) {
        if ($entry.Open) {
            $pending++
            # Never reclaim reservations based on elapsed time or kill by stale PID.
            $alive=@(foreach ($n in $entry.Writer,$entry.Child) {
                if ($n) {try {[Diagnostics.Process]::GetProcessById($n).Id} catch [ArgumentException] {}}
            })
            if (!$alive.Count -and !(Get-Process UnrealEditor*,MotorcycleSimulator*,UnrealBuildTool* -ErrorAction SilentlyContinue)) {
                try {
                    if ($entry.Regression) {
                        $delta=Get-MotoRegressionInventory $entry
                        $observed=$delta.Bytes
                        Set-MotoInventoryScope $entry $delta.Paths
                        $settled.Add($entry)
                    } else {
                        $observed=Measure-MotoTicket $entry
                        Set-MotoInventoryScope $entry
                    }
                } catch {
                    Write-Warning "Storage unknown for $($entry.Id). Reservation held. $_"
                    continue
                }
                $entry.Status='Interrupted (recovered inventory)'
                $entry.Generated=[math]::Max([long]$entry.Estimate,[math]::Max([long]$entry.Generated,[long]$observed))
                $entry.Kept=$observed
                $entry.Open=$false
                $pending--
            }
        }
        $retained+=[long]$entry.Kept+$entry.Cache
    }
    $free=Get-MotoFreeBytes
    if ($free -lt 31GB) {Write-Warning 'Low space. Stop large outputs and review storage.'}
    if (!$book.Closed -and ($Action -in 'Begin','End' -or $free -lt 31GB)) {
        try {
            if ($pending) {throw 'Open writers or unresolved output. Inspect the current ledger before cleanup.'}
            if (Get-Process UnrealEditor*,MotorcycleSimulator*,UnrealBuildTool* -ErrorAction SilentlyContinue) {
                throw 'Leave the active session alone. Run housekeeping once it finishes.'
            }
            $review=Invoke-MotoReviews $book
            if ($null -eq $review.unreviewed -or !$review.inventoryComplete) {throw 'Incomplete recording inventory'}
        } catch {
            $review=[pscustomobject]@{errors=1;inventoryComplete=$false;notes=@("$($_.Exception.Message)")}
        }
        $book.Housekeeping+=@($review)
        $free=Get-MotoFreeBytes
        if ($review.errors -or $review.viewerIssues -or $review.pending -or $review.unreviewed -or
            $review.uncertain -or !$review.inventoryComplete) {
            Write-Warning "Pending review for $($book.Id). $($review.notes -join ' ')"
        } elseif ($Action -eq 'End') {
            $book.Closed=$true
            $book | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath "$script:BudgetHome\closed-$($book.Id).json" -Encoding UTF8
        }
    }
    if ($pending) {Write-Warning 'Output inventory incomplete. Open reservations remain charged.'}
    $last=$book.Housekeeping[-1]
    $state=if ($book.Closed) {'Closed'} elseif ($pending -or $last.errors -or $last.viewerIssues -or
        $last.pending -or $last.unreviewed -or $last.uncertain) {'PendingReview'} else {'Open'}
    [pscustomobject]@{Assignment=$book.Id;Mode=$book.Mode;Closed=$book.Closed;State=$state;FreeBytes=$free;Limit=$book.Limit
        ChargedBytes=Get-MotoUsage $book;ObservedRetainedAtFinalization=$retained;OpenOrIncomplete=$pending
        Runs=$book.Entries.Count;LastReview=$book.Housekeeping[-1]}
}
foreach ($entry in $settled) {Remove-MotoRegressionSnapshot $entry}
