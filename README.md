# Motorcycle Rider Training Simulator

A personal Unreal Engine C++ project for practicing motorcycle controls and recognizing hazards from a first-person helmet view. It is not a substitute for real-world motorcycle training.

**Assignment 001 baseline, 2026-12-16.** The blank project module compiled for the Development Editor target. There is no rideable motorcycle, custom map or exercise yet. Runtime, performance and physical accuracy remain untested in this assignment.

## Build the Editor target on Windows x64

Run PowerShell from the directory containing `MotorcycleSimulator.uproject`. This example uses the detected installation. Adjust `$engine` for another machine. Save work before closing the Editor if Live Coding blocks the build.

```powershell
$engine = Join-Path $env:USERPROFILE 'Epic Games\UE_5.9'
$build = Join-Path $engine 'Engine\Build\BatchFiles\Build.bat'
$project = (Resolve-Path .\MotorcycleSimulator.uproject).Path
& $build MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex
$LASTEXITCODE
```

Check the exit code, action list and warnings. A zero exit code with "Target is up to date" means the previous outputs were accepted. See [the baseline record](Docs/DEVELOPMENT_LOG.md) for the explicit compile, tool versions and diagnostics. Open the `.uproject` in UE 5.9 to inspect the template. The game default points to `/Engine/Maps/Templates/OpenWorld`.

## Project layout

- `Source/` holds the game and Editor targets and the single `MotorcycleSimulator` runtime module.
- `Config/` contains the project defaults. Keep Android File Server disabled and its token empty in tracked configuration. Review local overrides and credentials before staging.
- `Content/` is reserved for authored assets. It currently has only empty directories, which Git does not track.
- `.vsconfig` describes requested Visual Studio components. Generated solutions, build output and local backups are ignored. Check binary-only plugins for required vendor files before adding them.

## Development guide

| Need | Document |
| --- | --- |
| Working rules and evidence labels | [AGENTS.md](AGENTS.md) |
| Prototype scope and pass criteria | [Project specification](Docs/PROJECT_SPEC.md) |
| Input, simulation and presentation boundaries | [Architecture](Docs/ARCHITECTURE.md) |
| Provisional model, units and validation | [Physics specification](Docs/PHYSICS_SPEC.md) |
| Milestones and weekly cadence | [Roadmap](Docs/ROADMAP.md) |
| Next assignment and 50-hour plan | [Sprint 01](Docs/SPRINT_01.md) |
| Reproduction steps and measurements | [Test plan](Docs/TEST_PLAN.md) |
| Work performed and known issues | [Development log](Docs/DEVELOPMENT_LOG.md) |
