# Clone only the selected local riding preferences and private audio, never discovery saves.
param([string]$Control='Fire Tower E - M6 Editable.lnk',
      [string]$Data='Saved\SaddleGap01\SaddleR07',
      [switch]$MotorWorks)
if ($MotorWorks) {
    if (!$PSBoundParameters.ContainsKey('Control')) {$Control='Ultimate Flint County - Saddle Gap.lnk'}
    if (!$PSBoundParameters.ContainsKey('Data')) {$Data='Saved\SaddleGap01\C1'}
}
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$source=(Resolve-Path -LiteralPath $Data).Path
$profile=Join-Path $root 'LocalBuilds\SaddleGap01'
$link=Join-Path $root 'Ultimate Flint County - Saddle Gap.lnk'
$log='SaddleGap.log'
$description='Ultimate Flint County | Saddle Gap Road | Manual MT-07'
if ($MotorWorks) {
    $profile=Join-Path $root 'LocalBuilds\MotorWorksC1'
    $link=Join-Path $root 'Ultimate Flint County - Motor Works.lnk'
    $log='MotorWorks.log'
    $description='Ultimate Flint County | Motor Works and Canoe Landing | Manual MT-07'
    if ((Get-Content -LiteralPath "$source\Route.txt" -TotalCount 1) -ne 'MapC01') {throw 'Expected MapC01'}
    $manifest=Get-Content -LiteralPath "$source\Surface.json" -Raw | ConvertFrom-Json
    foreach ($item in $manifest.sha256.PSObject.Properties) {
        if ((Get-FileHash -LiteralPath (Join-Path $source $item.Name)).Hash -ne $item.Value) {
            throw "Motor Works data mismatch $($item.Name)"
        }
    }
}
if ((Test-Path -LiteralPath $link) -or (Test-Path -LiteralPath $profile)) { throw 'Preserving existing ride profile and shortcut.' }
foreach ($item in 'Surface.bin','Address.bin','Limits.txt','Route.txt','Grid.txt','Woods.bin','Rails.txt','Banks.txt') {
    if (!(Test-Path -LiteralPath (Join-Path $source $item))) {throw "Missing $item"}
}
$shell=New-Object -ComObject WScript.Shell
$old=$shell.CreateShortcut((Resolve-Path -LiteralPath $Control).Path)
if ($old.TargetPath -notlike '*\UnrealEditor.exe' -or !(Test-Path -LiteralPath $old.TargetPath) -or
    $old.Arguments -notmatch '-UserDir="([^"]+)"') {throw 'Expected an Unreal Development control shortcut.'}
$from=Join-Path $Matches[1] 'Saved'
$to=Join-Path $profile 'Saved'
if ($old.Arguments -notmatch '-MT07Session=([0-9\-]+)') {throw 'Expected an existing MT-07 recording session.'}
$session=$Matches[1]
$files=@()
foreach ($folder in 'EngineAudio','ImpactAudio','FlintEnvironment','MenuMusic','Tuning','Controllers','County','Config\WindowsEditor\GameUserSettings.ini') {
    $item=Join-Path $from $folder
    if (Test-Path -LiteralPath $item) {
        $files+=Get-ChildItem -LiteralPath $item -Recurse -File | Where-Object { $_.Name -notlike 'Visited*' }
    }
}
if (!$files -or !(Test-Path -LiteralPath "$from\EngineAudio\MT07-v1.wav")) {throw 'Missing local audio'}
foreach ($file in $files) {
    $dest=Join-Path $to $file.FullName.Substring($from.Length+1)
    New-Item -ItemType Directory -Path (Split-Path $dest) -Force | Out-Null
    Copy-Item -LiteralPath $file.FullName -Destination $dest
    if ((Get-FileHash -LiteralPath $file.FullName).Hash -ne (Get-FileHash -LiteralPath $dest).Hash) {throw "Copy failed for $dest"}
}
New-Item -ItemType Directory -Path "$to\Logs" -Force | Out-Null
$flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0" -fullscreen -MT07AudioV2 -ImpactAudition -game -NoLiveCoding -SkipTitle'
if ($MotorWorks) {
    $flags+=' -FireTowerDown'
    # Open the new, independent profile in Golden Hour. The source stays untouched.
    $copy=Join-Path $to 'County\Graphics.json'
    if (Test-Path -LiteralPath $copy) {
        $view=Get-Content -Raw -LiteralPath $copy | ConvertFrom-Json
        $view.light=1
        $view.cycle=0
        $view | ConvertTo-Json -Depth 20 | Set-Content -LiteralPath $copy -Encoding UTF8
    }
}
$argsLine='"'+(Join-Path $root 'MotorcycleSimulator.uproject')+'" '+$flags+' -MT07Session='+$session+' -SaddleGap="'+$source+'" -UserDir="'+$profile+'" -abslog="'+$to+'\Logs\'+$log+'"'
$new=$shell.CreateShortcut($link)
$new.TargetPath=$old.TargetPath
$new.WorkingDirectory=$root
$new.Description=$description
$new.Arguments=$argsLine
$new.Save()
if ($shell.CreateShortcut($link).Arguments -cne $argsLine) {throw 'Shortcut argument readback failed'}
Write-Host "Verified $($files.Count) local files and $link"
