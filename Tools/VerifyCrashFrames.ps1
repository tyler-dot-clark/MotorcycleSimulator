# Isolated crash observations. The audible replay is clocked by the game submix.
param([ValidateSet('Film','Sound','Cadence')][string]$Pass='Cadence',
    [ValidateSet(30,60,120)][int]$Rate=30,[int]$First=0,[int]$End=13,
    [switch]$Weight,[switch]$RigidTrim,[switch]$Settle,[string]$Windows,[string]$Engine=$env:UE59_ROOT,
    [switch]$ListenRoute,[string]$Bank,[ValidateSet('Reference','Body','Tire','All','MissingSteel','Missing')][string]$Mix)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
if ($Pass -ne 'Cadence' -and $Rate -ne 30) { throw 'Use 30 Hz for media' }
$dir=Join-Path $root ("Saved\R03b\$Pass-$Rate-"+(Get-Date -Format yyyyMMdd-HHmmss-fff))
$lock=[IO.File]::Open("$root\Saved\MotorcycleSimulator.lock",'OpenOrCreate','ReadWrite','None')
try {
    if (Get-Process -Name MotorcycleSimulator,UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool -ErrorAction SilentlyContinue) {throw 'Close other instances before review.'}
    Write-Output "Review $dir"
    $saved=New-Item -ItemType Directory "$dir\Saved"
    $log="$dir\Review.log"
    $opts="/Game/Maps/FlintBend -County -CountyShowcase -ManualRide -WheelRide -BalanceRide -CountyTest -SkipTitle -CrashReview -CrashFrames -CrashHz=$Rate -CrashFirst=$First -CrashEnd=$End -FPS=$Rate -seconds=105 -unattended -nop4 -NoLiveCoding -nosplash -windowed -dx12 -noraytracing -RenderOffscreen "
    $opts+='-UserDir="'+$dir+'" -abslog="'+$log+'" -ExecCmds="t.MaxFPS 0,r.VSync 0,au.DisableAppVolume 1" '
    if ($Settle) {
        if (!$Weight -or $Pass -eq 'Film' -or $Rate -ne 30) { throw 'Use -Weight -Settle at 30 Hz' }
        $opts=$opts.Replace('-seconds=105','-seconds=155')
        $opts+='-CrashSettle '
    }
    if ($RigidTrim) {
        if (!$Weight -or $Pass -ne 'Sound') { throw 'RigidTrim is only for replaying the reference film soundtrack' }
        $opts+='-RigidTrim '
    }
    if ($Weight) { $opts+='-CrashWeight ' }
    if ($ListenRoute) {
        if (!$Weight -or $Settle) { throw 'Use -Weight -ListenRoute alone' }
        $opts+='-ImpactRoute '
    }
    if ($Pass -eq 'Sound') {
        if ($Mix) {
            . "$PSScriptRoot\StageImpactReview.ps1"
            $opts+=Get-ImpactReviewOptions $saved.FullName $Bank $Mix
            # Enable the interactive profile loader on the baseline executable too.
            # CountyTest dispatches CrashReview first and returns before LiveTest.
            $opts+=' -LiveTest'
            New-Item -ItemType Directory "$saved\County"|Out-Null
            [IO.File]::Copy("$root\LocalBuilds\FlintCounty\Saved\County\Player.json","$saved\County\Player.json",$false)
        }
        $id=[IO.File]::ReadAllText("$root\LocalBuilds\FlintCounty\Saved\EngineAudio\AudioV2Session.txt").Trim()
        if ($id -cnotmatch '^[A-Za-z0-9_-]{1,64}$') { throw 'Invalid bank' }
        $engineBank="EngineAudio\Review\$id\Bank"
        $clips=@('EngineAudio\MT07-v1.wav',"$engineBank\v2.csv","$engineBank\Lever.wav","$engineBank\Shift.wav",'MenuMusic\FlintCounty-Menu.wav','FlintEnvironment\River.wav')
        foreach ($line in Get-Content "$root\Saved\$engineBank\v2.csv") {
            $slot=$line.Split(',')[0]
            if ($slot -notmatch '^([1-9]|1[0-9]|2[0-4])$') {throw 'Invalid slot'}
            $clips+="$engineBank\$slot.wav"
        }
        foreach ($clip in $clips) {
            New-Item -ItemType Directory -Path (Split-Path -Parent "$saved\$clip") -Force | Out-Null
            [IO.File]::Copy("$root\Saved\$clip","$saved\$clip",$false)
        }
        $opts+=" -MT07AudioV2 -MT07Session=$id -AudioMixer -CrashMix -ResX=960 -ResY=540"
    } else {
        $opts+=' -UseFixedTimeStep -nosound'
        if ($Pass -eq 'Film') { $opts+=' -CrashFilm -ResX=1280 -ResY=720' }
        else { $opts+=' -ResX=1920 -ResY=1080' }
    }
    if ($Windows) {
        $cwd=(Resolve-Path $Windows).Path
        $exe="$cwd\MotorcycleSimulator.exe"
    } else {
        $exe="$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
        $cwd=$root
        $opts='"'+$root+'\MotorcycleSimulator.uproject" '+$opts+' -game'
    }
    $run=Start-Process -FilePath $exe -WorkingDirectory $cwd -ArgumentList $opts -Wait -PassThru -WindowStyle Hidden
    $lines=Get-Content $log
    $lines -match 'Display: (Settle|CrashShot|CrashFrames|RiderSoundtrack Hz|EngineVoice V2 recorded)|: Error:'
    if ($run.ExitCode -or !($lines -match 'CrashFrames PASSED') -or ($lines -match ': Error:|Fatal error:|Ensure condition failed')) {throw "Review failed. See $log"}
    if ($Pass -eq 'Sound' -and (!($lines -match 'EngineVoice V2 recorded layer active') -or !($lines -match 'RiderSoundtrack Hz='))) {throw 'Missing local soundtrack'}
    if ($Pass -eq 'Film' -and !(Get-ChildItem "$saved\Screenshots" -Recurse -Filter 'Crash-*.png')) { throw 'No captures' }
} finally { $lock.Dispose() }
