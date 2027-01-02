# Flint County

A first-person motorcycle simulator set in a fictional corner of northern Alabama. Work the clutch on a manual Yamaha MT-07, follow the Flint River or head for the switchbacks.

[Build on Windows](#build-the-editor-target-on-windows-x64) · [Controls](Docs/RIDE_GUIDE.md#xbox-free-ride) · [Contribute](CONTRIBUTING.md) · [Report an issue](https://github.com/tyler-dot-clark/MotorcycleSimulator/issues/new)

## Choose a ride

| | Public source build | Garage 05 development |
| --- | --- | --- |
| What you need | This repository and Unreal Engine 5.9 | Source plus the private recovery set |
| Launch | [CountyRide.cmd](CountyRide.cmd) | **LATEST - Garage 05.lnk** |
| Starting point | Trading post | Flint River Motor Works |
| Start engine | Hold View and tap X, or press I | Tap View or press I |
| Audio | Synthesized by default | Restored local sound banks |

### Build the Editor target on Windows x64

Install Unreal Engine 5.9 and the Visual Studio C++ components in [.vsconfig](.vsconfig). Close Unreal, open PowerShell beside [MotorcycleSimulator.uproject](MotorcycleSimulator.uproject) and adjust the engine path. The last line launches the public county ride after a successful build.

```powershell
$env:UE59_ROOT = 'C:\Program Files\Epic Games\UE_5.9'
$project = (Resolve-Path .\MotorcycleSimulator.uproject).Path
$build = Join-Path $env:UE59_ROOT 'Engine\Build\BatchFiles\Build.bat'
& $build MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -eq 0) { .\CountyRide.cmd }
```

## First ride

Release the controls and press **A** or **Enter** at the title screen. Start the engine in neutral using the command for your build.

| Action | Xbox controller | Keyboard |
| --- | --- | --- |
| Select first gear from neutral | Hold LB and tap B | Hold C and tap Q |
| Pull away | Ease on RT and release LB gradually | Apply light throttle with T and release C |
| Steer | Left stick | A / D |
| Shift up or down | RB / B | E / Q |
| Front or rear brake | LT / A | Space / S |
| Recover | Y | R |

Pull the clutch as you come to a stop. For a longer ride, try [Copper Gap Road or Hurricane Creek](Docs/FLINT_COUNTY.md).

## Garage 05 development

The Town 03 world, motorcycle kit and recorded audio require a separate install. If you have the recovery set, follow the [restore and verification guide](Docs/GARAGE05_INTEGRATION.md). Open the generated shortcut in that checkout. Protect `Saved/Garage05/Player` before reinstalling.

[Garage controls and Survey](Docs/GARAGE_05.md) · [Local audio setup](Docs/FLINT_AUDIO.md)

## Give feedback

[Open an issue](https://github.com/tyler-dot-clark/MotorcycleSimulator/issues/new) with the ride, commit, location, time of day and input device. Include steps to reproduce the problem and what you expected. For frame rate issues, add your GPU and resolution.

## Contribute

[Set up a fork and test a change](CONTRIBUTING.md) · [Known issues](Docs/KNOWN_ISSUES.md) · [Regression tests](Docs/REGRESSION.md)

[Tools/Presets](Tools/Presets) contains the comparison rides and controller bench. Each preset calls [Ride.cmd](Ride.cmd). See the [ride guide](Docs/RIDE_GUIDE.md) for the available modes.

This simulator cannot replace real-world motorcycle training.
