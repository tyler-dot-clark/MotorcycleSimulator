param([string]$Engine=$env:UE59_ROOT,[string]$Windows,[switch]$HD,[switch]$Travel)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$dir=$root
$exe="$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$prefix='"'+$root+'\MotorcycleSimulator.uproject" -game '
$save="$root\Saved"
$user=''
if($Windows){
    $dir=(Resolve-Path -LiteralPath $Windows).Path
    $exe="$dir\MotorcycleSimulator.exe"
    $prefix=''
    $user="$root\Saved\Automation\Standalone22"
}
if($Travel){ $user="$root\Saved\Automation\Travel22\$([Guid]::NewGuid().ToString('N'))" }
$flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -CountyTest -unattended -NoLiveCoding -nop4 -nosplash -nosound -seconds=145 -noraytracing '
if($user){
    $flags+='-UserDir="'+$user+'" '
    $save="$user\Saved"
}
if($HD){$flags+='-ResX=1920 -ResY=1080 '}else{$flags+='-ResX=1600 -ResY=900 '}
if($Travel){
    # Cooked static meshes in the county require a live RHI. Use the same
    # simulation clock for both passes and keep the packaged viewport offscreen.
    $flags+='-TravelTest -TravelSave -UseFixedTimeStep -FPS=60 '
    if ($Windows) { $flags+='-RenderOffscreen -windowed -dx12 ' }
    else { $flags+='-nullrhi ' }
    $passes='TravelTest','TravelReload'
} else {
    $flags+='-AtlasTest -RenderOffscreen -windowed -dx12 -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.VSync 0,t.MaxFPS 0" '
    $passes='AtlasTest'
}
foreach($test in $passes){
    $log="$root\Saved\Logs\$test.log"
    if($test -eq 'TravelReload'){$flags+='-TravelReload '}
    $start=Get-Date
    $run=Start-Process -FilePath $exe -WorkingDirectory $dir -ArgumentList ($prefix+$flags+'-abslog="'+$log+'"') -WindowStyle Hidden -PassThru -Wait
    $lines=[IO.File]::ReadAllLines($log)
    $lines -match 'LogTemp: .*(TravelTest|AtlasTest)|: Error:'
    if($run.ExitCode -or (Get-Item $log).LastWriteTime -lt $start -or !($lines -match '(Travel|Atlas)Test PASSED') -or
        $lines -match ': Error:|Fatal error:|Ensure condition failed|Failed to compile Material|Missing county atlas'){
        throw "Verification failed. See $log"
    }
    if($Travel){
        if($test -eq 'TravelReload' -and !($lines -match 'relaunched with one discovery JD')){throw 'Discovery restart failed'}
    }else{
        $platform=if($Windows){'Windows'}else{'WindowsEditor'}
        $files=Get-ChildItem "$save\Screenshots\$platform\Atlas22*.png"|Where-Object LastWriteTime -gt $start
        foreach($marker in 'AtlasRelease checks=\d+ passed=1','AtlasTest rejected frozen=1 keys=0','AtlasTest retry checks=\d+ passed=1'){
            if(!($lines -match $marker)){throw "Missing $marker in $log"}
        }
        if(!($files.Name -match '^Atlas221Rejected\d+\.png$')){throw "Missing rejected trip capture under $save"}
        foreach($name in 'Overview','Card','Confirm','Raw','Medium','MediumRaw','Bridge','Lot','Departure','Arrival','Minimap','Ride'){
            if(!($files.Name -match "^Atlas22$name\d+\.png$")){throw "Missing $name capture under $save"}
        }
    }
}
