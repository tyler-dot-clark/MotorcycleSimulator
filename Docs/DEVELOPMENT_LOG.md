# Development log

## 2026-12-16 — First playable, Phase A

Reviewed Assignment 001, sources, targets, configuration and all 21 candidate files. No prior commits, remotes, active Editor or Live Coding. Disabled the unused Android File Server and network setting. Kept an explicit empty SecurityToken because the installed plugin writes a new GUID for its default auto value. No nonempty credential assignments found in the candidate scan. Excluded local config overrides, crypto files, signing stores and environment files. Checked generated output, backup, IDE and plugin paths against representative authored paths with git check-ignore.

README Editor command with `-MaxParallelActions=4` on the same UE 5.9 installation succeeded (exit 0, zero actions after config invalidation). Same newer MSVC and Fab warnings. Assignment 001 remains the explicit template source compile. No gameplay tests at this checkpoint. No Git identity was configured, so local commits use a per-command Codex identity.

## 2026-12-16 — Assignment 001

**Result** — inspected the existing project before changes, initialized local Git, added ignore rules and planning documents, and compiled the original C++ translation unit for the Win64 Editor target. No motorcycle functionality was added.

### Initial state

- The project root contained the descriptor, Source, Config, empty Content subdirectories, .vsconfig, generated project and automation solutions, .vs, Backup, Binaries, DerivedDataCache, Intermediate and Saved. No parent or local Git repository was found. Existing Editor DLL, PDB and target receipt were already present.
- The descriptor associates with 5.9. Source has two target files, one module rules file, a header and a module registration file. No project plugins directory, authored maps, input assets or motorcycle classes were present. See [architecture](ARCHITECTURE.md) for module dependencies.
- GameDefaultMap points to the engine OpenWorld template. DefaultEngine.ini selects Desktop / Scalable, DX12 and SM6. Ray tracing, Lumen hardware ray tracing, Nanite and virtual shadow maps are enabled in configuration. Actual cost and runtime activation were not measured. DefaultGraphicsRHI appears twice with the same value. No config changes were made.
- Unreal Editor and Live Coding were not running during preflight. No application was closed. No software installation or global setting change was made.

### Local tool inventory

| Item | Observed evidence |
| --- | --- |
| Unreal Engine | Installed release 5.9.0, CL 61469031, from `%USERPROFILE%\Epic Games\UE_5.9\Engine\Build\Build.version` and the existing Editor log |
| Visual Studio | Community 2026 18.13.2, installation 18.13.12514.329 via vswhere. MSBuild.exe file version 18.13.2.60702 |
| C++ | One UBT x64 toolchain, MSVC 14.52.37032 in VC\Tools\MSVC\14.52.37025. cl.exe file version 19.52.37032.0 |
| Windows SDK | Includes, libraries and UBT detection for 10.0.26100.0 and 10.0.28000.0. Build selected 10.0.26100.0 |
| Other tools | UBT used its bundled .NET 10.0 win-x64 SDK and reported Intel ISPC 1.24.0. VS LLVM tools included clang-format and clang-tidy. No clang-cl was found in the inspected VS tools or on PATH. |
| Git | 2.52.0.windows.1 from Program Files\Git\cmd |

The existing `.vsconfig` requests 14.50 components and Clang. It does not establish which tools are installed.

### Baseline build evidence

Commands are reproduced in the [README](../README.md) and [test plan](TEST_PLAN.md). All attempts used `MotorcycleSimulatorEditor Win64 Development`, the absolute project path and `-WaitMutex`.

| Attempt | Result |
| --- | --- |
| Initial sandboxed Build.bat | Exit 999 at the batch directory check. Engine\Source and the batch script existed. UBT did not start. |
| Same command with normal user access | Exit 0, Result Succeeded. UBT invalidated its makefile because of the pre-existing DefaultEngine.ini change, then reported the target up to date, zero actions. |
| Additional `-SingleFile` argument targeting `Source\MotorcycleSimulator\MotorcycleSimulator.cpp` | Exit 0, Result Succeeded. UBA ran one action, `Compile [x64] MotorcycleSimulator.cpp`, with 3.63 s reported executor time. |
| Normal target after source compile | Exit 0, Result Succeeded. Up to date, zero actions. No clean rebuild or fresh link was observed. |

UBT writes a rotating log at `%LOCALAPPDATA%\UnrealBuildTool\Log.txt`. The table preserves results across invocations.

**Open diagnostics**

- UBT reports MSVC 14.52.37032 is newer than its preferred 14.50.35717. The baseline compiled. Revisit if compiler problems arise. Ask before installing another toolset.
- The Fab plugin reports that FabToolset depends on ToolsetRegistry without a corresponding plugin dependency. No engine or plugin files were edited.
- An Android File Server token is present in `Config/DefaultEngine.ini`. Review how to handle it before the first commit or external sharing. Its value is intentionally omitted here.

### Repository and integrity

Initialized `main`. Initial sandbox ownership caused Git to reject the working tree under the developer account. Windows denied an owner change. Verified the new repository had no index, refs, objects or remotes, preserved its metadata under ignored `Backup/Assignment001-empty-git/` and initialized the active repository as the developer. Normal Git status then worked. No global Git exceptions, remote, staging, commits or pushes.

The ignore check passed for 13 generated or backup paths and 13 paths intended for version control, including representative maps, assets, source plugins and a Build resource. The first stdin probe included stray carriage returns. The repeated check passed with paths supplied as arguments. SHA-256 values for all five source files, four defaults, descriptor and .vsconfig matched the pre-build inventory.

### Handoff

| Area | Implemented | Compiled | Runtime-tested here | Physically validated |
| --- | --- | --- | --- | --- |
| Existing template module | Yes, pre-existing | Yes, single source action and incremental target check | No | Not applicable |
| Parking lot, controls and dynamics | No | No | No | No |
| Training, traffic, crash and scoring features | No | No | No | No |

No play session, performance capture, game target build, packaging or real-world validation was attempted. PL-01 through PL-09 remain unrun. The next proposed work is [Assignment 002](SPRINT_01.md), a stationary first-person spawn and placeholder lot.
