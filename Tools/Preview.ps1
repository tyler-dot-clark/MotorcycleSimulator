# Fast FarmViews stills using the installed Development Editor module and isolated rider seed.
[CmdletBinding(DefaultParameterSetName='Single')]
param(
    [Parameter(ParameterSetName='Editor',Mandatory)][switch]$InspectEditor,
    [Parameter(ParameterSetName='Editor')][string]$ExpectedLevel,
    [switch]$KeepArtifacts,
    [ValidateSet('Farm','Barn','Branches','Gates','Junctions','Roadside')][string]$Area='Farm',
    [Parameter(ParameterSetName='Single')][switch]$Roadside01,
    [Parameter(ParameterSetName='Pair',Mandatory)][switch]$Compare,
    [Parameter(ParameterSetName='Single')][ValidateSet('A','B')][string]$Variant='B',
    [ValidateSet('Daylight','GoldenHour','Sunrise','Night')][string]$Lighting='Daylight'
)
$ErrorActionPreference='Stop'
if ($InspectEditor) {
    & "$PSScriptRoot\EditorContext.ps1" -ExpectedLevel $ExpectedLevel
    return
}
if (Get-Process UnrealEditor,UnrealEditor-Cmd,MotorcycleSimulator,UnrealBuildTool -ErrorAction SilentlyContinue) {
    throw 'Unreal is occupied. Leave rides alone. For editor work use the native MCP tools or Preview.ps1 -InspectEditor.'
}
$started=[datetime]::UtcNow
. "$PSScriptRoot\MapC\FarmPreview.ps1"
. "$PSScriptRoot\TestArtifacts.ps1"
$root=Split-Path -Parent $PSScriptRoot
$data="$root\Saved\Land11\Yard07"
$skin="$root\Saved\Land12\Turn\Landing.bin"
$hour=@{Daylight=12;GoldenHour=18;Sunrise=6;Night=22}[$Lighting]
$camera=@{Farm='';Barn=' -FarmBarn';Branches=' -FarmBranches';Gates=' -FarmFittings';Junctions=' -FarmNodes'}[$Area]
$flags='-DisablePython -PaddlesParking -PaddlesMargins -RoadSkin="'+$skin+'" -BoathouseCropTrial -FarmViews -FarmInventory'+$camera
$variants=if ($Compare) {'A','B'} else {$Variant.ToUpperInvariant()}
if ($Area -eq 'Roadside') {$flags+=' -RoadsideViews'}
if ($Roadside01) {
    if ($Variant -ne 'B') {throw 'Roadside 01 requires variant B'}
    $flags+=' -Roadside01'
}
$edition=if ($Roadside01) {'Roadside 01'} else {'Farm 3E'}

# Record the important local inputs separately from HEAD. This is a guard
# against mixing revisions mid-comparison, not a complete dependency graph.
function Get-PreviewInputs {
    $files=@("$data\Surface.json",$skin,"$root\Saved\ArtLab01\Seed.sha256",
        "$root\Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll")
    if ('B' -in $variants) {
        $prefix=if ($Roadside01) {'Roadside'} else {'Farm3E'}
        if ($Roadside01) {
            foreach ($name in 'Bough','Leaves','Blade') {$files+="$root\Content\County\M_Roadside$name.uasset"}
        }
        $files+="$root\Content\County\M_$($prefix)Lane.uasset","$root\Content\County\M_$($prefix)Field.uasset",
            "$root\Content\ArtLab\Batch01\Meshes\SM_Oak.uasset"
        $files+=(Get-ChildItem -LiteralPath "$root\Content\ArtLab" -File -Recurse).FullName
    }
    $hashes=[ordered]@{}
    foreach ($file in ($files | Sort-Object -Unique)) {
        $hashes[$file.Substring($root.Length+1)]=(Get-FileHash -LiteralPath $file).Hash
    }
    $hashes
}

$id=[guid]::NewGuid().ToString('N').Substring(0,8)
$dir=New-Item -ItemType Directory -Path ("$root\Saved\Previews\{0:yyyyMMdd-HHmmss}-$Area-$id" -f (Get-Date))
$report=Join-Path $dir.FullName 'preview.json'
$page=Join-Path $dir.FullName 'index.html'
$receipt=[ordered]@{Purpose="Visual preview $Area $Lighting $($variants -join '/') $edition";StartedUtc=$started.ToString('o')
    Result='Incomplete';Inputs=$null;Batches=@{}}
$captures=@{}
$ticket=Start-MotoOutput $dir.FullName 2MB $receipt.Purpose
try {
    $receipt.Inputs=Get-PreviewInputs
    foreach ($v in $variants) {
        $extra=$flags
        if ($v -eq 'B') {$extra+=' -FlintCountyFarm3E'}
        $options=@{Personal=$true;Farm3ESeed=$true;Data=$data;Runs="Views4-$hour-Down";Label="PV$id$v";KeepArtifacts=$KeepArtifacts
            Extra=$extra;Purpose="Preview $Area $Lighting $v $edition";PassThru=$true;NoDevicePoll=$true}
        $batch=& "$PSScriptRoot\SaddleGap\verify.ps1" @options
        $receipt.Batches[$v]=$batch
        $plan=Get-Content -LiteralPath $batch -Raw | ConvertFrom-Json
        if ($plan.Result -ne 'Passed') {throw "Failed render for $v"}
        $captures[$v]=Read-FarmPreview (Split-Path -Parent $plan.Runs[0].Log) $v $hour -Roadside01:$Roadside01
        if ((Get-PreviewInputs | ConvertTo-Json -Compress) -ne ($receipt.Inputs | ConvertTo-Json -Compress)) {
            throw "Preview inputs changed during $v. Retain the captures separately."
        }
    }
    Write-FarmPreview $captures $Area $Lighting $page -Roadside01:$Roadside01
    $receipt.Result='Passed'
} finally {
    if ($receipt.Result -ne 'Passed') {$receipt.Result='Failed'}
    $finish=[datetime]::UtcNow
    $receipt.FinishedUtc=$finish.ToString('o')
    $receipt.ElapsedSeconds=[math]::Round(($finish-$started).TotalSeconds,3)
    $receipt | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $report -Encoding UTF8
    $bytes=Measure-MotoOutput $dir.FullName
    Complete-MotoOutput $ticket $receipt.Result $bytes $bytes
    Write-Host "$($receipt.Result) in $($receipt.ElapsedSeconds)s - $report"
}
$page
