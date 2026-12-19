param(
    [string]$Engine=$env:UE59_ROOT,
    [switch]$Verify
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$build=Join-Path $Engine 'Engine\Build\BatchFiles\Build.bat'
$uat=Join-Path $Engine 'Engine\Build\BatchFiles\RunUAT.bat'
$pakTool=Join-Path $Engine 'Engine\Binaries\Win64\UnrealPak.exe'
$project=Join-Path $root 'MotorcycleSimulator.uproject'
foreach ($file in $build,$uat,$pakTool,$project) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing $file. Check UE59_ROOT." }
}

function Test-DemoConfig([string]$Directory) {
    $files=Get-ChildItem -LiteralPath $Directory -Recurse -File -Force
    $unknown=$files | Where-Object { $_.Name -notmatch '^Default(Engine|Game|Input|Editor)\.ini$' }
    if ($unknown) { throw "Review unexpected config before packaging: $($unknown.Name)" }
    foreach ($file in $files) {
        if (Select-String -LiteralPath $file.FullName -Pattern '^\s*[^;=]*(Token|Secret|Password|ApiKey|PrivateKey|AccessKey)\s*=\s*["'']?[^"''\s;]|[A-Za-z]:[\\/]Users[\\/]') {
            throw "Review credentials or user paths in $($file.Name)"
        }
    }
}

function Test-DemoArchive([string]$Windows,[string]$Audit) {
    $loose=Get-ChildItem -LiteralPath $Windows -Recurse -File -Force
    $names=@($loose | ForEach-Object { $_.FullName.Substring($Windows.Length+1).Replace('\','/') })
    $paks=@($loose | Where-Object { $_.Extension -eq '.pak' })
    if ($paks.Count -ne 1) { throw "Expected one inspectable pak, found $($paks.Count)" }
    $pak=$paks[0].FullName
    $listing=& $pakTool $pak -List
    if ($LASTEXITCODE) { throw 'UnrealPak -List failed' }
    $names+=@($listing | ForEach-Object {
        if ($_ -match '"([^"]+)" offset:') { $Matches[1] -replace '^(\.\./)+','' }
    })
    $names | Set-Content -LiteralPath "$Audit\Inventory.txt"
    if ($names -match '\.(wav|mov|mp3|m4a)$|/(AudioV2\.json|AudioV2Session\.txt|v2\.csv)$') {
        throw 'Unexpected audio media or private bank data in the distribution. Review Inventory.txt.'
    }
    $forbidden='(^|/)(Saved|Source|Intermediate|DerivedDataCache|Controllers|EngineAudio|Tuning|\.git)/|\.(pdb|obj|lib|ilk|exp|sln|cpp|h|cs|pfx|p12|jks|keystore|pem|log|dmp|utoc|ucas)$|/(User[^/]*|DefaultCrypto|DefaultEncryption)\.ini$'
    # UAT stages this engine-supplied bundle of public root certificates when peer verification is enabled.
    $bad=@($names -match $forbidden | Where-Object { $_ -ne 'Engine/Content/Certificates/ThirdParty/cacert.pem' })
    if ($bad) { throw "Review excluded or uninspected files in $Audit\Inventory.txt. First: $($bad[0])" }
    $required=@(
        'MotorcycleSimulator.exe',
        'MotorcycleSimulator/Binaries/Win64/MotorcycleSimulator.exe',
        'Engine/Extras/Redist/en-us/vc_redist.x64.exe',
        'MotorcycleSimulator/Content/Maps/FlintBend.umap',
        'MotorcycleSimulator/Config/DefaultEngine.ini',
        'MotorcycleSimulator/Config/DefaultGame.ini',
        'MotorcycleSimulator/Config/DefaultInput.ini'
    )
    foreach ($directory in 'County','Flint') {
        $required+=Get-ChildItem "$root\Content\$directory" -Filter '*.uasset' -Recurse |
            ForEach-Object { 'MotorcycleSimulator/'+$_.FullName.Substring($root.Length+1).Replace('\','/') }
    }
    $tiles=Get-Content "$root/Content/Atlas/v1/catalog.txt"
    if ($tiles.Count -lt 100 -or $tiles -notcontains 'overview') { throw 'Missing County aerial imagery' }
    $required+='MotorcycleSimulator/Content/Atlas/v1/catalog.txt'
    $required+=@($tiles | ForEach-Object { "MotorcycleSimulator/Content/Atlas/v1/$_.jpg" })
    foreach ($entry in $required) {
        if ($names -notcontains $entry) { throw "Missing runtime file: $entry. See $Audit\Inventory.txt" }
    }
    & $pakTool $pak -Extract "$Audit\Config" '-Filter=*MotorcycleSimulator/Config/*.ini' | Out-Null
    if ($LASTEXITCODE) { throw 'Could not extract project configuration for inspection' }
    Test-DemoConfig "$Audit\Config\MotorcycleSimulator\Config"
    Write-Host "Archive review passed ($($names.Count) files). See $Audit\Inventory.txt"
}

function Invoke-DemoReplay([string]$Launcher,[string]$Audit) {
    & $Launcher -Verify $Audit
    if ($LASTEXITCODE) { throw "Packaged replay exited $LASTEXITCODE. See $Audit\Replay.log" }
    $log=Get-Content -LiteralPath "$Audit\Replay.log" -Raw
    foreach ($marker in 'County world triangles=','County graphics Showcase','County clear sky panorama ready',
            'County cockpit finish=1 lens=1 mirrors=live','CountyTest release19 gear=2','CountyTest landing19 .*loaded=1','CountyTest PASSED') {
        if (!$log -or $log -notmatch $marker) { throw "Missing '$marker' in $Audit\Replay.log" }
    }
    if ($log -match ': Error:|Fatal error:|Ensure condition failed|Failed to compile Material|CountyTest FAILED') {
        throw "Runtime errors in $Audit\Replay.log"
    }
    $frame=Get-ChildItem -LiteralPath $Audit -Filter 'CountyPitch19*.png' -Recurse -File | Where-Object Length -gt 0
    if (!$frame) { throw "No packaged pitch capture in $Audit" }
    Select-String -LiteralPath "$Audit\Replay.log" -Pattern 'CountyTest (release19|landing19|PASSED)' | ForEach-Object Line
    Write-Host "Rendered replay passed. Inspect $($frame.FullName)"
}

New-Item -ItemType Directory -Path "$root\Saved" -Force | Out-Null
$lock=[IO.File]::Open("$root\Saved\MotorcycleSimulator.lock",'OpenOrCreate','ReadWrite','None')
try {
    Test-DemoConfig "$root\Config"
    $archive=Join-Path $root ('Packaged\'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
    $windows=Join-Path $archive 'Windows'
    $audit=Join-Path $archive 'Audit'
    New-Item -ItemType Directory -Path $audit | Out-Null
    Write-Host "Packaging Win64 Development into $archive"
    # In this engine version UAT's -ubtargs applies to cooked targets only.
    foreach ($target in 'MotorcycleSimulatorEditor','MotorcycleSimulator') {
        & $build $target Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=4 |
            Tee-Object -FilePath "$audit\$target.log"
        if ($LASTEXITCODE) { throw "$target build failed ($LASTEXITCODE). See $audit\$target.log" }
    }
    # Explicit cook paths cover runtime LoadObject calls. Use a single pak for inventory and config review.
    $options=@(
        'BuildCookRun',"-project=$project",'-platform=Win64','-clientconfig=Development',
        '-unattended','-nop4','-utf8output','-skipbuild',
        '-cook','-AdditionalCookerOptions=-SkipZenStore','-map=/Game/Maps/FlintBend',"-cookdir=$root\Content\County+$root\Content\Flint",
        '-stage','-package','-pak','-skipiostore','-prereqs','-nodebuginfo','-archive',"-archivedirectory=$archive"
    )
    & $uat @options | Tee-Object -FilePath "$audit\Package.log"
    if ($LASTEXITCODE) { throw "RunUAT failed ($LASTEXITCODE). See $audit\Package.log" }
    Test-DemoArchive $windows $audit
    $launcher=Join-Path $windows 'FlintCounty.cmd'
    Copy-Item -LiteralPath "$PSScriptRoot\FlintCounty.cmd" -Destination $launcher
    if ($Verify) { Invoke-DemoReplay $launcher $audit }
    else { Write-Host 'Packaged runtime verification not run.' }
    Write-Host "Launch with $launcher"
}
finally { $lock.Dispose() }
