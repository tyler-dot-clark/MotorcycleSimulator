# Clone only the personal control settings and banks. Never edit C or an earlier D.
param([string]$DataDirectory='Saved\FireTowerM5\Data02')
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$source=(Resolve-Path -LiteralPath $DataDirectory).Path
$profile=Join-Path $root ('LocalBuilds\FireTowerM5\{0:yyyyMMdd-HHmmss}-{1}' -f (Get-Date),$PID)
$saved=Join-Path $profile 'Saved'
$data=Join-Path $profile 'Data'
$path=Join-Path $root 'Fire Tower D - M5 West Overlook.lnk'
$summary=Join-Path $root 'LocalBuilds\Shortcuts\Fire Tower D - Last Ride Report.lnk'
foreach ($dest in $path,$summary,$profile) {
    if (Test-Path -LiteralPath $dest) {throw "Preserving existing $dest"}
}
$shell=New-Object -ComObject WScript.Shell
$previous=$shell.CreateShortcut((Resolve-Path -LiteralPath (Join-Path $root 'Fire Tower C - M3 Streaming.lnk')).Path)
$editor=$previous.TargetPath
$flags=$previous.Arguments
if (!(Test-Path -LiteralPath $editor) -or $flags -notmatch '-UserDir="([^"]+)"') {throw 'Missing M3 control'}
$control=$Matches[1]
if (!$control.StartsWith((Join-Path $root 'LocalBuilds\FireTowerM3\'),[StringComparison]::OrdinalIgnoreCase) -or
    !$flags.Contains('-FireTowerM3="'+$control+'\Data"') -or
    !$flags.Contains('-abslog="'+$control+'\Saved\Logs\FireTowerM3-up.log"') -or
    !$flags.Contains('-MT07AudioV2') -or $flags -match '-FireTowerDown|-nosound|-CountyTest') {throw 'Check C flags'}
$index=Join-Path $source 'M5.index'
if ((Get-FileHash -LiteralPath $index -Algorithm SHA1).Hash -ne 'EB87BEB9FB1D7DBA626C888D55156A656C710804') {
    throw 'Unverified M5 index'
}
$raw=[IO.File]::ReadAllBytes($index)
$cursor=0
$files=@{'M5.index'=(Get-FileHash -LiteralPath $index).Hash}
foreach ($name in 'NW.cell','NE.cell','SW.cell','SE.cell','QT.route','WO.route','plant.bin','works.bin') {
    $inputFile=Join-Path $source $name
    if ((Get-Item -LiteralPath $inputFile).Length -ne [BitConverter]::ToUInt32($raw,$cursor) -or
        (Get-FileHash -LiteralPath $inputFile -Algorithm SHA1).Hash -ne [BitConverter]::ToString($raw,$cursor+4,20).Replace('-','')) {
        throw "Changed runtime file $name"
    }
    $files[$name]=(Get-FileHash -LiteralPath $inputFile).Hash
    $cursor+=24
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
    if (!$copy.ContainsKey($file)) { throw "Missing C profile file $file" }
}
New-Item -ItemType Directory -Path $data,(Join-Path $saved 'Logs') | Out-Null
foreach ($name in $files.Keys) {
    $to=Join-Path $data $name
    Copy-Item -LiteralPath (Join-Path $source $name) -Destination $to
    Test-FileDigest $to $files[$name]
}
foreach ($file in $copy.Keys) {
    $to=Join-Path $saved $file
    New-Item -ItemType Directory -Path (Split-Path $to) -Force | Out-Null
    Copy-Item -LiteralPath (Join-Path $from $file) -Destination $to
    Test-FileDigest $to $copy[$file]
}
Write-Output "Matched $($files.Count) verified mountain files and $($copy.Count) private C settings and audio files."
$options=$flags.Replace($control,$profile).Replace('-FireTowerM3=','-FireTowerM5=').Replace('FireTowerM3-up.log','FireTowerM5.log')
$new=$shell.CreateShortcut($path)
$new.TargetPath=$editor
$new.WorkingDirectory=$root
$new.Arguments=$options
$new.Description='M5 | The Fork | Manual MT-07'
$new.Save()
$check=$shell.CreateShortcut($path)
if ($check.Arguments -cne $options -or $check.TargetPath -ne $editor) {throw "Check shortcut $path"}
Write-Output $path
$reportTool=Join-Path $PSScriptRoot 'ReadFireTowerM5.ps1'
$link=$shell.CreateShortcut($summary)
$link.TargetPath=(Get-Command powershell.exe -CommandType Application | Select-Object -First 1).Source
$link.WorkingDirectory=$root
$link.Arguments='-NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -File "'+$reportTool+'" -Show'
$link.Description='Review M5 road and tire contacts outside the simulator'
$link.Save()
Write-Output $summary
