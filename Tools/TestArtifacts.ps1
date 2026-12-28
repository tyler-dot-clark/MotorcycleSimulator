# Private scratch for the current invocation only. Never discover old cleanup targets on disk.
$script:MotoRoot=Split-Path -Parent $PSScriptRoot
$script:MotoRuns=@{}
. "$PSScriptRoot\StorageBudget.ps1"

function Assert-MotoLocal([string]$Path) {
    $root=$script:MotoRoot
    if ([IO.Path]::GetFullPath($Path) -cne $Path -or
        !$Path.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)) {throw "Outside checkout: $Path"}
    for ($p=$Path; $p.Length -gt $root.Length; $p=[IO.Path]::GetDirectoryName($p)) {
        $attr=[IO.File]::GetAttributes($p)
        if (($attr -band [IO.FileAttributes]::ReparsePoint) -or ($attr -band [IO.FileAttributes]::Offline)) {
            throw "Linked or offline path: $p"
        }
    }
}

function Get-MotoFiles([string]$Path) {
    Assert-MotoLocal $Path
    foreach ($item in ([IO.DirectoryInfo]::new($Path)).EnumerateFileSystemInfos()) {
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {throw "Link in test tree: $item"}
        if ($item -is [IO.DirectoryInfo]) {Get-MotoFiles $item.FullName} else {$item}
    }
}

function New-MotoTestRun([string]$Folder) {
    $parent=Join-Path $script:MotoRoot 'Saved\SaddleGap01\Runs'
    if ([IO.Path]::GetDirectoryName($Folder) -cne $parent -or
        [IO.Path]::GetFileName($Folder) -notmatch "^\d{8}-\d{6}-$PID-(Check|Views|Pace|Traverse|Film)[0-4]?(-[0-9.]+){0,2}(-Down)?(-[A-Za-z0-9_]+)?$") {
        throw 'Expected a new automated run in this checkout'
    }
    Assert-MotoLocal (Split-Path -Parent $parent)
    if (![IO.Directory]::Exists($parent)) {[void][IO.Directory]::CreateDirectory($parent)}
    Assert-MotoLocal $parent
    # No -Force. Existing profiles, including interrupted runs, are never adopted.
    New-Item -ItemType Directory -Path $Folder -ErrorAction Stop | Out-Null
    $script:MotoRuns[$Folder]=@{Created=[IO.Directory]::GetCreationTimeUtc($Folder);Audio=@{}}
}

function Register-MotoAudio([string]$Folder,[string]$Seed) {
    $run=$script:MotoRuns[$Folder]
    if (!$run -or $Seed -notin @("$script:MotoRoot\Saved\ArtLab01\Seed","$script:MotoRoot\LocalBuilds\SaddleGap01\Saved")) {
        throw 'Unknown run or seed'
    }
    $dst=$Folder+'\Saved'
    foreach ($sub in 'EngineAudio','MenuMusic','ImpactAudio','FlintEnvironment') {
        if (![IO.Directory]::Exists("$dst\$sub")) {continue}
        foreach ($file in (Get-MotoFiles "$dst\$sub")) {
            if ($file.Extension -ne '.wav') {continue}
            $key=$file.FullName.Substring($dst.Length+1)
            $source=Join-Path $Seed $key
            Assert-MotoLocal $source
            $digest=(Get-FileHash -LiteralPath $source -Algorithm SHA256 -ErrorAction Stop).Hash
            if ((Get-FileHash -LiteralPath $file.FullName -ErrorAction Stop).Hash -ne $digest) {
                throw "Seed copy mismatch: $key"
            }
            $run.Audio[$key]=@{Source=$source;Hash=$digest;Ticks=$file.LastWriteTimeUtc.Ticks}
        }
    }
}

function Complete-MotoTestRun([string]$Folder,[string]$Result,[switch]$Keep) {
    $run=$script:MotoRuns[$Folder]
    if (!$run) {throw 'No live ownership of this test run'}
    $script:MotoRuns.Remove($Folder)
    Assert-MotoLocal $Folder
    if ([IO.Directory]::GetCreationTimeUtc($Folder) -ne $run.Created) {throw 'Test folder changed'}
    $files=@(Get-MotoFiles $Folder)
    $summary=[ordered]@{Policy='Retain';BytesBefore=[long]0;BytesKept=[long]0;BytesRemoved=[long]0
        NewCacheBytes=[long]0;Removed=0;EmptyFolders=0;Protected=0}
    foreach ($f in $files) {$summary.BytesBefore+=$f.Length}
    $summary.BytesKept=$summary.BytesBefore
    if ($Result -cne 'Passed' -or $Keep -or (Test-Path -LiteralPath "$Folder\.keep")) {return $summary}

    $summary.Policy='VerifiedScratch'
    $saved=$Folder+'\Saved'
    $dirs=[Collections.Generic.HashSet[string]]::new()
    $journal=Join-Path $Folder 'scratch.jsonl'
    if (Test-Path -LiteralPath $journal) {throw 'Existing scratch journal. Retaining run.'}
    foreach ($file in $files) {
        $path=$file.FullName
        if (!$path.StartsWith($saved+'\',[StringComparison]::OrdinalIgnoreCase)) {continue}
        $key=$path.Substring($saved.Length+1)
        $audio=$run.Audio[$key]
        $shader=$key -match '^ShaderDebugInfo\\(?:[^\\]+\\)+DDCKey-Editor\.txt$'
        if (!$audio -and !$shader) {continue}
        try {
            Assert-MotoLocal $path
            $current=Get-Item -LiteralPath $path -Force -ErrorAction Stop
            if ($current.LinkType -or $current.IsReadOnly -or !$current.Length) {throw 'linked, read-only or empty'}
            $hash=(Get-FileHash -LiteralPath $path -Algorithm SHA256 -ErrorAction Stop).Hash
            if ($audio) {
                if ($hash -ne $audio.Hash -or $current.LastWriteTimeUtc.Ticks -ne $audio.Ticks) {throw 'changed audio'}
                $source=$audio.Source
            } else {
                # Retain one independent diagnostic per digest, even across batches.
                $cache=Join-Path $script:MotoRoot 'Saved\ShaderRepresentatives'
                if (![IO.Directory]::Exists($cache)) {[void][IO.Directory]::CreateDirectory($cache)}
                Assert-MotoLocal $cache
                $source=Join-Path $cache "$hash.txt"
                if (![IO.File]::Exists($source)) {
                    [IO.File]::Copy($path,$source,$false)
                    $summary.NewCacheBytes+=$current.Length
                }
            }
            Assert-MotoLocal $source
            if ((Get-FileHash -LiteralPath $source -Algorithm SHA256 -ErrorAction Stop).Hash -ne $hash) {throw 'source changed'}
            if ((Test-Path -LiteralPath "$Folder\.keep") -or [IO.File]::GetLastWriteTimeUtc($path) -ne $current.LastWriteTimeUtc) {
                throw 'pinned or modified'
            }
            # Journal the exact restore source before removal. A failed delete can leave the copy present.
            $row=[ordered]@{Copy=$key;Source=$source.Substring($script:MotoRoot.Length+1);SHA256=$hash;Bytes=$current.Length}
            if (Test-Path -LiteralPath $journal) {Assert-MotoLocal $journal}
            $row | ConvertTo-Json -Compress | Add-Content -LiteralPath $journal -Encoding UTF8 -ErrorAction Stop
            [IO.File]::Delete($path)
            $summary.Removed++
            $summary.BytesRemoved+=$current.Length
            for ($dir=$file.DirectoryName;$dir.Length -gt $saved.Length;$dir=[IO.Path]::GetDirectoryName($dir)) {
                [void]$dirs.Add($dir)
            }
        } catch {
            $summary.Protected++
            Write-Warning "Retained scratch candidate $key ($($_.Exception.Message))"
        }
    }
    foreach ($extra in 'Saved\Collections','Intermediate\Sandboxes','Intermediate') {[void]$dirs.Add("$Folder\$extra")}
    foreach ($dir in ($dirs | Sort-Object Length -Descending)) {
        if (![IO.Directory]::Exists($dir)) {continue}
        Assert-MotoLocal $dir
        if (![IO.Directory]::EnumerateFileSystemEntries($dir).GetEnumerator().MoveNext()) {
            [IO.Directory]::Delete($dir,$false)
            $summary.EmptyFolders++
        }
    }
    $summary.BytesKept-=$summary.BytesRemoved
    if ([IO.File]::Exists($journal)) {$summary.BytesKept+=[IO.FileInfo]::new($journal).Length}
    $summary
}
