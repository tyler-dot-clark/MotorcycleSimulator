@echo off
setlocal
set "UE_ROOT=%UE59_ROOT%"
if not defined UE_ROOT set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" (
    echo Cannot locate UE 5.9. Set UE59_ROOT to its installation directory.
    pause
    exit /b 1
)
if not exist "%~dp0Binaries\Win64\UnrealEditor-MotorcycleSimulator.dll" (
    echo Build MotorcycleSimulatorEditor first. See README.md.
    pause
    exit /b 1
)
set "MODE="
set "QUALITY="
set "MAP="
set "DETAIL=,r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.42"
if /I "%~2"=="Performance" set "DETAIL="
if /I "%~2"=="Showcase" set "DETAIL=,r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.42,r.ScreenPercentage 112,r.DynamicRes.OperationMode 0"
if /I "%~2"=="Golden" set "DETAIL=,r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.42,r.ScreenPercentage 112,r.DynamicRes.OperationMode 0"
if /I "%~1"=="flint" set "MAP=/Game/Maps/FlintBend"
if /I "%~1"=="county" (
    if /I "%~2"=="Performance" set "QUALITY=-CountyPerformance"
    if /I "%~2"=="Showcase" set "QUALITY=-CountyShowcase"
    if /I "%~2"=="Golden" set "QUALITY=-CountyShowcase -GoldenHour"
    set MODE=-ManualRide -WheelRide -BalanceRide -County -noraytracing -ExecCmds="r.AntiAliasingMethod 2,r.Shadow.Virtual.ResolutionLodBiasDirectional 0,r.Shadow.Virtual.SMRT.RayCountDirectional 4,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0%DETAIL%"
    set "MAP=/Game/Maps/FlintBend"
)
if /I "%~1"=="valley" (
    set MODE=-ManualRide -WheelRide -BalanceRide -Valley -ExecCmds="r.AntiAliasingMethod 2"
    set "MAP=/Game/Maps/FlintBend"
)
if /I "%~1"=="manual" (
    set "MODE=-ManualRide -WheelRide -BalanceRide"
    if /I not "%~2"=="lot" set "MAP=/Game/Maps/FlintBend"
    if /I "%~2"=="wheels" set "MODE=-ManualRide -WheelRide"
    if /I "%~2"=="wheelslot" (
        set "MODE=-ManualRide -WheelRide"
        set "MAP="
    )
    if /I "%~2"=="classic" set "MODE=-ManualRide"
    if /I "%~2"=="classiclot" (
        set "MODE=-ManualRide"
        set "MAP="
    )
)
if /I "%~1"=="neutral" set "MODE=-EngineBench"
if /I "%~1"=="legacy" set "MODE=-LegacyRide"
if /I "%~1"=="controls" set "MODE=-ControllerBench"
start "" "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0MotorcycleSimulator.uproject" %MAP% -game -windowed -ResX=1600 -ResY=900 -NoLiveCoding -nosplash %MODE% %QUALITY%
