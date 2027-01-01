# Flint Pace 01

Private successor to Miltown 03 at c8f3f7a. Select the separate Flint Pace launcher to opt in. The Miltown 03 launcher, user profile, world and binary remain the rollback. No engine installation edits or global timer configuration.

## What runs

- The 60 Hz target still comes from the existing graphics profile. The motorcycle and mirrors keep their own simulation and capture clocks.
- The UE 5.9 game loop broadcasts OnBeginFrame just before UEngine::UpdateTimeAndHandleMaxTickRate. That engine method normally uses an ordinary sleep when more than 5 ms remain and yields for the final short wait. The Miltown 02 timing and wait reports showed a second cluster of long frames and unusually long waits. Reducing scene detail would confound this test.
- On Windows, the game module with `-FlintPace` creates one private high-resolution waitable timer in [FlintFramePace.cpp](../Source/MotorcycleSimulator/FlintFramePace.cpp). At frame start it measures remaining headroom from the actual previous engine timestamp. It targets 1 ms before the next 60 Hz deadline. UE handles the remaining time and updates its own clock. Late frames take no extra wait. No synthetic delta or catch-up burst.
- The pre-wait is bypassed for other limits, fixed or custom stepping, benchmarks and shutdown. It stays out of the editor, commandlets, dedicated servers and games with an existing max-rate handler at startup. Timer creation, arming or wait failure leaves normal UE pacing in charge. The module removes the callback and closes the OS handle at shutdown.
- Use the delegate on this toolchain. The first prototype crashed before frame one. MSVC 14.52 emitted a +7 byte adjustment for the empty base, while this installed prebuilt Engine DLL subtracted 8 before dispatch. No ABI workaround or pointer adjustment ships.

## Reproduction

Build MotorcycleSimulatorEditor Win64 Development against the installed UE 5.9. Use the guarded private Session and Run scripts with a fresh copy of Paired.args under a unique test name. Run from the delivery root after building. Leave the two launchers closed during measurement.

The powered ExpansionPace test in [ExpansionRide.inl](../Source/MotorcycleSimulator/ExpansionRide.inl) waits at least 180 parked frames per segment. The development-only combination `-CountyTest -FlintPace -FlintPaceAB` switches between a disabled pre-wait and the production timer in the same binary, in ABBA order. The player shortcut never passes the A/B flag. [MapCDrive.inl](../Source/MotorcycleSimulator/MapCDrive.inl) adds timer activity, wait durations, focus, engine delta and deadline overshoot to the existing metrics CSV. UE idle time excludes the pre-wait. Compare elapsed wall time and actual engine ticks, not idle counters alone.

Use Analyze.py with the test name and --final, then Charts.py with the test name. The private delivery includes the resulting measurements and viewer. No monitor scanout measurement or image capture is part of this timing run.

## Observed results

Ten noon passes at native 1080p Ultra, TAA, VSync, 60 FPS ceiling and both live mirrors. The passes covered Saddle Gap, Mill Creek, Highway 155, Old Market and North Pasture. Across all passes, stock averaged 48.05 FPS with a 29.95 ms 95th percentile interval. The timer averaged 59.43 FPS with an 18.32 ms 95th percentile. All 1,900 stock ticks over 25 ms included a wait more than 5 ms late. Six such long ticks remained with the timer, none with a wait that late.

Focus changed during testing. Restricting comparison to 5 m sections with identical focus in both runs gave 46.52 to 59.86 FPS when unfocused on four roads. The only paired focused sections were on Saddle Gap and gave 57.71 to 56.96 FPS, with no late waits over 5 ms in either mode. The timer addresses missed wake-ups. It cannot recover every 16.67 ms budget. The test passed 39,733 checks across both modes. All 29,537 requested simulation steps ran. The timer passes maintained 29.98 Hz mirror updates overall.
