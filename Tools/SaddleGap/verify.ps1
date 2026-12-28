# Serialize each run and collect fresh evidence without touching the rider's profile.
param([string[]]$Runs=@('Check','Views'),[string]$Data='Saved\SaddleGap01\SaddleR07',
    [string]$Engine=$env:UE59_ROOT,[int]$Seconds=18,
    [ValidatePattern('^[A-Za-z0-9_]*$')][string]$Label='',
    [string]$Extra='', [string]$Commands='', [ValidateRange(0,10000000)][int]$CsvFrames=0, [switch]$Personal,
    [switch]$NoDevicePoll,[switch]$Farm3ESeed,[string]$Purpose='', [switch]$PassThru,
    [switch]$KeepArtifacts,[ValidateRange(0,1048576)][int]$MaxNewMiB=0,
    [ValidateRange(0,1048576)][int]$EstimateMiB=0,[string]$Justification='')
$ErrorActionPreference='Stop'
. "$PSScriptRoot\..\TestArtifacts.ps1"
$started=[datetime]::UtcNow
if (!$Engine) {$Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9'}
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$editor=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor.exe'
$project=Join-Path $root 'MotorcycleSimulator.uproject'
$path=(Resolve-Path -LiteralPath $Data).Path
if (!$Runs.Count) {throw 'Request at least one rendering run.'}
$sweep=$Extra -match '(?:^|\s)-SaddleSweep(?:\s|$)'
$format=Get-Content -LiteralPath (Join-Path $path 'Route.txt') -TotalCount 1
$network=$format -in 'MapC01','MapC02','MapC03'
if ($format -eq 'MapC03') {$Extra+=' -Hymnal'; if(Test-Path "$Data\HymnalSites.txt") {$Extra+=' -HymnalActive'}}
if ($format -eq 'MapC02') {$Extra+=' -MapCLand'}
if ($network) {$Extra+=' -MapCRegion'}
$timeout=if ($Extra -match '\s*-(MapCReal|RiverPass)\b') {1800} elseif ($sweep) {840} else {300}
# Retain a complete request list, even for an interrupted or failed batch.
$checks=New-Item -ItemType Directory -Path "$root\Saved\SaddleGap01\Checks" -Force
$batch=Join-Path $checks.FullName ('{0:yyyyMMdd-HHmmss-fff}-{1}-{2}.json' -f (Get-Date),$PID,$Label)
$entries=@(foreach ($run in $Runs) {
    if ($run -notmatch '^(Check|Traverse|Views|Pace|Film)([0-4])?(-[0-9.]+)?(-[0-9.]+)?(-Down)?$') { throw "Unknown test $run" }
    if ($sweep -and $Matches[1] -ne 'Pace') {throw 'Use -SaddleSweep with Pace.'}
    [pscustomobject]@{Run=$run;Mode=if ($sweep) {'Sweep'} else {$Matches[1]}
        Layer=if ($null -ne $Matches[2]) {$Matches[2]} else {4}
        Hour=if ($Matches[3]) {$Matches[3].Substring(1)} else {'12'}
        Station=if ($Matches[4]) {'-SaddleStart='+$Matches[4].Substring(1)} else {''}
        Direction=if ($Matches[5]) {'-FireTowerDown'} else {''}
        Log=$null;ExitCode=$null;StartedUtc=$null;FinishedUtc=$null;ElapsedSeconds=$null;Artifacts=$null}
})
$pollDevice=(!$NoDevicePoll -and $null -ne (Get-Command nvidia-smi.exe -ErrorAction SilentlyContinue))
$revision='unknown'
if (Get-Command git -ErrorAction SilentlyContinue) {
    try {
        $head=git -C $root rev-parse --verify HEAD 2>$null
        if ($LASTEXITCODE -eq 0) {$revision=$head}
    } catch { Write-Verbose 'No local Git revision available' }
}
$module=Join-Path $root 'Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll'
$plan=@{Requested=$Runs.Count;Runs=$entries;DevicePolling=$pollDevice
    KeepArtifacts=[bool]$KeepArtifacts;MaxNewMiB=$MaxNewMiB
    StartedUtc=$started.ToString('o');FinishedUtc=$null;ElapsedSeconds=$null;Result='Incomplete'
    Purpose=if ($Purpose.Trim()) {$Purpose} else {("$Label "+($Runs -join ', ')).Trim()}
    Revision=$revision;ModuleSha256=if (Test-Path -LiteralPath $module) {(Get-FileHash -LiteralPath $module).Hash}}
$launchFailure=$null
$tickets=@{}
$busy=$null
Write-Host "Rendering manifest $batch"
$lock=[IO.File]::Open((Join-Path $root 'Saved\MotorcycleSimulator.lock'),'OpenOrCreate','ReadWrite','None')
try {
    $written=[long]0
    foreach ($entry in $entries) {
        if ($MaxNewMiB -and $written -ge $MaxNewMiB*1MB) {
            throw "Artifact budget reached after $written bytes. Keeping evidence and stopping before the next run."
        }
        if (Get-Process -Name UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool,MotorcycleSimulator -ErrorAction SilentlyContinue) {
            throw 'Another Unreal session is running.'
        }
        $run=$entry.Run
        $test=if ($sweep) {'Pace'} else {$entry.Mode}
        $layer=$entry.Layer
        $hour=$entry.Hour
        $station=$entry.Station
        $direction=$entry.Direction
        $folder=Join-Path $root ('Saved\SaddleGap01\Runs\{0:yyyyMMdd-HHmmss}-{1}-{2}' -f (Get-Date),$PID,$run)
        if ($Label) {$folder+="-$Label"}
        $estimate=Get-MotoProjection $entry.Mode $Extra $CsvFrames $EstimateMiB
        $remaining=if ($MaxNewMiB) {$MaxNewMiB*1MB-$written} else {0}
        New-MotoTestRun $folder
        try {
            $tickets[$folder]=Start-MotoOutput $folder $estimate $plan.Purpose $Justification $remaining
        } catch {
            # The newly created empty directory cannot contain any test evidence.
            [IO.Directory]::Delete($folder,$false)
            throw
        }
        $log=Join-Path $folder 'run.log'
        $runStart=[datetime]::UtcNow
        $entry.StartedUtc=$runStart.ToString('o')
        $entry.Log=$log
        if ($KeepArtifacts) {[IO.File]::WriteAllText("$folder\.keep",'Pinned by verify.ps1')}
        $plan | ConvertTo-Json -Depth 3 | Set-Content -LiteralPath $batch -Encoding UTF8
        $flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash -game -NoLiveCoding -SkipTitle -CountyTest -unattended -nosound -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.VSync 0,t.MaxFPS 0"'
        # A phase seek alone cannot update a fixed sky. Select the right sky before BeginPlay.
        $sky=if ($hour -eq '12') {'-CountyDaylight'} elseif ($hour -eq '18') {'-GoldenHour'} else {"-AfterDarkHour=$hour"}
        if ($Personal) {
            $old=Join-Path $root 'LocalBuilds\SaddleGap01\Saved'
            if ($Farm3ESeed) {
                $old=Join-Path $root "Saved\ArtLab01\Seed"
                foreach ($record in Get-Content "$old.sha256") {
                    if ((Get-FileHash -LiteralPath (Join-Path $old $record.Substring(66))).Hash -ne $record.Substring(0,64)) {throw "Farm comparison profile mismatch"}
                }
                Write-Host "Farm profile $((Get-FileHash -LiteralPath "$old.sha256").Hash)"
                Copy-Item "$old.sha256" "$folder\Seed.sha256"
                (Get-FileHash "$root\Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll").Hash | Set-Content "$folder\DLL.sha256" -Encoding ASCII
            }
            New-Item -ItemType Directory -Path "$folder\Saved\Automation" -Force | Out-Null
            foreach ($item in 'County','Tuning','Controllers','EngineAudio','MenuMusic','FlintEnvironment','ImpactAudio','Config') {
                if (Test-Path -LiteralPath "$old\$item") {Copy-Item -LiteralPath "$old\$item" -Destination "$folder\Saved" -Recurse}
            }
            Copy-Item -LiteralPath "$old\County\Graphics.json" -Destination "$folder\Saved\Automation\CountyGraphics.json"
            if ($Farm3ESeed) {
                $lnk=@{Arguments="-MT07Session="+(Get-Content -LiteralPath "$old\EngineAudio\AudioV2Session.txt" -Raw).Trim()}
            } else {
                $lnk=(New-Object -ComObject WScript.Shell).CreateShortcut((Join-Path $root 'Ultimate Flint County - Saddle Gap.lnk'))
            }
            if ($lnk.Arguments -notmatch '-MT07Session=([0-9-]+)') {throw 'Missing audio session'}
            $flags=$flags.Replace('-nosound -RenderOffscreen -windowed',"-fullscreen -LiveTest -CountyReloadGraphics -MT07AudioV2 -ImpactAudition -MT07Session=$($Matches[1])").Replace(',r.VSync 0,t.MaxFPS 0','')
            $sky=''
            if ($hour -in '12','18','22' -or ($Farm3ESeed -and $hour -eq '6')) {
                $copy="$folder\Saved\Automation\CountyGraphics.json"
                $profile=Get-Content -Raw -LiteralPath $copy | ConvertFrom-Json
                $profile.light=if ($hour -eq '22') {3} elseif ($hour -eq '18') {1} elseif ($hour -eq '6') {2} else {0}
                $profile.cycle=0
                $profile | ConvertTo-Json | Set-Content -Encoding UTF8 -LiteralPath $copy
                if ($hour -eq '22') {$sky='-SaddleFixedNight'}
            }
        }
        # On a real-time lap the default CSV end waits for disk finalization
        # mid-ride. Keep the complete shadow profile and its existing checks.
        # An explicit csv.BlockOnCaptureEnd 1 reproduces the original control.
        if ($CsvFrames -gt 0 -and $Extra -match '(?:^|\s)-MapCReal(?:\s|$)' -and
            $Commands -notmatch 'csv\.BlockOnCaptureEnd\b') {
            $flags=$flags.TrimEnd('"')+',csv.BlockOnCaptureEnd 0"'
        }
        if ($Commands) {$flags=$flags.TrimEnd('"')+','+$Commands+'"'}
        if ($CsvFrames) {$flags+=" -csvCategories=VSM,GPU -csvGpuStats -csvCaptureFrames=$CsvFrames"}
        $options='"'+$project+'" '+$flags+' -SaddleGap="'+$path+'" -UserDir="'+$folder+'" -abslog="'+$log+'" '+
            "$sky -Saddle$test -SaddleLayer=$layer -SaddleHour=$hour -SaddleSeconds=$Seconds $station $direction $Extra"
        Write-Host $folder
        $style=if ($Personal) {'Normal'} else {'Hidden'}
        if ($Personal -and !$KeepArtifacts) {Register-MotoAudio $folder $old}
        $proc=Start-Process -FilePath $editor -ArgumentList $options -WorkingDirectory $root -WindowStyle $style -PassThru
        $busy=$folder
        Set-MotoChild $tickets[$folder] $proc
        $deadline=(Get-Date).AddSeconds($timeout)
        $recording=$test -in 'Views','Film','Check','Traverse' -or $Extra -match '-P021Capture|-MapCDrive|-StandViews|-FarmClip'
        while (!$proc.WaitForExit(1000)) {
            Watch-MotoOutput $tickets[$folder] $proc -Measure:$recording
            if ((Get-Date) -gt $deadline) {throw "Timeout in $run, inspect PID $($proc.Id)"}
            if ($pollDevice) {
                & nvidia-smi.exe --query-gpu=timestamp,memory.used,utilization.gpu --format=csv,noheader,nounits |
                    Add-Content -LiteralPath (Join-Path $folder 'device.csv')
            }
        }
        $busy=$null
        $entry.ExitCode=$proc.ExitCode
        $runEnd=[datetime]::UtcNow
        $entry.FinishedUtc=$runEnd.ToString('o')
        $entry.ElapsedSeconds=[math]::Round(($runEnd-$runStart).TotalSeconds,3)
        $actual=Measure-MotoOutput $folder
        $written+=$actual
        if ($actual -gt $estimate) {throw "Output exceeded its $estimate byte reservation. Preserve evidence and revise forecast."}
        if (Test-Path -LiteralPath $log) {
            Select-String -LiteralPath $log -Pattern 'Saddle(Pace end|Check courses|Survey| sweep complete)|FireTowerTest (PASSED|FAILED)' |
                ForEach-Object {Write-Host $_.Line}
        }
    }
} catch {
    # Preserve the launch/timeout reason and inspect even partial logs below.
    Write-Warning $_
    $launchFailure=$_
} finally {
    $lock.Dispose()
    $plan | ConvertTo-Json -Depth 3 | Set-Content -LiteralPath $batch -Encoding UTF8
}
try {
    & "$PSScriptRoot\check_render.ps1" -Batch $batch
    if ($launchFailure) {throw $launchFailure}
    $plan.Result='Passed'
} finally {
    if ($plan.Result -ne 'Passed') {$plan.Result='Failed'}
    # Only finalize fresh profiles once the entire batch passes the evidence gate.
    foreach ($entry in $entries) {
        if (!$entry.Log) {continue}
        $dir=Split-Path -Parent $entry.Log
        $partial=$dir -eq $busy -and !$proc.HasExited
        try {
            $entry.Artifacts=Complete-MotoTestRun $dir $plan.Result -Keep:$KeepArtifacts
            if ($partial) {$entry.Artifacts.Policy='Incomplete'}
            if ($entry.Artifacts.BytesKept -gt 512MB) {Write-Warning "Large run retained. Review storage before repeating $($entry.Log)"}
        } catch {
            $entry.Artifacts=@{Policy='Incomplete';Error=$_.Exception.Message;BytesKept=$null;BytesBefore=$null}
            Write-Warning "Artifact accounting incomplete for $($entry.Log): $($_.Exception.Message)"
        }
        $a=$entry.Artifacts
        Complete-MotoOutput $tickets[$dir] $plan.Result $a.BytesBefore $a.BytesKept $a.NewCacheBytes -Incomplete:($a.Policy -eq 'Incomplete')
    }
    $plan.RetainedBytes=[long]0
    $plan.ScratchBytesSaved=[long]0
    $plan.Accounting='Complete'
    foreach ($entry in $entries) {
        if ($entry.Artifacts) {
            if ($entry.Artifacts.Policy -eq 'Incomplete') {$plan.Accounting='Incomplete'}
            $plan.RetainedBytes+=$entry.Artifacts.BytesKept+$entry.Artifacts.NewCacheBytes
            $plan.ScratchBytesSaved+=$entry.Artifacts.BytesRemoved-$entry.Artifacts.NewCacheBytes
        }
    }
    if ($plan.Accounting -eq 'Incomplete') {
        $plan.ObservedBytes=$plan.RetainedBytes
        $plan.RetainedBytes=$null
        Write-Warning "Storage incomplete. Observed $($plan.ObservedBytes) bytes. Reconcile with DevelopmentStorage.ps1 Status."
    } else {Write-Host "Accounted run data: $($plan.RetainedBytes) bytes retained, $($plan.ScratchBytesSaved) scratch bytes saved."}
    $finished=[datetime]::UtcNow
    $plan.FinishedUtc=$finished.ToString('o')
    $plan.ElapsedSeconds=[math]::Round(($finished-$started).TotalSeconds,3)
    $plan | ConvertTo-Json -Depth 3 | Set-Content -LiteralPath $batch -Encoding UTF8
}
if ($PassThru) {$batch}
