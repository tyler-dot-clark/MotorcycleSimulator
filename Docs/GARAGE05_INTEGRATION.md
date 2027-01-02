# Garage 05 development ride

This Windows development checkout uses the Garage 05 source at `9b70704` and the Town 03 Survey. It shares the canonical project's Git history. Its private install and active rider data stay inside this checkout. Unreal Engine 5.9, a compatible Win64 C++ toolchain, .NET Framework and Python 3.11 or newer are required.

## Prepare a fresh checkout

From the project root, set `$backup` to the private folder containing `Garage05.zip` and `Garage05.json`. Set `$env:UE59_ROOT` to the editor installation. These steps are local only.

```powershell
python -B Tools/Garage05/Restore.py $backup
if ($LASTEXITCODE) { throw 'Restore failed' }
$project = (Resolve-Path MotorcycleSimulator.uproject).Path
& "$env:UE59_ROOT\Engine\Build\BatchFiles\Build.bat" MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE) { throw 'Editor build failed' }
./Tools/Garage05/Launcher.ps1
```

Open **LATEST - Garage 05.lnk** at the checkout root. Run the launcher setup again after moving the checkout, changing engine locations or rebuilding the launcher source. With no engine variable set the launcher setup uses the standard local Epic Games installation under the user's home folder.

The default restore installs the sound banks and lets the game create fresh preferences. Add `--settings` to seed missing settings from the private backup. Existing preferences are left alone. The active profile lives in `Saved/Garage05/Player`. Protect it before any clean or reinstall. Audio files in the EngineAudio review folder are the selected engine bank.

## Verification

Start uses the county's Motor Works entry on Workshop Drive, 22 m from the end facing J022. Keep the departure direction flag `-FireTowerDown` and omit station overrides in the release launcher. The Menu test checks the live pose after Start. The Road test alone overrides the entry to reproduce the Hemingway test route.

```powershell
python -B Tools/Garage05/Restore.py $backup --verify
```

The installer pins the private manifest and archive digests, checks Git exclusions, verifies tracked content and writes missing private inputs. It ignores old executables, launch scripts, project code and shortcuts in the ZIP. Verification checks installed data against the manifest without changing the profile. A mismatch requires inspection. Preserve the existing files before replacing anything.

The local launcher checks the active motorcycle kit, Survey, loading images and key world files before starting Unreal. The engine reads the kit at `Saved/Garage05/Kit-Air` in Garage mode. Other rides retain their existing path. World files live under `Saved/Expansion03`. Private Unreal packages are ignored under `Content`. A Git checkout alone cannot reproduce the ride.

For the managed integration tests use `Tools/DevelopmentStorage.ps1 Run` with pwsh and `Tools/Garage05/Check.ps1 -Output "{Output}" -Mode Menu` or `-Mode Road` during an open assignment. Use absolute script paths when the assignment runs from another worktree. Menu exercises the Garage and Survey with an isolated profile. Road exercises five powered Hemingway approaches. Both verify the live replica and use offscreen rendering. Tests do not require a capture archive.

This setup targets an editor ride. Keep private content, generated files, profiles and machine-specific launchers outside published history. A standalone playtest requires separate packaging and distribution checks.
