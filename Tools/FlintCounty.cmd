@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not exist "MotorcycleSimulator.exe" (
    echo Run FlintCounty.cmd inside the packaged Windows folder.
    exit /b 1
)
set "CHECK=-fullscreen"
if /i "%~1"=="-Verify" set CHECK=-windowed -ResX=1600 -ResY=900 -unattended -CountyTest -PitchView -benchmark -fps=60 -seconds=90 -RenderOffscreen -nosound -UserDir="%~f2" -abslog="%~f2\Replay.log"
"%~dp0MotorcycleSimulator.exe" /Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase -dx12 -noraytracing -nosplash -ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0" %CHECK%
exit /b %errorlevel%
