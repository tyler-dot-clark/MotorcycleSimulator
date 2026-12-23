# Clone only the selected local riding preferences and private audio, never discovery saves.
param([string]$Control='Fire Tower E - M6 Editable.lnk',
      [string]$Data='Saved\SaddleGap01\SaddleR07')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$source=(Resolve-Path -LiteralPath $Data).Path
$profile=Join-Path $root 'LocalBuilds\SaddleGap01'
$link=Join-Path $root 'Ultimate Flint County - Saddle Gap.lnk'
if ((Test-Path -LiteralPath $link) -or (Test-Path -LiteralPath $profile)) { throw 'Preserving existing Saddle Gap profile and shortcut.' }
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
$argsLine='"'+(Join-Path $root 'MotorcycleSimulator.uproject')+'" '+$flags+' -MT07Session='+$session+' -SaddleGap="'+$source+'" -UserDir="'+$profile+'" -abslog="'+$to+'\Logs\SaddleGap.log"'
$new=$shell.CreateShortcut($link)
$new.TargetPath=$old.TargetPath
$new.WorkingDirectory=$root
$new.Description='Ultimate Flint County | Saddle Gap Road | Manual MT-07'
$new.Arguments=$argsLine
$new.Save()
if ($shell.CreateShortcut($link).Arguments -cne $argsLine) {throw 'Shortcut argument readback failed'}
Write-Host "Verified $($files.Count) local files and $link"
