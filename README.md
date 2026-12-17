# Motorcycle Rider Training Simulator

A personal Unreal Engine C++ project for practicing motorcycle controls and recognizing hazards from a first-person helmet view. It is not a substitute for real-world motorcycle training.

**First playable, Win64 Development Editor.** A single assisted motorcycle on a closed 120 × 80 m course. The provisional drive and brake gains serve this exercise only. Full sprint acceptance and physical validation are open.

## Ride

Double-click [Ride.cmd](Ride.cmd) from the project folder after building once. On this PC the Editor DLL has already been built. The launcher opens a 1600 × 900 standalone game using UE 5.9. Click inside the game, release all controls, then press W. Close the game with Alt+F4. Another option is to open the project and select Play → Standalone Game. The map builds its geometry when play begins.

| Action | Keyboard | Gamepad mapping |
| --- | --- | --- |
| Accelerate | W | Right trigger |
| Front brake | Space | Left trigger |
| Rear brake | S | Bottom face button |
| Steer left / right | A / D | Left stick X |
| Look, release to center | Arrow keys | Right stick |
| Return to start | R | Top face button |

Follow the mint arrows. Tap W to keep the display near 12 km/h for the marked route. Tap D through the right bend, then A through the left. Holding a direction gives a tighter 6 m turn at low speed. Straighten at the second gate and brake in the amber box. Both brake bars can fill at once. A stop below 0.72 km/h for half a second after gate two scores the bike's center. Press R after a collision or to retry, then release all controls.

For a faster straight run, hold W from spawn. The bike approaches 50 km/h. Press Space and S together at the end of the straight markings to try a full stop before the far wall.

## Build the Editor target on Windows x64

Run PowerShell from the directory containing `MotorcycleSimulator.uproject`. This example uses the detected installation. Adjust `$engine` for another machine. Save work before closing the Editor if Live Coding blocks the build.

```powershell
$engine = Join-Path $env:USERPROFILE 'Epic Games\UE_5.9'
$build = Join-Path $engine 'Engine\Build\BatchFiles\Build.bat'
$project = (Resolve-Path .\MotorcycleSimulator.uproject).Path
& $build MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex
$LASTEXITCODE
```

Check the exit code, action list and warnings. A zero exit code with "Target is up to date" means the previous outputs were accepted. For another installation set `UE59_ROOT` in the launching shell. To run directly from the same PowerShell session use

```powershell
& "$engine\Engine\Binaries\Win64\UnrealEditor.exe" $project -game -windowed -ResX=1600 -ResY=900 -NoLiveCoding -nosplash
```

## Project layout

- `Source/` holds the game and Editor targets and the single `MotorcycleSimulator` runtime module.
- `Config/` contains the project defaults. Keep Android File Server disabled and its token empty in tracked configuration. Review local overrides and credentials before staging.
- `Content/Maps/PracticeLot.umap` is the game and editor default. It stores the game mode override, course actor and rider start. Its one-time creation script is in `Tools/`. No regeneration is needed.
- `Tools/VerifyRide.ps1` runs the [automated game checks](Docs/TEST_PLAN.md). Logs and captures stay under `Saved/`.
- `.vsconfig` describes requested Visual Studio components. Generated solutions, build output and local backups are ignored. Check binary-only plugins for required vendor files before adding them.

## Development guide

| Need | Document |
| --- | --- |
| Working rules and evidence labels | [AGENTS.md](AGENTS.md) |
| Prototype scope and pass criteria | [Project specification](Docs/PROJECT_SPEC.md) |
| Input, simulation and presentation boundaries | [Architecture](Docs/ARCHITECTURE.md) |
| Provisional model, units and validation | [Physics specification](Docs/PHYSICS_SPEC.md) |
| Milestones and weekly cadence | [Roadmap](Docs/ROADMAP.md) |
| Sprint status and original 50-hour plan | [Sprint 01](Docs/SPRINT_01.md) |
| Reproduction steps and measurements | [Test plan](Docs/TEST_PLAN.md) |
| Work performed and known issues | [Development log](Docs/DEVELOPMENT_LOG.md) |
