# Run with the Development Editor built and closed. Uses MSVC and the existing UE JPEG library.
param([string]$Engine=$env:UE59_ROOT,[switch]$ReuseSurvey,[switch]$Preview)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (!$Engine) { $Engine=Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$jpeg=Join-Path $Engine 'Engine\Source\ThirdParty\libjpeg-turbo\3.0.0'
$vs=& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'MSVC environment missing'}
Push-Location $root
try {
    if(!$ReuseSurvey){
        $log="$root\Saved\Logs\AtlasSurvey.log"
        $started=Get-Date
        $args22='"'+$root+'\MotorcycleSimulator.uproject" /Game/Maps/FlintBend -game -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -CountyTest -AtlasSurvey -unattended -NoLiveCoding -nop4 -nosplash -RenderOffscreen -windowed -dx12 -nosound -seconds=120 -noraytracing -ResX=1280 -ResY=720 -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0" -abslog="'+$log+'"'
        $run=Start-Process -FilePath "$Engine\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList $args22 -WindowStyle Hidden -Wait -PassThru
        if($run.ExitCode -or !(Select-String -Path $log -Pattern 'AtlasSurvey finished' -Quiet) -or (Get-Item Saved/Atlas22.bin).LastWriteTime -lt $started){throw 'Unreal survey failed'}
    }
    $command='call "'+$vs+'\Common7\Tools\VsDevCmd.bat" -arch=x64 -no_logo && cl /nologo /O2 /fp:fast /EHsc /std:c++17 /MT /I"'+$jpeg+'\include" Tools\AtlasBake.cpp /FoSaved\AtlasBake.obj /FeSaved\AtlasBake.exe "'+$jpeg+'\lib\Win64\Release\turbojpeg-static.lib"'
    & $env:ComSpec /d /c $command
    if($LASTEXITCODE){throw 'Baker compilation failed'}
    if($Preview){ & .\Saved\AtlasBake.exe preview } else { & .\Saved\AtlasBake.exe full }
    if($LASTEXITCODE){throw 'Atlas generation failed'}
    if(!$Preview){
        Add-Type -AssemblyName System.Drawing
        $catalog=Get-Content "$root\Content\Atlas\v1\catalog.txt"
        $cards=@($catalog | Where-Object {$_ -notmatch '^(t_|overview$)'})
        if($cards.Count -ne 7 -or $cards -notcontains 'flint-river-motor-works'){throw 'Unexpected postcard registry'}
        foreach($id in $cards){
            $photo=Get-ChildItem "Saved\Screenshots\WindowsEditor\Survey22-$id*.png" | Sort-Object LastWriteTime -Descending | Select-Object -First 1
            if(!$photo -or (!$ReuseSurvey -and $photo.LastWriteTime -lt $started)){throw "Missing $id"}
            $src=[Drawing.Image]::FromFile($photo.FullName)
            $thumb=[Drawing.Bitmap]::new($src,768,432)
            try { $thumb.Save("$root\Content\Atlas\v1\$id.jpg",[Drawing.Imaging.ImageFormat]::Jpeg) }
            finally { $src.Dispose(); $thumb.Dispose() }
        }
        $files=Get-ChildItem "$root\Content\Atlas\v1" -Filter '*.jpg' -File | ForEach-Object BaseName
        if(Compare-Object $catalog $files){ throw 'Missing or stale aerial JPEGs. Compare the survey catalog to Content/Atlas/v1.' }
        foreach($key in 't_4_8_8','t_6_32_32','t_6_32_33','t_6_32_34','t_6_32_35','t_6_33_34','t_6_33_35'){
            if($catalog -notcontains $key){ throw "Missing Motor Works coverage in $key" }
        }
        Write-Output "Atlas inventory verified. $($files.Count) JPEGs including $($cards.Count) postcards."
    }
} finally { Pop-Location }
