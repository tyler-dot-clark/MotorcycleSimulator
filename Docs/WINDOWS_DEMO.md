# Flint County on Windows x64

This local Development demo uses the current manual ride and Showcase graphics. Its physics are provisional. It cannot substitute for real-world training. See the [development log](DEVELOPMENT_LOG.md) for actual build and test results.

## Personal ride with recorded sound

With the original `Saved\EngineAudio\MT07-v1.wav` in place, run the [local setup](../Tools/SetupLocalRide.ps1) from PowerShell in the project root. Repeat after producing a new verified package.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\SetupLocalRide.ps1 -Verify
```

Double-click **Flint County.lnk** in the project root for the standalone game. Editor, audio preview and comparison shortcuts live in `LocalBuilds/Shortcuts`. Both shortcuts target GUI executables directly. They retain the manual County launcher options. The standalone shortcut selects the latest package with a passing replay log at setup time. To select a specific package, append `-Windows .\Packaged\<timestamp>\Windows`. Supply `-Engine` for a different UE installation.

If you have a prepared V2 bank, add `-AudioV2Session <identifier>` to the first setup command. The identifier is the directory name under `Saved/EngineAudio/Review` containing `Bank/v2.csv`, the numbered mono WAVs, `Lever.wav` and `Shift.wav`. Only letters, digits, hyphens and underscores are accepted. The [bank format](ARCHITECTURE.md) uses one row per loop. Use a new identifier when changing clips.

Setup remembers the selected bank in the private standalone profile. Subsequent setup runs reuse it. The standalone shortcut enables V2 with all six controls initially at 100%. **Pause → Audio → Engine mix** saves changes separately from Editor tuning. Verification expects V2 enabled with audible recording blend. Choose Restore default mix before verifying if you disabled it. The selected bank contributes its manifest, referenced loops and two event clips. Setup verifies copies by hash. A failed replay leaves the existing launcher in place.

[Flint County sound](FLINT_AUDIO.md) also allows the approved stereo score at `Saved/MenuMusic/FlintCounty-Menu.wav` and the water edit at `Saved/FlintEnvironment/River.wav`. Setup verifies specific SHA-256 hashes, preserves different files and places approved copies in the active profile’s `Saved` folder with the same relative paths. Leave these folders outside the Windows package. Without these files, menu gestures still play and water uses synthesis. An old package can still be launched with its saved shortcut. Keep that shortcut and its package together until listening acceptance.

The Editor shortcut uses the original WAV. A fresh standalone profile starts in `LocalBuilds\FlintCounty`. Refreshing the main link reuses its managed `-UserDir` and impact audio selection, including an approved Overnight profile. Setup copies the startup recording into its Saved\EngineAudio folder and verifies the hash. It refuses to overwrite a different WAV. On first setup it also seeds the separate local profile with any County, Tuning and Controllers folders from that package. Future rides using the shortcut keep their own progress across package updates.

Verification runs a real-time offscreen keyboard replay with a muted mixer. Require `EngineVoice local recording=1` and a successful landing. With V2 selected, also require the expected loop count, `EngineVoice V2 enabled=1` and `EngineVoice V2 recorded layer active` from a live mixer callback. Check the actual interactive log under the active profile’s `Saved\Logs` as well. The benchmark replay in PackageDemo disables audio and cannot verify that marker.

Keep Saved, LocalBuilds and machine-specific shortcuts private. Never include them with a distribution. The unmodified package and its command launcher still use synthesized audio without the private profile.

## Launch a prepared copy

Use the complete `Windows` folder in a short, writable path on a Windows x64 PC with DirectX 12 support. The player needs neither Unreal Editor nor a project checkout. The Visual C++ runtime installer is bundled at `Engine\Extras\Redist\en-us\vc_redist.x64.exe`. If installation is needed, obtain permission from the PC owner first. Packaging only stages the installer.

Inside that folder, double-click **FlintCounty.cmd** or run the following in PowerShell.

```powershell
.\FlintCounty.cmd
```

The launcher supplies the Flint Bend map and County, manual, wheel, balance and Showcase flags. Opening the bare executable can load the default Practice Lot. The launcher and both personal shortcuts open fullscreen. **Alt+Enter** toggles windowed mode. Offscreen verification keeps its fixed 1600 × 900 viewport. **Alt+F4** exits. Esc pauses the ride. Use Exit Game and confirm to close. For development append `-SkipTitle` to the full game arguments to bypass only the intro.

### Controller playtest

For the local rider comparison, run `Tools\SetupRiderComparison.ps1` after verifying the personal setup. From `LocalBuilds/Shortcuts`, launch **Flint County — Original Rider Experience** or **Flint County — New Rider Experience**. Close the current ride before switching. The two shortcuts share saved settings and private audio. See [the comparison procedure](RIDER_MOTION.md#local-ab-procedure).

1. Double-click **Flint County.lnk**. Leave the sticks resting, squeeze and release the triggers and click the sticks. The title should stay up. Press **A** and verify neutral, no engine and low beam.
2. Hold Back and tap X. Check the recorded starter and idle. Pull LB, tap B for first, squeeze RT gently and release LB. Check steering, combined brakes and vibration.
3. Try L3, the D-pad indicators and R3 in helmet and exterior views. On the high beam the blue light should stay lit through camera changes and pauses. Try each brake from the rear camera.
4. Tap Back in a ride to inspect the map and close it. Pause with Start, adjust a setting and resume. Check release gating. At rest unplug the active pad, try keyboard recovery or reconnect, neutralize and rearm. Check stop priority with Back + B.
   - Open with Back from Ride as well. Try X, Y, both triggers and bumpers. Check the [atlas](COUNTY_ATLAS.md) with the network disconnected. Decline once, then travel with a fresh confirmation. Release controls before riding out. Check recovery in the lot, L3, K and the recorded engine. Restart and verify only ridden roads were credited.
5. Check recovery, confirmed return to start, return to title and Exit Game. Relaunch, check saved preferences and restore defaults if desired.

### Manual acceptance on the demo PC

1. Press Enter at the title and wait for the trading post and the cockpit to appear. Check the map, trees, sky, road surfaces and moving mirror images. Click the game, release the controls and tap **I**. Expect idle in neutral and audible engine response.
2. Press **F3** for instruments and clutch status. Hold **C** until clutch pull reaches 100%, then tap **Q** for first. Hold **T** and release **C**. Confirm motion, steering with **A/D**, and separate **Space** front and **S** rear brake indicators. Pull **C** to stop without stalling.
3. Press **F3** again to hide telemetry. Check the compact riding map, **M** at rest for the atlas, **F5** graphics and **R** recovery. Close each panel before continuing. Release the controls on resume. Kill with **K**, then reset. Confirm the engine stays off. Tap **I** to rearm, release it, then tap **I** again to start.
4. Exit with **Alt+F4**. Confirm the game process ends and the launcher returns. Relaunch and check the saved graphics selection. Record the build folder, PC, observed behavior and any failures separately from the automated replay.

See the [full controls](RIDE_GUIDE.md#manual-mt-07) for shifts, lever timing and hill starts.

## Build and verify from the project root

Use the [development toolchain](../README.md) with UE 5.9, the Win64 SDK and C++ build tools. Set `UE59_ROOT` to the directory containing `Engine` if your installation differs from the existing scripts' default. Finish other Unreal builds, rides and regression runs first.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\PackageDemo.ps1 -Verify
```

The script shares a lock with the regression runner. It runs Build.bat for MotorcycleSimulatorEditor, then MotorcycleSimulator, both Win64 Development with at most four parallel compile actions. It passes those results to RunUAT BuildCookRun with `-skipbuild` to avoid a second compilation. The Game target and the Editor used by the cooker have different dependencies. A previous successful Editor build alone gives no evidence for this demo.

To run the separate controller, lighting and settings checks on an existing Development package, supply the Windows directory to [VerifyExperience](../Tools/VerifyExperience.ps1). It runs two processes in sequence with isolated test saves. Use `-HD` for 1920 × 1080. Add `-AudioV2Session <identifier>` to exercise V2 controls and settings reload in the isolated test profile without the private recordings. Run local setup verification separately.

The script writes a fresh ignored `Packaged\<timestamp>\` directory. On success use the exact launcher path printed at the end. To build and audit without starting a game, omit `-Verify`. That run leaves runtime verification open.

- **Windows** contains the bootstrap, Game executable, prerequisite installers, runtime files and a copy of [FlintCounty.cmd](../Tools/FlintCounty.cmd).
- **Audit** contains the UAT log, inventory and extracted project defaults. With `-Verify`, it also receives the isolated replay's log and screenshot. Keep these files private. UAT also uses the usual generated project directories.
- **Failure** returns a nonzero status. Inspect the first failing stage in `Audit\Package.log`, `Inventory.txt` or `Replay.log`. A partially created directory is insufficient evidence. Rerun after fixing the cause.

### What the checks cover

The cook explicitly includes `/Game/Maps/FlintBend` and both `Content/County` and `Content/Flint`. The scene, graphics and cockpit load materials by runtime string, including the alternate sky. A single inspectable pak uses loose cook output with Zen Store and IoStore disabled for this invocation. The script checks the inventory for project assets, defaults, executables and the x64 prerequisite. It rejects source, debug symbols, user settings, saved data and selected credential formats. It checks project configuration before cooking and again after extraction. Keep local recordings, tuning, legacy visit files and controller profiles outside the demo. The optional private engine recording is omitted. The synthesized sound path remains available.

The [offline atlas](COUNTY_ATLAS.md) ships as UFS data under `Content/Atlas/v1`. Package verification checks the catalog and every runtime JPEG against the pak inventory. Keep the survey binary, raw captures and personal audio outside that tree.

The [module](../Source/MotorcycleSimulator/MotorcycleSimulator.Build.cs) uses runtime mesh, rendering, Slate and input facilities. Modeling Tools is Editor-only in the project descriptor. Runtime foliage selects fast mesh construction. `WITH_DEV_AUTOMATION_TESTS` gates the bench and test hooks, including the [County replay](../Source/MotorcycleSimulator/CountyVerification.cpp). Normal County riding does not require a test flag. These checks target Development only.

With `-Verify`, the same packaged launcher starts a rendered offscreen DX12 replay at a fixed 60 Hz with sound disabled. It injects keyboard events through the controller, launches in first, shifts into second, performs a rapid release and checks landing and automatic exit. Success requires exit code zero, the expected world, cockpit, graphics, release and landing markers, the County pass marker and a new nonempty screenshot. Inspect the image for visible rendering defects. This run does not establish live frame pacing, human input, audio quality, a clean-PC launch or manual exit.

Keep the entire build local. Review the inventory and defaults before a demonstration. Development binaries and logs can retain machine paths. Do not include generated builds or private evidence in Git or GitHub releases.
