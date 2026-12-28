# Private, isolated game submix. No microphone or system capture.
param([string]$Windows,[ValidateSet('Before','Ride','Max','Fallback','Mix','Slide','Wind','WindPrevious','Film','FilmPrevious','Night','NightMissing')][string]$Pass='Ride',[string]$Engine=$env:UE59_ROOT,
    [string]$Bank,[ValidateSet('Body','Tire','All','MissingSteel','Missing')][string]$Impact)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\TestArtifacts.ps1"
$ticket=$null
$run=$null
$result='Failed'
$root=Split-Path -Parent $PSScriptRoot
$lock=[IO.File]::Open("$root\Saved\MotorcycleSimulator.lock",'OpenOrCreate','ReadWrite','None')
try {
    if (Get-Process -Name MotorcycleSimulator,UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool -ErrorAction SilentlyContinue) {throw 'Close other instances before review.'}
    $wind=$Pass -in 'Wind','WindPrevious'
    $film=$Pass -in 'Film','FilmPrevious'
    $night=$Pass -in 'Night','NightMissing'
    $review=if ($wind -or $film) { 'RiderExperience2' } else { 'AudioReview' }
    $dir=Join-Path $root "Saved\$review\$(Get-Date -Format yyyyMMdd-HHmmss-fff)-$Pass"
    $save=Join-Path $dir 'Saved'
    New-Item -ItemType Directory -Path $save | Out-Null
    $estimate=if ($night -or $film) {480MB} else {256MB}
    $ticket=Start-MotoOutput $dir $estimate "Isolated sound review $Pass"
    $log="$dir\Review.log"
    Write-Host "Review $dir"
    $options='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -CountyTest -SoundReview -AudioMixer -RenderOffscreen -windowed -ResX=1280 -ResY=720 -dx12 -noraytracing -nosplash -unattended -NoLiveCoding -nop4 -seconds=95 -ExecCmds="t.MaxFPS 60" -UserDir="'+$dir+'" -abslog="'+$log+'"'
    # Unreal mutes unfocused game windows by default. This override belongs
    # exclusively to the isolated capture process, never the user's launcher.
    $options=$options.Replace('t.MaxFPS 60','t.MaxFPS 60,au.DisableAppVolume 1')
    if ($Pass -ne 'Fallback') {
        $id=[IO.File]::ReadAllText("$root\LocalBuilds\FlintCounty\Saved\EngineAudio\AudioV2Session.txt").Trim()
        if ($id -cnotmatch '^[A-Za-z0-9_-]{1,64}$') {throw 'Invalid bank'}
        $engineBank="EngineAudio\Review\$id\Bank"
        $clips=@('EngineAudio\MT07-v1.wav',"$engineBank\v2.csv","$engineBank\Lever.wav","$engineBank\Shift.wav")
        foreach ($row in Get-Content "$root\Saved\$engineBank\v2.csv") {
            $slot=$row.Split(',')[0]
            if ($slot -notmatch '^([1-9]|1[0-9]|2[0-4])$') {throw 'Unexpected slot'}
            $clips+="$engineBank\$slot.wav"
        }
        if ($Pass -ne 'Before') { $clips+='MenuMusic\FlintCounty-Menu.wav','FlintEnvironment\River.wav' }
        if ($night) {
            $options=$options.Replace('-seconds=95','-seconds=210')+' -SoundNight -AfterDarkHour=22'
            $clips+='FlintEnvironment\Night\Crickets.wav','FlintEnvironment\Night\OwlDeep.wav','FlintEnvironment\Night\OwlFarA.wav'
            if ($Pass -eq 'NightMissing') { $options+=' -SoundNightMissing' }
            else { $clips+='FlintEnvironment\Night\OwlFarB.wav' }
        }
        foreach ($clip in $clips) {
            New-Item -ItemType Directory -Path (Split-Path -Parent "$save\$clip") -Force | Out-Null
            [IO.File]::Copy("$root\Saved\$clip","$save\$clip",$false)
        }
        $options+=" -MT07AudioV2 -MT07Session=$id"
    }
    if ($Impact) {
        . "$PSScriptRoot\StageImpactReview.ps1"
        $options+=Get-ImpactReviewOptions $save $Bank $Impact
    }
    if ($Pass -eq 'Before') { $options+=' -SoundBefore -NoMenuMusic' }
    if ($Pass -eq 'Max') { $options+=' -SoundMax' }
    if ($Pass -eq 'Mix') { $options+=' -SoundMix' }
    if ($Pass -eq 'Slide') { $options+=' -SoundSlide' }
    if ($wind -or $film -or $Pass -eq 'Night') {
        if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
        $python=Join-Path $Engine 'Engine\Binaries\ThirdParty\Python3\3.13\Win64\python.exe'
        if (!(Test-Path -LiteralPath $python)) { throw 'Use -Engine to select the UE 5.9 installation for WAV export.' }
        if ($wind) { $options+=' -SoundWind' }
        if ($film) { $options=$options.Replace('-SoundReview','-RiderReview -SkipTitle -RiderSoundtrack -FPS=30') }
        if ($Pass -in 'WindPrevious','FilmPrevious') { $options+=' -PreviousRiderExperience' }
    }
    if ($Windows) {
        $cwd=(Resolve-Path -LiteralPath $Windows).Path
        $exe="$cwd\MotorcycleSimulator.exe"
    } else {
        if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
        $exe="$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
        $cwd=$root
        $options='"'+$root+'\MotorcycleSimulator.uproject" '+$options+' -game'
    }
    $run=Start-Process -FilePath $exe -ArgumentList $options -WorkingDirectory $cwd -WindowStyle Hidden -PassThru
    Set-MotoChild $ticket $run
    while (!$run.WaitForExit(1000)) {Watch-MotoOutput $ticket $run -Measure}
    $lines=Get-Content -LiteralPath $log
    $lines -match 'SoundReview (PASSED|FAILED|failure)|FlintEnvironment active|EngineVoice (V2|optional|local)|FlintMenuMusic loaded|: Error:'
    $passed=if ($film) { 'RiderReview PASSED Hz=30' } else { 'SoundReview PASSED' }
    if ($run.ExitCode -or !($lines -match $passed) -or ($lines -match ': Error:|Fatal error:|Ensure condition failed')) { throw "Failed review. See $log" }
    $markers=if ($Pass -eq 'Fallback') { 'EngineVoice local recording=0','FlintMenuMusic loaded=0','FlintEnvironment active=1 river=0' }
        # Missing-file isolation ends parked with ignition off. Verify bank
        # readiness here. Only the complete Night pass includes the 80 mph run.
        elseif ($Pass -eq 'NightMissing') { 'EngineVoice local recording=1','EngineVoice V2 enabled=1','EngineVoice optional preview=1','FlintMenuMusic loaded=1','FlintEnvironment active=1 river=1' }
        elseif ($Pass -eq 'Before') { 'EngineVoice local recording=1','EngineVoice V2 recorded layer active' }
        elseif ($Pass -eq 'Mix') { 'FlintMenuMusic loaded=1','FlintEnvironment active=1 river=1','SoundMix window=34 muted=1' }
        elseif ($Pass -eq 'Slide') { 'FlintEnvironment active=1','SoundSlide pavement=','SoundMix window=5 muted=1' }
        elseif ($film) { 'EngineVoice local recording=1','EngineVoice V2 recorded layer active','FlintEnvironment active=1 river=1','RiderSoundtrack Hz=' }
        else { 'EngineVoice local recording=1','EngineVoice V2 recorded layer active','FlintMenuMusic loaded=1','FlintEnvironment active=1 river=1' }
    foreach ($marker in $markers) { if (!($lines -match $marker)) { throw "Missing $marker" } }
    if ($night) {
        $lines -match 'FlintNight name=|SoundNight |SoundReview t=|CricketSolo '
        foreach ($cue in 'Crickets','OwlDeep','OwlFarA','OwlFarB') {
            $state=if ($Pass -eq 'NightMissing' -and $cue -eq 'OwlFarB') { 'frames=0 status=missing' } else { 'frames=[1-9][0-9]* status=loaded' }
            if (!($lines -match "FlintNight name=$cue $state")) { throw "Unexpected $cue state. See $log" }
        }
        if (!($lines -match 'SoundNight fades=')) { throw "No night review in this build. See $log" }
        if ($Pass -eq 'Night') {
            if (!($lines -match 'CricketSolo seconds=90')) { throw "Missing cricket continuity test. See $log" }
            & $python -B "$PSScriptRoot\ExportNightSound.py" "$dir"
            if ($LASTEXITCODE) { throw "Night WAV export failed. See $log" }
        }
    }
    if ($wind -or $film) {
        $lines -match 'SoundWind|SoundMix window=16|RiderSoundtrack|RiderReview PASSED'
        & $python "$PSScriptRoot\ExportRiderSound.py" "$dir"
        if ($LASTEXITCODE) { throw "WAV export failed. See $log" }
    }
    $result='Passed'
} finally {
    $lock.Dispose()
    if ($ticket) {
        $bytes=Measure-MotoOutput $dir
        Complete-MotoOutput $ticket $result $bytes $bytes -Incomplete:($run -and !$run.HasExited)
    }
}
