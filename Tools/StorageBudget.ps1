# One atomic ledger per checkout. Never infer a new assignment from PID, day or branch.
$script:BudgetRoot=Split-Path -Parent $PSScriptRoot
$script:BudgetHome=Join-Path $script:BudgetRoot 'Saved\DevelopmentStorage'
. "$PSScriptRoot\RegressionInventory.ps1"

function Get-MotoFreeBytes {
    [IO.DriveInfo]::new([IO.Path]::GetPathRoot($script:BudgetRoot)).AvailableFreeSpace
}

function Measure-MotoOutput([string]$Folder) {
    [long]$bytes=0
    foreach ($file in (Get-MotoFiles $Folder)) {$bytes+=$file.Length}
    $bytes
}

function Measure-MotoTicket($Ticket) {
    if ($Ticket.Regression) {return (Get-MotoRegressionInventory $Ticket).Bytes}
    if (!$Ticket.PrivateRoot) {return Measure-MotoOutput $Ticket.Folder}
    # Private verification launchers allocate one new profile per invocation.
    # Ignore existing profiles and never register them as cleanup candidates.
    Assert-MotoLocal $Ticket.PrivateRoot
    [long]$bytes=0
    foreach ($dir in [IO.Directory]::EnumerateDirectories($Ticket.PrivateRoot)) {
        if ([IO.Path]::GetFileName($dir) -notin $Ticket.Existing) {$bytes+=Measure-MotoOutput $dir}
    }
    $bytes
}

function Set-MotoInventoryScope($Row,[string[]]$Paths) {
    # Freeze the actual output scope. A second private run can share this parent.
    if ($Row.Regression) {
        $Row | Add-Member NoteProperty OutputPaths @($Paths | Where-Object {$_}) -Force
    } elseif ($Row.PrivateRoot) {
        Assert-MotoLocal $Row.PrivateRoot
        $profiles=@([IO.Directory]::EnumerateDirectories($Row.PrivateRoot) |
            Where-Object {[IO.Path]::GetFileName($_) -notin $Row.Existing})
        $Row | Add-Member NoteProperty Profiles $profiles -Force
    }
}

function Invoke-MotoLedger([scriptblock]$Transaction) {
    $homeDir=$script:BudgetHome
    Assert-MotoLocal (Split-Path -Parent $homeDir)
    [void][IO.Directory]::CreateDirectory($homeDir)
    Assert-MotoLocal $homeDir
    $file="$homeDir\current.json"
    $lock=[IO.File]::Open("$homeDir\writer.lock",'OpenOrCreate','ReadWrite','None')
    try {
        $book=$null
        if ([IO.File]::Exists($file)) {
            Assert-MotoLocal $file
            $book=Get-Content -LiteralPath $file -Raw | ConvertFrom-Json -ErrorAction Stop
            if (!$book.Id -or !$book.Limit -or $book.Version -ne 1) {throw 'Invalid storage ledger'}
        }
        # Dot source for Begin and first-use initialization in this transaction.
        . $Transaction
        if (!$book) {return}
        $temp="$homeDir\$([guid]::NewGuid()).tmp"
        [IO.File]::WriteAllText($temp,($book | ConvertTo-Json -Depth 8),[Text.UTF8Encoding]::new($true))
        if ([IO.File]::Exists($file)) {
            [IO.File]::Replace($temp,$file,"$homeDir\previous.json")
        } else {[IO.File]::Move($temp,$file)}
    } finally {$lock.Dispose()}
}

function New-MotoAssignment($Name,$Mode) {
    $limit=if ($Mode -eq 'Overnight') {15GB} else {5GB}
    [pscustomobject]@{Version=1;Id=$Name;Mode=$Mode;Limit=$limit;Approvals=@();Opened=[datetime]::UtcNow.ToString('o')
        Closed=$false;StartFree=Get-MotoFreeBytes;Entries=@();Housekeeping=@()}
}

function Get-MotoUsage($Book) {
    [long]$total=0
    foreach ($item in $Book.Entries) {
        if ($item.Open -or $null -eq $item.Generated) {
            $total+=[math]::Max([long]$item.Estimate,[long]$item.Generated)
        } else {$total+=$item.Generated}
    }
    $total
}

function Start-MotoOutput([string]$Folder,[long]$Estimate,[string]$Purpose,[string]$Justification='',[long]$BatchRoom=0,[switch]$Private,[switch]$Regression) {
    Assert-MotoLocal $Folder
    if ($Estimate -le 0 -or !$Purpose.Trim()) {throw 'Specify output estimate and purpose'}
    if ($Estimate -ge 512MB) {Write-Warning "Large projected test output: $Estimate bytes"}
    if ($Estimate -ge 1GB -and !$Justification.Trim()) {throw 'At least 1 GiB requires -Justification'}
    Invoke-MotoLedger {
        if (!$book -or $book.Closed) {$book=New-MotoAssignment "automatic-$([guid]::NewGuid().ToString('N'))" Interactive}
        $room=$book.Limit-(Get-MotoUsage $book)
        if ($BatchRoom -gt 0) {$room=[Math]::Min([long]$BatchRoom,[long]$room)}
        $free=Get-MotoFreeBytes
        foreach ($item in $book.Entries) {
            if ($item.Open) {$free-=$item.Estimate}
            if ($item.Open -and (($Regression -and $item.Regression) -or ($Private -and $item.PrivateRoot -eq $Folder))) {
                throw 'Reconcile the prior writer before reusing shared outputs.'
            }
        }
        $room=[Math]::Min([long]$room,[long]($free-30GB-256MB))
        if ($Estimate -gt $room) {
            throw "Storage preflight refused $Estimate bytes, $room available above reserve. Check Status and housekeeping."
        }
        # Bound overrun by reservation. Other concurrent writers can reserve the remainder.
        $ticket=[pscustomobject]@{Id=[guid]::NewGuid().ToString('N');Folder=$Folder;Estimate=$Estimate
            Purpose=$Purpose;Justification=$Justification;Started=[datetime]::UtcNow.ToString('o')
            Writer=$PID;Child=0;Open=$true;Status='Reserved';Generated=$null;Kept=$null;Cache=0L}
        if ($Private) {
            $ticket | Add-Member NoteProperty PrivateRoot $Folder
            $ticket | Add-Member NoteProperty Existing @([IO.Directory]::EnumerateDirectories($Folder) | ForEach-Object {[IO.Path]::GetFileName($_)})
        }
        if ($Regression) {
            $ticket | Add-Member NoteProperty Regression $true
            Initialize-MotoRegressionInventory $ticket
        }
        $book.Entries+=@($ticket)
        $ticket
    }
}

function Set-MotoChild($Ticket,$Process) {
    if (!$Process.Id) {return}
    Invoke-MotoLedger {
        $row=$book.Entries | Where-Object Id -eq $Ticket.Id
        if (!$row.Open) {throw 'Missing storage reservation'}
        $row.Child=$Process.Id
    }
}

function Complete-MotoOutput($Ticket,$Status,$Generated,$Kept,[long]$Cache=0,[switch]$Incomplete,[string[]]$Paths) {
    if (!$Ticket) {return}
    Invoke-MotoLedger {
        $row=$book.Entries | Where-Object Id -eq $Ticket.Id
        if (!$row.Open) {throw 'Missing or settled storage reservation'}
        $row.Status=$Status
        $row.Generated=$Generated
        $row.Kept=$Kept
        $row.Cache=$Cache
        $row.Open=$Incomplete -or $null -eq $Generated -or $null -eq $Kept
        if ($row.Open) {$row.Writer=0}
        else {Set-MotoInventoryScope $row $Paths}
        if ($Generated -ge 512MB) {Write-Warning "Large actual test output: $Generated bytes"}
    }
}

function Watch-MotoOutput($Ticket,$Process,[switch]$Measure) {
    # Only the child just launched for this isolated test. Never kill by name or a persisted PID.
    $free=Get-MotoFreeBytes
    $bytes=if ($Measure) {Measure-MotoTicket $Ticket} else {0L}
    if ($free -le 30GB+256MB -or $bytes -ge $Ticket.Estimate) {
        if (!$Process.HasExited) {
            $Process.Kill()
            [void]$Process.WaitForExit(10000)
        }
        throw "Stopped isolated test at storage guard. Free=$free output=$bytes. Retain partial results."
    }
}

function Get-MotoProjection($Mode,$Extra,$CsvFrames,$EstimateMiB) {
    # Includes profile, diagnostics, log and small outputs. Reserve one uncompressed RGBA image per pose.
    [long]$n=96MB
    if ($Mode -eq 'Views' -or $Extra -match '-StandViews\b') {$n+=192MB}
    if ($Mode -eq 'Film') {$n+=160MB}
    if ($Extra -match '(?:^|\s)-P021Capture\b') {$n+=960L*360*4*600}
    if ($Extra -match '(?:^|\s)-FarmClip\b') {$n+=512MB}
    if ($Extra -match '(?:^|\s)-SaddleContinuity\b') {
        if ($Extra -notmatch '-SaddlePath=(?:"([^"]+)"|(\S+))') {throw 'Specify the capture pose list'}
        $poses=if ($Matches[1]) {$Matches[1]} else {$Matches[2]}
        foreach ($line in Get-Content -LiteralPath $poses -ErrorAction Stop) {
            $kind=[int](($line.Trim() -split '\s+')[-1])
            if ($kind -gt 0) {$n+=9MB}
            if ($kind -eq 1) {$n+=9MB}
        }
    }
    $n+=[long]$CsvFrames*64KB
    [Math]::Max($n,[long]$EstimateMiB*1MB)
}
