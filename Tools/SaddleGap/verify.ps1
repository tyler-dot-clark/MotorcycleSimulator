# Serialize each run and collect fresh evidence without touching the rider's profile.
param([string[]]$Runs=@('Check','Views'),[string]$Data='Saved\SaddleGap01\SaddleR07',
    [string]$Engine=$env:UE59_ROOT,[int]$Seconds=18,
    [ValidatePattern('^[A-Za-z0-9_]*$')][string]$Label='',
    [string]$Extra='', [string]$Commands='', [int]$CsvFrames=0, [switch]$Personal)
$ErrorActionPreference='Stop'
if (!$Engine) {$Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9'}
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$editor=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor.exe'
$project=Join-Path $root 'MotorcycleSimulator.uproject'
$path=(Resolve-Path -LiteralPath $Data).Path
$lock=[IO.File]::Open((Join-Path $root 'Saved\MotorcycleSimulator.lock'),'OpenOrCreate','ReadWrite','None')
try {
    foreach ($run in $Runs) {
        if (Get-Process -Name UnrealEditor,UnrealEditor-Cmd,UnrealBuildTool,MotorcycleSimulator -ErrorAction SilentlyContinue) {
            throw 'Another Unreal session is running.'
        }
        if ($run -notmatch '^(Check|Traverse|Views|Pace|Film)([0-4])?(-[0-9.]+)?(-[0-9.]+)?(-Down)?$') { throw "Unknown test $run" }
        $test=$Matches[1]
        $layer=if ($null -ne $Matches[2]) { $Matches[2] } else {4}
        $hour=if ($Matches[3]) { $Matches[3].Substring(1) } else {'12'}
        $station=if ($Matches[4]) {'-SaddleStart='+$Matches[4].Substring(1)} else {''}
        $direction=if ($Matches[5]) {'-FireTowerDown'} else {''}
        $folder=Join-Path $root ('Saved\SaddleGap01\Runs\{0:yyyyMMdd-HHmmss}-{1}-{2}' -f (Get-Date),$PID,$run)
        if ($Label) {$folder+="-$Label"}
        New-Item -ItemType Directory -Path $folder | Out-Null
        $log=Join-Path $folder 'run.log'
        $flags='/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash -game -NoLiveCoding -SkipTitle -CountyTest -unattended -nosound -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0,r.VSync 0,t.MaxFPS 0"'
        # A phase seek alone cannot update a fixed sky. Select the right sky before BeginPlay.
        $sky=if ($hour -eq '12') {'-CountyDaylight'} elseif ($hour -eq '18') {'-GoldenHour'} else {"-AfterDarkHour=$hour"}
        if ($Personal) {
            $old=Join-Path $root 'LocalBuilds\SaddleGap01\Saved'
            New-Item -ItemType Directory -Path "$folder\Saved\Automation" -Force | Out-Null
            foreach ($item in 'County','Tuning','Controllers','EngineAudio','MenuMusic','FlintEnvironment','ImpactAudio','Config') {
                if (Test-Path -LiteralPath "$old\$item") {Copy-Item -LiteralPath "$old\$item" -Destination "$folder\Saved" -Recurse}
            }
            Copy-Item -LiteralPath "$old\County\Graphics.json" -Destination "$folder\Saved\Automation\CountyGraphics.json"
            $lnk=(New-Object -ComObject WScript.Shell).CreateShortcut((Join-Path $root 'Ultimate Flint County - Saddle Gap.lnk'))
            if ($lnk.Arguments -notmatch '-MT07Session=([0-9-]+)') {throw 'Missing audio session'}
            $flags=$flags.Replace('-nosound -RenderOffscreen -windowed',"-fullscreen -LiveTest -CountyReloadGraphics -MT07AudioV2 -ImpactAudition -MT07Session=$($Matches[1])").Replace(',r.VSync 0,t.MaxFPS 0','')
            $sky=''
        }
        if ($Commands) {$flags=$flags.TrimEnd('"')+','+$Commands+'"'}
        if ($CsvFrames) {$flags+=" -csvCategories=VSM,GPU -csvGpuStats -csvCaptureFrames=$CsvFrames"}
        $options='"'+$project+'" '+$flags+' -SaddleGap="'+$path+'" -UserDir="'+$folder+'" -abslog="'+$log+'" '+
            "$sky -Saddle$test -SaddleLayer=$layer -SaddleHour=$hour -SaddleSeconds=$Seconds $station $direction $Extra"
        Write-Host $folder
        $style=if ($Personal) {'Normal'} else {'Hidden'}
        $proc=Start-Process -FilePath $editor -ArgumentList $options -WorkingDirectory $root -WindowStyle $style -PassThru
        $deadline=(Get-Date).AddMinutes(5)
        while (!$proc.WaitForExit(1000)) {
            if ((Get-Date) -gt $deadline) {throw "Timeout in $run, inspect PID $($proc.Id)"}
            if (Get-Command nvidia-smi.exe -ErrorAction SilentlyContinue) {
                & nvidia-smi.exe --query-gpu=timestamp,memory.used,utilization.gpu --format=csv,noheader,nounits |
                    Add-Content -LiteralPath (Join-Path $folder 'device.csv')
            }
        }
        $body=Get-Content -Raw -LiteralPath $log
        Select-String -LiteralPath $log -Pattern 'Saddle(Pace end|Check courses|Survey|Views captures)|FireTowerTest (PASSED|FAILED)' |
            ForEach-Object {Write-Host $_.Line}
        $expected=if ($hour -eq '12') {'preset=0 cycle=0'} elseif ($hour -eq '18') {'preset=1 cycle=0'} else {'cycle=1'}
        if ($body -notmatch "County clock .*$expected hour=([0-9.]+)" -or
            [math]::Abs([double]$Matches[1]-[double]$hour) -ge .01) {throw "Incorrect lighting in $log"}
        if ($proc.ExitCode -or $body -notmatch 'Saddle scene ready' -or $body -notmatch 'FireTowerTest PASSED checks=\d+ failures=0' -or
             $body -match 'Fatal error|Assertion failed|Ensure condition failed|LogTemp: Error:') {throw "Failed $run, inspect $log"}
    }
} finally {$lock.Dispose()}
