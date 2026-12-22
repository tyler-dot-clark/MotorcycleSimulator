# Flint County

Ride a manual Yamaha MT-07 through 24 connected roads in a fictional corner of northern Alabama. Follow the river, climb the switchbacks or practice clutch engagement at Flint River Motor Works. A full day passes in an hour of riding.

**[Download Playtest 001 for Windows x64 · 917 MB](https://github.com/tyler-dot-clark/MotorcycleSimulator/releases/download/v0.4-after-dark-overnight/FlintCounty-Playtest-001-FullAudio.zip)** · [Release notes](https://github.com/tyler-dot-clark/MotorcycleSimulator/releases/tag/v0.4-after-dark-overnight) · [Contribute](#contribute)

<p>
  <img src="Content/Atlas/v1/lookout-dam.jpg" width="32%" alt="Lookout Dam and the wooded hills along the river">
  <img src="Content/Atlas/v1/flint-river-motor-works.jpg" width="32%" alt="Workshop bays at Flint River Motor Works">
  <img src="Content/Atlas/v1/milltown.jpg" width="32%" alt="Brick storefronts on Milltown's main street">
</p>

## Playtest

You need **64-bit Windows**, a **DirectX 12** graphics card and an **Xbox controller or keyboard**. The ZIP includes the game, recorded engine and impact sounds, wildlife and music. You can play without installing Unreal Engine or Git.

1. **Extract All** into a folder you can write to. Keep the `Windows` and `Rider` folders together.
2. Double-click **Play Flint County.exe**. At the title screen, release the controls and press **A** or **Enter**.
3. The bike starts in neutral at the trading post. Follow the first three rows below, keeping the throttle closed until the engine starts.

| Action | Xbox controller | Keyboard |
| --- | --- | --- |
| Start engine | Hold View, tap X | I |
| Select first gear | Hold LB, tap B | Hold C, tap Q |
| Pull away | Squeeze RT gently, release LB | Hold T for light throttle, release C |
| Steer | Left stick | A / D |
| Throttle | RT | W |
| Clutch | LB | C |
| Shift up / down | RB / B | E / Q |
| Front / rear brake | LT / A | Space / S |
| Recover after a fall | Y | R |
| Map / pause | Tap View / Menu | M / Esc |

**Where to ride first** · For a wide, flat practice area, open the map and press **LB** or **Page Up** once to select **Flint River Motor Works**. Choose **Ride from here**, move right and confirm. For a scenic ride, try [Copper Gap Road or Hurricane Creek](Docs/FLINT_COUNTY.md). The clock starts at noon. Change it under **Pause → Display & Graphics → Light & Air**.

**Stuck?** Pull the clutch as you stop. If the engine cuts out, release all controls and use the start command once to rearm, then again to start. Hold the clutch if you're in gear. See `START HERE.txt` in the ZIP for the included Visual C++ runtime and troubleshooting, or open the [full controls](Docs/RIDE_GUIDE.md#xbox-free-ride) and [map guide](Docs/COUNTY_ATLAS.md).

This is an unsigned simulator prototype. It is not a substitute for real-world motorcycle training.

## Give feedback

[Report an issue](https://github.com/tyler-dot-clark/MotorcycleSimulator/issues/new) with your playtest version, road or landmark, time of day and input device. Include what you did, what you expected and what happened. For performance problems, add your GPU and display resolution.

## Contribute

The simulator uses **Unreal Engine 5.9 and C++**. Start with the [project status](Docs/PROJECT_STATUS.md), [known issues](Docs/KNOWN_ISSUES.md) and [working guidelines](AGENTS.md). The `main` branch also contains a separate [experimental Fire Tower ride](Docs/FIRE_TOWER.md). Playtest 001 uses the [After Dark Overnight source](https://github.com/tyler-dot-clark/MotorcycleSimulator/tree/v0.4-after-dark-overnight).

### Build the Editor target on Windows x64

Install Unreal Engine 5.9 and the Visual Studio C++ components listed in [`.vsconfig`](.vsconfig). Clone your fork, then open PowerShell in the folder containing `MotorcycleSimulator.uproject`. Adjust the engine path for your installation.

```powershell
$env:UE59_ROOT = 'C:\Program Files\Epic Games\UE_5.9'
$project = (Resolve-Path .\MotorcycleSimulator.uproject).Path
$build = Join-Path $env:UE59_ROOT 'Engine\Build\BatchFiles\Build.bat'
& $build MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -eq 0) { .\CountyRide.cmd }
```

[CountyRide.cmd](CountyRide.cmd) starts the manual bike in Flint County. A fresh checkout uses synthesized engine audio. The recorded audio ships with the playtest ZIP and stays outside Git. See [audio setup](Docs/FLINT_AUDIO.md) for local development.

### Test and submit a change

1. Create a branch for one focused change. See the [architecture](Docs/ARCHITECTURE.md) and [physics model](Docs/PHYSICS_SPEC.md) for the boundaries between controls, simulation and presentation.
2. Close the game and Editor. Run the smoke checks from the same PowerShell window.

   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyRegression.ps1 -Tier Smoke -Build
   ```

3. Open a pull request with the problem, your approach, the checks you ran and any gaps. Include a screenshot for visual changes. Keep personal profiles, recordings, generated builds and logs out of the commit.

[Ride and tuning guide](Docs/RIDE_GUIDE.md) · [Regression tests](Docs/REGRESSION.md) · [Packaging](Docs/WINDOWS_DEMO.md) · [Roadmap](Docs/ROADMAP.md)
