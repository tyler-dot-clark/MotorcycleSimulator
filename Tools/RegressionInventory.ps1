# Regression cases share Unreal output paths. Persist a pre-launch snapshot so
# Status can reconstruct the same delta if the invoking shell goes away.
function Get-MotoRegressionSnapshotPath($Ticket) {
    if ($Ticket.Id -cnotmatch '^[0-9a-f]{32}$') {throw 'Invalid regression reservation'}
    Join-Path $script:BudgetHome "regression-$($Ticket.Id).tsv"
}

function Get-MotoRegressionFiles($Ticket) {
    $saved=Join-Path $script:BudgetRoot 'Saved'
    Assert-MotoLocal $Ticket.Folder
    if ([IO.Path]::GetDirectoryName($Ticket.Folder) -ne "$saved\Automation\Regression") {
        throw 'Unexpected regression report directory'
    }
    $files=@{}
    $dirs=[Collections.Generic.Stack[IO.DirectoryInfo]]::new()
    $dirs.Push([IO.DirectoryInfo]::new($saved))
    while ($dirs.Count) {
        $dir=$dirs.Pop()
        foreach ($item in $dir.EnumerateFileSystemInfos()) {
            if ($item -is [IO.DirectoryInfo]) {
                if ($dir.FullName -eq $saved -and $item.Name -notin 'Automation','Logs','Screenshots','Profiling',
                    'Crashes','ShaderDebugInfo','VideoCaptures','MovieRenders') {continue}
                if ($dir.FullName -eq "$saved\Automation\Regression" -and $item.FullName -ne $Ticket.Folder) {continue}
            }
            if ($item.Attributes -band ([IO.FileAttributes]::ReparsePoint -bor [IO.FileAttributes]::Offline)) {
                throw "Cannot measure linked or offline output $($item.FullName)"
            }
            if ($item -is [IO.DirectoryInfo]) {$dirs.Push($item);continue}
            # The summary is rewritten repeatedly for the whole suite, outside individual case totals.
            if ($item.FullName -eq "$($Ticket.Folder)\results.json") {continue}
            $key=$item.FullName.Substring($saved.Length+1)
            $files[$key]="$($item.Length)|$($item.LastWriteTimeUtc.Ticks)|$($item.CreationTimeUtc.Ticks)"
        }
    }
    $files
}

function Initialize-MotoRegressionInventory($Ticket) {
    $path=Get-MotoRegressionSnapshotPath $Ticket
    $before=Get-MotoRegressionFiles $Ticket
    $stream=[IO.File]::Open($path,'CreateNew','Write','None')
    try {
        $writer=[IO.StreamWriter]::new($stream)
        try {
            foreach ($key in $before.Keys) {$writer.WriteLine($key+"|"+$before[$key])}
        } finally {$writer.Dispose()}
    } finally {$stream.Dispose()}
    $Ticket | Add-Member NoteProperty RegressionHash (Get-FileHash -LiteralPath $path -ErrorAction Stop).Hash
}

function Get-MotoRegressionInventory($Ticket) {
    $path=Get-MotoRegressionSnapshotPath $Ticket
    Assert-MotoLocal $path
    if (!$Ticket.RegressionHash -or (Get-FileHash -LiteralPath $path -ErrorAction Stop).Hash -ne $Ticket.RegressionHash) {
        throw 'Regression baseline changed. Keep reservation pending review.'
    }
    $before=@{}
    foreach ($line in [IO.File]::ReadLines($path)) {
        $key,$stamp=$line.Split([char[]]'|',2)
        $before[$key]=$stamp
    }
    $after=Get-MotoRegressionFiles $Ticket
    $paths=[Collections.Generic.List[string]]::new()
    $bytes=0L
    foreach ($key in $after.Keys) {
        if ($before[$key] -eq $after[$key]) {continue}
        # Unreal rotates an old log on startup. Its original contents were already accounted for.
        if ($key -match '^(Logs\\.+)-backup-[\d.-]+(\.[^.]+)$' -and
            $before[$Matches[1]+$Matches[2]] -eq $after[$key]) {continue}
        $paths.Add("$script:BudgetRoot\Saved\$key")
        $bytes+=[long]($after[$key].Split('|')[0])
    }
    [pscustomobject]@{Bytes=$bytes;Paths=$paths.ToArray()}
}

function Remove-MotoRegressionSnapshot($Ticket) {
    $path=Get-MotoRegressionSnapshotPath $Ticket
    Assert-MotoLocal $path
    if ($Ticket.RegressionHash -and (Get-FileHash -LiteralPath $path -ErrorAction Stop).Hash -eq $Ticket.RegressionHash) {
        [IO.File]::Delete($path)
    }
}
