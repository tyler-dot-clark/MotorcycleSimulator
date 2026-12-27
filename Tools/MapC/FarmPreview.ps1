# Offline helpers. Read only the named runs, never "latest" captures.
function Read-FarmPreview([string]$Folder, [string]$Variant, [int]$Hour, [switch]$Roadside01) {
    $body=Get-Content -LiteralPath "$Folder\run.log" -Raw
    if ($body -notmatch 'FireTowerTest PASSED checks=\d+ failures=0' -or $body -notmatch 'Log file closed' -or
        $body -match 'FireTowerTest FAILED|Marking Job Queue overflow|Page Pool overflow|Fatal error:') {
        throw "Incomplete or failed render in $Folder"
    }
    if ($body -notmatch 'BoathouseCrop BEND active=1' -or
        ($body -match 'Farm3E active=1') -ne ($Variant -eq 'B')) {throw "Unexpected variant for $Variant in $Folder"}
    if ($Variant -eq 'B') {
        if ($Roadside01 -and ($body -notmatch 'Roadside clipped patches=[1-9]' -or
            $body -notmatch 'FarmBound material=/Game/County/M_RoadsideLeaves texture=/Game/ArtLab/' -or
            $body -notmatch 'FarmDraw mesh=.*?material=/Game/County/M_RoadsideBough instances=[1-9]' -or
            $body -notmatch 'FarmDraw mesh=.*?material=/Game/County/M_RoadsideBlade instances=[1-9]' -or
            $body -notmatch 'Roadside trees submitted=[1-9]')) {throw "Missing Roadside vegetation in $Folder"}
        foreach ($binding in 'FarmOak active=1','FarmDraw mesh=/Game/ArtLab/Batch01/Meshes/SM_Oak .*?instances=[1-9]',
            'FarmBound material=/Game/County/M_Farm3ELane texture=/Game/ArtLab/',
            'FarmBound material=/Game/County/M_Farm3EField texture=/Game/ArtLab/') {
            if ($Roadside01) {$binding=$binding.Replace('M_Farm3E','M_Roadside')}
            if ($body -notmatch $binding) {throw "Missing runtime binding in $Folder ($binding)"}
        }
    }
    $views=[regex]::Matches($body,'Living view (Saddle_C1_(\d+)_FC\d+) .*?eye=\S+ aim=\S+ hour=(\S+)')
    if ($views.Count -ne 14) {throw "Expected 14 FarmViews in $Folder"}
    $frames=@(for ($i=0;$i -lt $views.Count;$i++) {
        $view=$views[$i]
        if ([int]$view.Groups[2].Value -ne $i -or [double]$view.Groups[3].Value -ne $Hour) {
            throw "Unexpected view order or lighting in $Folder"
        }
        $name=$view.Groups[1].Value
        $image=Get-Item -LiteralPath "$Folder\Saved\Screenshots\WindowsEditor\$name.png" -ErrorAction Stop
        if (!$image.Length) {throw "Empty image $name"}
        [pscustomobject]@{Name=$name;Pose=$view.Value;Url=([uri]$image.FullName).AbsoluteUri}
    })
    [pscustomobject]@{
        Frames=$frames
        Edition=if ($Roadside01) {'Roadside01'} else {$Variant}
        Profile=(Get-FileHash -LiteralPath "$Folder\Seed.sha256").Hash
        Module=(Get-Content -LiteralPath "$Folder\DLL.sha256" -Raw).Trim()
    }
}

function Write-FarmPreview($Captures, [string]$Area, [string]$Lighting, [string]$OutputFile,[switch]$Roadside01) {
    $pair=$Captures.Count -eq 2
    if ($pair -and $Roadside01 -and ($Captures.A.Edition -ne 'B' -or $Captures.B.Edition -ne 'Roadside01')) {
        throw 'Use Farm 3E B on the left and Roadside 01 on the right'
    }
    if ($pair -and ($Captures.A.Profile -ne $Captures.B.Profile -or $Captures.A.Module -ne $Captures.B.Module)) {
        throw 'Different profile or module in comparison'
    }
    $frames=@(for ($i=0;$i -lt 14;$i++) {
        $row=@{}
        foreach ($key in $Captures.Keys) {
            $frame=$Captures[$key].Frames[$i]
            if ($row.pose -and $row.pose -ne $frame.Pose) {throw "Camera mismatch at view $i"}
            $row.pose=$frame.Pose
            $row[$key]=$frame.Url
        }
        $row
    })
    $json=ConvertTo-Json -InputObject @{area=$Area;lighting=$Lighting;frames=$frames;roadside=[bool]$Roadside01} -Depth 4 -Compress
    $template=Get-Content -LiteralPath "$PSScriptRoot\FarmPreview.html" -Raw -Encoding UTF8
    $template.Replace('__PREVIEW_DATA__',$json.Replace('<','\u003c')) | Set-Content -LiteralPath $OutputFile -Encoding UTF8
}
