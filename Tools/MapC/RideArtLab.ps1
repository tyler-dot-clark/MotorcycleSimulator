# Provision only the three private review shortcuts. Run again with -CheckOnly
# to audit the links and inputs without launching Unreal or writing any files.
param([string]$Engine=$env:UE59_ROOT, [switch]$CheckOnly)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (!$Engine) {$Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9'}
$editor=(Resolve-Path -LiteralPath "$Engine\Engine\Binaries\Win64\UnrealEditor.exe").Path
$project=Join-Path (Split-Path -Parent $root) 'MotoSim_ArtLab'
$lab="$root\Saved\ArtLab01"
$rides="$lab\Rides"
$seed="$lab\Seed"
$source="$PSScriptRoot\ArtLabRide.cs"
$launcher="$lab\ArtLabRide.exe"
$data="$root\Saved\Land11\Yard07"

function Assert-ArtLabHash([string]$File,[string]$Expected) {
    if ((Get-FileHash -LiteralPath $File).Hash -ne $Expected) {throw "Unexpected content in $File"}
}
Assert-ArtLabHash "$data\Surface.json" '72AC343568BFE74A9437C8279D103B53A8804B2C483020049817031B29599185'
Assert-ArtLabHash "$root\Saved\Land12\Turn\Landing.bin" '0FB72555F8F15A778FF4EA7957F77EC5432E2FD3A98AE876370DBFC85601739F'
$surface=Get-Content -Raw -LiteralPath "$data\Surface.json" | ConvertFrom-Json
foreach ($property in $surface.sha256.PSObject.Properties) {
    Assert-ArtLabHash (Join-Path $data $property.Name) $property.Value
}
foreach ($file in "$root\MotorcycleSimulator.uproject","$root\Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll",
    "$root\Content\County\M_Kickstand.uasset","$root\Content\County\M_LandingSeal.uasset",
    "$project\MotoSim_ArtLab.uproject","$project\Content\Maps\Roadside.umap") {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) {throw "Missing $file"}
}
if ((Get-Content -LiteralPath "$project\Config\DefaultEngine.ini" -Raw) -notmatch '(?m)^EditorStartupMap=/Game/Maps/Roadside(\.Roadside)?\s*$') {
    throw 'Expected Roadside as the ArtLab startup map'
}

# Freeze a local baseline once. Never overwrite a profile or reseed from a test ride.
if (!$CheckOnly -and !(Test-Path -LiteralPath $seed)) {
    $from="$root\LocalBuilds\LandingSurfaces0\Saved"
    $graphics=Get-Content -Raw -LiteralPath "$from\County\Graphics.json" | ConvertFrom-Json
    $graphics.light=0
    $graphics.cycle=0
    New-Item -ItemType Directory -Path "$seed\County","$seed\Config\WindowsEditor" | Out-Null
    $graphics | ConvertTo-Json | Set-Content -Encoding UTF8 -LiteralPath "$seed\County\Graphics.json"
    foreach ($item in 'County\Player.json','Config\WindowsEditor\GameUserSettings.ini','EngineAudio',
        'Tuning','Controllers','FlintEnvironment','ImpactAudio','MenuMusic') {
        if (Test-Path -LiteralPath "$from\$item") {
            Copy-Item -LiteralPath "$from\$item" -Destination "$seed\$item" -Recurse
        }
    }
    Get-ChildItem -LiteralPath $seed -File -Recurse | Sort-Object FullName | ForEach-Object {
        (Get-FileHash -LiteralPath $_.FullName).Hash + '  ' + $_.FullName.Substring($seed.Length+1)
    } | Set-Content -LiteralPath "$lab\Seed.sha256" -Encoding UTF8
}
$digest=(Get-FileHash -LiteralPath "$lab\Seed.sha256").Hash
foreach ($row in Get-Content -LiteralPath "$lab\Seed.sha256" -Encoding UTF8) {
    Assert-ArtLabHash (Join-Path $seed $row.Substring(66)) $row.Substring(0,64)
}
$graphics=Get-Content -Raw -LiteralPath "$seed\County\Graphics.json" | ConvertFrom-Json
foreach ($kv in (@{light=0;cycle=0;aa=0;scale=100;mirrors=3;trees=2;grass=2;shadows=2}).GetEnumerator()) {
    if ($graphics.($kv.Key) -ne $kv.Value) {throw "Unexpected graphics value for $($kv.Key)"}
}
$session=(Get-Content -Raw -LiteralPath "$seed\EngineAudio\AudioV2Session.txt").Trim()
if ($session -notmatch '^[0-9-]{1,64}$') {throw 'Missing local session'}
$bank="EngineAudio\Review\$session\Bank"
$required=@('County\Player.json','Config\WindowsEditor\GameUserSettings.ini','EngineAudio\MT07-v1.wav',
    'FlintEnvironment\River.wav','MenuMusic\FlintCounty-Menu.wav',"$bank\Shift.wav","$bank\Lever.wav")
foreach ($loop in Get-Content -LiteralPath "$seed\$bank\v2.csv") {
    if ($loop -notmatch '^([0-9]+),') {throw 'Invalid local audio bank'}
    $required+="$bank\$($Matches[1]).wav"
}
foreach ($item in $required) {
    if (!(Test-Path -LiteralPath "$seed\$item" -PathType Leaf)) {throw "Missing local $item"}
}

if (!$CheckOnly -and !(Test-Path -LiteralPath $launcher)) {
    $csc="$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
    & $csc /nologo /target:winexe /reference:System.Windows.Forms.dll "/out:$launcher" $source
    if ($LASTEXITCODE) {throw 'Unable to compile the console-free ride launcher'}
    @((Get-FileHash -LiteralPath $source).Hash,(Get-FileHash -LiteralPath $launcher).Hash) |
        Set-Content -LiteralPath "$lab\Launcher.sha256" -Encoding ASCII
}
$receipt=Get-Content -LiteralPath "$lab\Launcher.sha256"
Assert-ArtLabHash $source $receipt[0]
Assert-ArtLabHash $launcher $receipt[1]

if (!$CheckOnly -and !(Test-Path -LiteralPath $rides)) {
    New-Item -ItemType Directory -Path $rides | Out-Null
}
$shell=New-Object -ComObject WScript.Shell
function Confirm-ArtLabShortcut([string]$Name,[string]$Target,[string]$Folder,[string]$Options) {
    $path=Join-Path $rides "$Name.lnk"
    if (!(Test-Path -LiteralPath $path) -and !$CheckOnly) {
        $link=$shell.CreateShortcut($path)
        $link.TargetPath=$Target
        $link.Arguments=$Options
        $link.WorkingDirectory=$Folder
        $link.WindowStyle=1
        $link.Description="$Name | Close the other Unreal session first."
        $link.IconLocation="$editor,0"
        $link.Save()
    }
    $actual=$shell.CreateShortcut($path)
    if ($actual.TargetPath -ne $Target -or $actual.Arguments -cne $Options -or
        $actual.WorkingDirectory -ne $Folder -or $actual.WindowStyle -ne 1) {throw "Unexpected or missing $path"}
    Write-Host "Verified $path"
}
Confirm-ArtLabShortcut 'MotoSim ArtLab' $editor $project ('"'+$project+'\MotoSim_ArtLab.uproject"')
foreach ($variant in 'A','B') {
    Confirm-ArtLabShortcut "Boathouse Lane $([char]0x2014) $variant" $launcher $root ($variant+' "'+$editor+'" '+$digest)
}
if (@(Get-ChildItem -LiteralPath $rides -File -Filter '*.lnk').Count -ne 3) {throw 'Expected exactly three ArtLab links'}
