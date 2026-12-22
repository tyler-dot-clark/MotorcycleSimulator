# Clone only the personal control settings and banks. Never edit D or an earlier E.
param()
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$source=Join-Path $root 'Saved\FireTowerM6\Ride'
$generation=Get-Content -LiteralPath (Join-Path $source 'Current.txt') -First 1
if ($generation -notmatch '^[A-F0-9]{40}$') {throw 'Generate E first'}
$pin=Join-Path $source "generations\$generation\M6.index"
if ((Get-FileHash -LiteralPath $pin -Algorithm SHA1).Hash -ne $generation) {throw 'Bad E generation'}
$profile=Join-Path $root ('LocalBuilds\FireTowerM6\{0:yyyyMMdd-HHmmss}-{1}' -f (Get-Date),$PID)
$saved=Join-Path $profile 'Saved'
$path=Join-Path $root 'Fire Tower E - M6 Editable.lnk'
$summary=Join-Path $root 'LocalBuilds\Shortcuts\Fire Tower E - Last Ride Report.lnk'
foreach ($dest in $path,$summary,$profile) {
    if (Test-Path -LiteralPath $dest) {throw "Preserving existing $dest"}
}
$shell=New-Object -ComObject WScript.Shell
$previous=$shell.CreateShortcut((Resolve-Path -LiteralPath (Join-Path $root 'Fire Tower D - M5 West Overlook.lnk')).Path)
$editor=$previous.TargetPath
$flags=$previous.Arguments
if (!(Test-Path -LiteralPath $editor) -or $flags -notmatch '-UserDir="([^"]+)"') {throw 'Missing M5 control'}
$control=$Matches[1]
if (!$control.StartsWith((Join-Path $root 'LocalBuilds\FireTowerM5\'),[StringComparison]::OrdinalIgnoreCase) -or
    !$flags.Contains('-FireTowerM5="'+$control+'\Data"') -or
    !$flags.Contains('-abslog="'+$control+'\Saved\Logs\FireTowerM5.log"') -or
    !$flags.Contains('-MT07AudioV2') -or $flags -match '-FireTowerDown|-nosound|-CountyTest') {throw 'Check D flags'}
foreach ($file in (Get-ChildItem -LiteralPath (Join-Path $root 'Saved\FireTowerM5\Data02') -File)) {
    if ((Get-FileHash -LiteralPath $file.FullName).Hash -ne (Get-FileHash -LiteralPath (Join-Path $control ('Data\'+$file.Name))).Hash) {throw "D control mismatch $file"}
}
function Test-FileDigest([string]$File,[string]$Digest) {
    if ((Get-FileHash -LiteralPath $File -Algorithm SHA256).Hash -ne $Digest) { throw "Changed input $File" }
}
# Copy only the rider's private banks and settings. Do not copy old logs,
# discovery state, screenshots or the rest of the editor configuration.
$from=Join-Path $control 'Saved'
$copy=@{}
foreach ($folder in 'EngineAudio','ImpactAudio','FlintEnvironment','MenuMusic','Tuning','Controllers','County','Config\WindowsEditor\GameUserSettings.ini') {
    $item=Join-Path $from $folder
    if (Test-Path -LiteralPath $item) {
        Get-ChildItem -LiteralPath $item -File -Recurse | Where-Object { $_.Name -notlike 'Visited*' } | ForEach-Object {
            $copy[$_.FullName.Substring($from.Length+1)]=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash
        }
    }
}
foreach ($file in 'EngineAudio\MT07-v1.wav','County\Player.json','County\Graphics.json') {
    if (!$copy.ContainsKey($file)) { throw "Missing D profile file $file" }
}
New-Item -ItemType Directory -Path (Join-Path $saved 'Logs') | Out-Null
foreach ($file in $copy.Keys) {
    $to=Join-Path $saved $file
    New-Item -ItemType Directory -Path (Split-Path $to) -Force | Out-Null
    Copy-Item -LiteralPath (Join-Path $from $file) -Destination $to
    Test-FileDigest $to $copy[$file]
}
Write-Output "Matched $($copy.Count) private D settings and audio files."
$options=$flags.Replace('-FireTowerM5="'+$control+'\Data"','-FireTowerM6="'+$source+'"').Replace($control,$profile).Replace('FireTowerM5.log','FireTowerM6.log')
if (!$options.Contains('-FireTowerM6=') -or $options.Contains('-FireTowerM5=')) {throw 'Check the selected E profile'}
$new=$shell.CreateShortcut($path)
$new.TargetPath=$editor
$new.WorkingDirectory=$root
$new.Arguments=$options
$new.Description='M6 | The Fork | Manual MT-07'
$new.Save()
$check=$shell.CreateShortcut($path)
if ($check.Arguments -cne $options -or $check.TargetPath -ne $editor) {throw "Check shortcut $path"}
Write-Output $path
$reportTool=Join-Path $PSScriptRoot 'ReadFireTowerM6.ps1'
$link=$shell.CreateShortcut($summary)
$link.TargetPath=(Get-Command powershell.exe -CommandType Application | Select-Object -First 1).Source
$link.WorkingDirectory=$root
$link.Arguments='-NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -File "'+$reportTool+'" -Show'
$link.Description='Review M6 road and tire contacts outside the simulator'
$link.Save()
Write-Output $summary
