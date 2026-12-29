# Offline evidence check. Never connect, retry or launch an editor from a handoff.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Record,
      [Parameter(Mandatory)][string]$Revision,
      [Parameter(Mandatory)][string]$Context,
      [Parameter(Mandatory)][string[]]$Milestone)
$ErrorActionPreference='Stop'
function Require-Note($row, [string[]]$fields) {
    foreach ($key in $fields) {
        if ($row.$key -isnot [string] -or [string]::IsNullOrWhiteSpace($row.$key)) {throw "Missing $key"}
    }
}
$file=Get-Item -LiteralPath $Record
$rows=@(Get-Content -LiteralPath $file.FullName -Raw -Encoding UTF8 | ConvertFrom-Json)
$pending=@()
$seen=@{}
foreach ($row in $rows) {
    Require-Note $row 'Milestone','Revision','Context','Status','Client','Operation','Target','Result','Decision','Runtime'
    $name=$row.Milestone
    if ($seen.ContainsKey($name)) { throw "Duplicate milestone $name" }
    $seen[$name]=$true
    if ($row.Revision -cne $Revision -or $row.Context -cne $Context) {throw "Stale evidence for $name"}
    if ($row.Status -in 'Runtime or offline only','Blocked or unavailable') {
        Require-Note $row 'Reason','Alternate'
        if ($row.Status -eq 'Blocked or unavailable') {$pending+=$name}
        continue
    }
    $client= switch -Exact ($row.Status) {
        'Verified via registered MCP' {'registered'}
        'Verified via repository MCP probe' {'probe'}
        default {throw "Unsupported status for $name"}
    }
    Require-Note $row 'Evidence','SHA256','Level','Project','Session'
    if ($row.Client -ne $client -or $row.Project -cne (Resolve-Path (Join-Path $PSScriptRoot '..\MotorcycleSimulator.uproject')).Path -or
        $row.Level -notmatch '^/Game/.+' -or $row.Target -notmatch '^/Game/.+' -or
        $row.Operation -notmatch '^(GetMaterialSlots|GetMaterial|GetLodCount|GetTriangleCount|GetUsedMaterials|GetCanonicalActorState)$') {
        throw "Unsupported object read for $name"
    }
    $path=Join-Path $file.DirectoryName $row.Evidence
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $row.SHA256) {throw "Evidence changed for $name"}
    $proof=Get-Content -LiteralPath $path -Encoding UTF8 -Raw | ConvertFrom-Json
    foreach ($key in 'Revision','Context','Project','Session','Client','Level') {
        if ($proof.$key -cne $row.$key) {throw "Mismatched $key for $name"}
    }
    if ($proof.Playing -isnot [bool] -or $proof.Playing -or $proof.Denied -or $proof.Error) {throw "Unsafe editor context for $name"}
    $out=$proof.Output
    if (!$out -or $out.isError -or $out.error) {throw "Missing successful result for $name"}
    if ($client -eq 'probe') {
        if ($out.Status -ne 'Inspected' -or $out.Level -cne $row.Level -or $out.Mesh -cne $row.Target -or
            "$($out.EditorPid)" -cne $row.Session -or $out.Playing -isnot [bool] -or $out.Playing -or
            $out.Project -cne $row.Project) {throw "Invalid probe result for $name"}
        $value=switch ($row.Operation) {
            GetMaterialSlots {$out.Slots}
            GetLodCount {$out.Lods}
            GetTriangleCount {$out.TrianglesLOD0}
            default {throw 'Unsupported probe operation'}
        }
    } else {
        if ($proof.Operation -cne $row.Operation -or $proof.Target -cne $row.Target) {throw "Wrong registered read for $name"}
        $value=$out.returnValue
    }
    if (!$value -or ($value | ConvertTo-Json -Compress -Depth 12) -cne $row.Result) {throw "Unsubstantiated result for $name"}
}
if (!$Milestone.Count) {throw 'Supply required milestones'}
foreach ($name in $Milestone) {if (!$seen.ContainsKey($name)) {throw "Missing milestone $name"}}
[pscustomobject]@{Checks=$seen.Count;Open=$pending;Complete=($pending.Count -eq 0)}
