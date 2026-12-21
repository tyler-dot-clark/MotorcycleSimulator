param(
    [string]$Engine=$env:UE59_ROOT,[string]$Windows,[switch]$HD,[switch]$Travel,
    [ValidateRange(640,8192)][int]$Width,[ValidateRange(360,4320)][int]$Height,
    [switch]$AfterDark
)
$ErrorActionPreference='Stop'
if ($AfterDark -and $Travel) { throw 'Run lighting captures separately from travel.' }
if(!$Width -and !$Height){
    if($HD){$Width=1920; $Height=1080}else{$Width=1600; $Height=900}
}elseif(!$Width -or !$Height -or $HD){ throw 'Specify both Width and Height, or use HD alone.' }
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$dir=$root
$exe="$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$prefix='"'+$root+'\MotorcycleSimulator.uproject" -game '
$save="$root\Saved"
$user="$root\Saved\Automation\Atlas22\$([Guid]::NewGuid().ToString('N'))"
if($Windows){
    $dir=(Resolve-Path -LiteralPath $Windows).Path
    $exe="$dir\MotorcycleSimulator.exe"
    $prefix=''
}
if($Travel){ $user="$root\Saved\Automation\Travel22\$([Guid]::NewGuid().ToString('N'))" }
$flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -CountyTest -unattended -NoLiveCoding -nop4 -nosplash -nosound -seconds=145 -noraytracing '
if($user){
    $flags+='-UserDir="'+$user+'" '
    $save="$user\Saved"
}
$flags+="-ResX=$Width -ResY=$Height -ForceRes "
if($Travel){
    # Cooked static meshes in the county require a live RHI. Use the same
    # simulation clock for both passes and keep the packaged viewport offscreen.
    $flags+='-TravelTest -UseFixedTimeStep -FPS=60 '
    if ($Windows) { $flags+='-RenderOffscreen -windowed -dx12 ' }
    else { $flags+='-nullrhi ' }
    $passes='TravelTest','TravelReload'
    # Both passes use only this unique profile. Never seed or modify a player's save.
    New-Item -ItemType Directory -Path $save | Out-Null
    $legacy=@{}
} else {
    $flags+='-AtlasTest -RenderOffscreen -windowed -dx12 -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.VSync 0,t.MaxFPS 0" '
    $passes='AtlasTest'
    if ($AfterDark) { $flags+='-AtlasAfterDark '; $passes='AtlasAfterDark' }
}
Write-Host "Atlas profile $user"
foreach($test in $passes){
    $log="$root\Saved\Logs\$test.log"
    if($test -eq 'TravelReload'){
        # Check both the rider path and the old automation path against a second full ride.
        foreach($folder in 'County','Automation\County\TravelTest'){
            $path=Join-Path $save "$folder\Visited-v1.txt"
            New-Item -ItemType Directory -Path (Split-Path -Parent $path) -Force | Out-Null
            $file=New-Item -ItemType File -Path $path -Value "AB`r`n"
            $file.Refresh()
            $legacy[$path]=@{hash=(Get-FileHash -LiteralPath $path).Hash; time=$file.LastWriteTimeUtc.Ticks}
        }
    }
    $start=Get-Date
    $run=Start-Process -FilePath $exe -WorkingDirectory $dir -ArgumentList ($prefix+$flags+'-abslog="'+$log+'"') -WindowStyle Hidden -PassThru -Wait
    $lines=[IO.File]::ReadAllLines($log)
    $lines -match 'LogTemp: .*(TravelTest|AtlasTest)|: Error:'
    if($run.ExitCode -or (Get-Item $log).LastWriteTime -lt $start -or !($lines -match '(Travel|Atlas)Test PASSED') -or
        $lines -match ': Error:|Fatal error:|Ensure condition failed|Failed to compile Material|Missing county atlas'){
        throw "Verification failed. See $log"
    }
    if($Travel){
        $reportedProfile=@($lines -match 'TravelTest profile=' -replace '^.*TravelTest profile=','')
        if($reportedProfile.Count -ne 1 -or $reportedProfile[0].TrimEnd('/','\').Replace('/','\') -ne $save){
            throw "Expected the isolated travel profile at $save. See $log"
        }
        if(!($lines -match 'TravelTest PASSED visits=15 exits=7 resets=23\b') -or !($lines -match 'TravelTest lane actualM=') -or
           !($lines -match 'TravelTest exit=flint-river-motor-works padM=')){
            throw "Incomplete travel replay in $log"
        }
        $visits=@(Get-ChildItem -LiteralPath $save -Recurse -Force -File -Filter 'Visited-v1.txt')
        if($visits.Count -ne $legacy.Count){throw "Unexpected visit files in $save"}
        foreach($file in $visits){
            $expected=$legacy[$file.FullName]
            if(!$expected -or $file.LastWriteTimeUtc.Ticks -ne $expected.time -or (Get-FileHash -LiteralPath $file.FullName).Hash -ne $expected.hash){
                throw "Legacy save changed in $save"
            }
        }
        Write-Output "$test newVisitFiles=0 unchangedLegacyFiles=$($visits.Count) profile=$save"
    }elseif ($AfterDark) {
        $platform=if($Windows){'Windows'}else{'WindowsEditor'}
        $shots="$save\Screenshots\$platform"
        $files=@(Get-ChildItem -LiteralPath $shots -File -Filter 'AtlasLight_*.png')
        if ($files.Count -ne 21) { throw "Incomplete atlas light study in $shots" }
        $hashes=@()
        foreach ($time in 'Sunrise','Day','Golden','Night') {
            foreach ($view in 'Inset','Area','Overview','Raw') {
                $photo=@($files | Where-Object Name -like "AtlasLight_${time}_${view}_*.png")
                if ($photo.Count -ne 1) { throw "Missing $time $view in $shots" }
                if ($view -eq 'Raw') { $hashes+=(Get-FileHash -LiteralPath $photo[0].FullName).Hash }
            }
        }
        foreach ($view in 'Close','Works','TurnInset','TurnArea','Midnight') {
            if (!($files.Name -like "AtlasLight_Night_${view}_*.png")) { throw "Missing $view in $shots" }
        }
        if (@($hashes | Sort-Object -Unique).Count -ne 1) { throw "Raw registration images differ in $shots" }
        Write-Host "Verified 21 atlas views and identical raw images at all four presets in $shots"
    }else{
        $platform=if($Windows){'Windows'}else{'WindowsEditor'}
        $files=Get-ChildItem "$save\Screenshots\$platform\Atlas22*.png"|Where-Object LastWriteTime -gt $start
        foreach($marker in 'AtlasRelease checks=\d+ passed=1','AtlasRelease rideChords=4 kills=2 shifts=0','AtlasTest rejected frozen=1 keys=0','AtlasTest retry checks=\d+ passed=1'){
            if(!($lines -match $marker)){throw "Missing $marker in $log"}
        }
        if(!($files.Name -match '^Atlas221Rejected\d+\.png$')){throw "Missing rejected trip capture under $save"}
        foreach($name in 'Overview','Card','Confirm','Raw','Medium','MediumRaw','Bridge','Lot','Departure','Arrival','Minimap','Ride',
                         'WorksCard','WorksConfirm','WorksRaw','WorksRejected','WorksMinimap'){
            if(!($files.Name -match "^Atlas22$name\d+\.png$")){throw "Missing $name capture under $save"}
        }
        foreach($file in $files){
            $png=[IO.File]::OpenRead($file.FullName)
            try {
                $header=[byte[]]::new(24)
                if($png.Read($header,0,24) -ne 24 -or [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($header,16)) -ne $Width -or
                    [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($header,20)) -ne $Height){throw "Unexpected dimensions in $file"}
            } finally { $png.Dispose() }
        }
    }
}
