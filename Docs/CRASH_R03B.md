# Sprint 23 · Flint County crash review

Local playtest on the same manual County ride as Rider Experience 2.0. Recover with **Y / R** when ready. After a committed crash, release the controls and start with **Back + X / I**. The bike cannot restart itself. Holding **Back + B / K** remains the independent stop command. The simulation has no calibrated accident, injury or Yamaha sensor model.

## Five minutes in the simulator

1. **First minute.** Open the atlas with Back or M. Travel to Valley Store, start the motorcycle, then take Winchester Pike east towards East Fork.
2. **Second minute.** About 0.13 mi beyond the trading post, try the left grass verge at 18–20 mph. Make small corrections, then rejoin. Take a second pass with sustained left input to provoke a fall.
3. **Third minute.** Listen for the engine to run down as the bike tips. Change view with X or V and orbit with the right stick or arrows. Try recovery during motion, then again after a complete stop. Check that held throttle cannot launch the bike.
4. **Fourth minute.** At the red truss bridge, compare a shallow brush with a direct rail hit. Try killing the engine manually while the chassis is still upright. If the bike tips over before you do, the delayed switch may already have fired.
5. **Fifth minute.** Use the south bank beside the east bridge approach for a river entry. The fixed witness replay begins at county (50, 60) m heading west. Listen for the splash and engine cut, cycle the camera, then recover or travel to Motor Works. The engine needs another deliberate start.

## What changed

The [body solver](CRASH_BODY.md), [crash ignition](CRASH_ENGINE.md) and [contact sound](CRASH_SOUND.md) share the 120 Hz ride clock. Only the committed path disconnects drive. Manual ignition cut, sustained turnover and a flooded intake have distinct causes. The switch uses a 67.5° trip angle, 61° release, 40 ms filtering and 0.5 s continuous dwell. A 20–140 mm intake depth ramp accumulates a 0.24 s full-depth dose. Neither a wet tire nor a passing bank angle alone is enough. There is no speed-only damage kill.

The camera follows the visible waterline during sinking. The world-space spray uses a bounded reusable mesh, deterministic jets and droplets, and a short broken foam wake. The river surface remains opaque. The bike can disappear below the surface while the simulation continues. Orbit collision uses the existing physical blockers. Nonblocking foliage and scenery can cross an exterior view.

## Private film index

The first five scenes match between the 21 s reference and 47 s revised films. The remaining scenes exercise the new ignition rules. The names, RPM and running state are post-production captions from the same 120 Hz trace. The in-game HUD is unchanged. The time below is the start of each shot, including the half-second pre-roll.

| Start | Scene | What the new replay shows |
| --- | --- | --- |
| 0:00 | Shore | The bank gives way. The engine runs through first wet contact and cuts on tick 145. |
| 0:05 | Raised bank | The first ground strike occurs at tick 225. Turnover cuts ignition on tick 294. |
| 0:10 | Rail | The motor falls from 4,751 to 4,147 RPM in the first quarter second after commitment and cuts 170 ticks after the hit. |
| 0:14 | Clean return | No crash strike or shutdown. The ordinary suspension resumes. |
| 0:17 | Under the bridge | One splash. Distress begins on tick 34, ignition cuts on tick 63. |
| 0:21 | Stationary tip | Full throttle is held. The bike loses drive, crosses the filtered threshold at tick 16 and shuts down at 75. |
| 0:24 | Inverted | Turnover fires at tick 60 while airborne. |
| 0:27 | Shallow brush | A short scrape, still rolling at 12.97 m/s. The engine stays on. |
| 0:30 | Wall | While upright after the strike, the bike idles without propulsion. This shot ends before the eventual tip in the longer numerical run. |
| 0:35 | Early recovery | A reset at 0.2 s of motion parks the bike before the delay expires. The held input cannot restart it. |
| 0:38 | Manual kill | Ignition cuts in air at tick 61. Contact comes much later. |
| 0:41 / 0:44 | Gravel / grass | The same speed and initial roll give different slide textures and stopping behavior. |

## Reference and results

Reference 1a1b64d, same conditions as [the earlier investigation](CRASH_PHYSICS_REVIEW.md). These are observed software outcomes. Times are from the start of simulated motion. Grounded distance excludes free flight and includes the small position corrections. Rotation is integrated absolute angular speed, including flight. Rebound is peak positive vertical speed in the first 250 ms after the first impulse, so downhill travel can give zero.

| Case | First hit (s) | Grounded distance, old → new (m) | Rotation (°) | Rebound (m/s) | Rest (s) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Low-side | 0.017 | 21.35 → 22.74 | 110 | 0.41 | 3.57 |
| Hard wall | 2.742 | 0.91 → 1.83 | 205 | 2.17 | 9.03 |
| Hard rail | 0.058 | 5.17 → 8.26 | 181 | 1.28 | 2.67 |
| Pad | 0.017 | 7.92 → 8.88 | 53 | 0.42 | 2.39 |
| Gravel | 0.017 | 10.26 → 11.79 | 146 | 0.37 | 3.05 |
| Turf | 0.017 | new → 10.29 | 124 | 0.38 | 2.76 |
| NJ bank | 0.742 | 78.71 at 12 s → 23.51 | 806 | 0.31 | 10.72 |
| Raised bank | 1.875 | 38.37 → 31.79 | 1,006 | 0 | 8.75 |
| Symmetric drop | 1.275 | 0.31 → 88.36 | 118 | 1.85 | 14.60 |

The symmetric 8 m drop is intentionally extreme. Both spinning wheels can land together and coast upright until the bike tips. Its observation window was extended from 12 to 30 s to record rest. Real structural and suspension damage could dominate this case. Do not interpret its long runout as measured behavior. The shallow return produced no crash voice or shutdown. The glancing rail remained under rider control.

| Water fixture | Old terminal error (mm) | Touch / submerged / ignition off / terminal (ticks) | Water drag (kJ) | Final CG height (m) |
| --- | ---: | ---: | ---: | ---: |
| Below deck | 67.490 | 94 / 113 / 136 / 289 | −14.31 | −9.43 |
| Banked, fast | 180.038 | 28 / 38 / 63 / 289 | −68.89 | −9.73 |
| High closing speed | 219.016 | 15 / 21 / 47 / 165 | −96.02 | −9.43 |
| From shore | 137.644 | 100 / 125 / 145 / 774 | −40.97 | −8.89 |

All four had one splash and continued after contact. Maximum actor position error across the four terminal poses and 60 subsequent steps each was 0.001 mm at CSV precision. Direct checks exercise a glancing wet tire returning to air, a partially supported shore, unsupported submerged motion and a dry bridge.

The isolated loaded snapshot gives zero displayed linear error in both versions. Angular mismatch fell from 2.0204% to below 0.000001% and hub discrepancy from 32.311 mm to below 0.001 mm. The comparison includes 1,507.85 J of rotor energy and 27 J of fixed spring energy. Mirrored strikes generated ±4.365 rad/s yaw versus zero in the center. A grass-frame slope of 0.33 held and 0.53 slipped to 0.867 m/s after one second. Four 72 m/s blocker sweeps hit the expected wheel or bar, including both lean directions. No integration budget was exhausted. Largest position repair was 26 mm at the wall.

## Reproduction and instrumentation

Run one Unreal process at a time in a Development build. All replays use disposable settings. Private recordings and all media stay in ignored directories.

* Run `Tools/VerifyRider.ps1 -Crash`. The logged CSV contains all 14 old cases and turf. The adjacent `.contacts.csv` records point, lever, normal, approach, slip, impulses, work and correction. Part codes follow `FCrashBody::EPart`. The event clock starts at body handoff. The step column is the full scenario clock. Material comes from each probe. The legacy `mu` column is a historical center estimate only.
* Compare kinetic energy in dynamic rows as mass × (linear + angular) + wheelJ. Compare changes against the signed gravity, buoyancy, drag, damping and contact work. The largest residual span was 0.131 J in the numerical review. RepairJ describes changes in gravitational potential and is separate from kinetic work. The legacy total column omits wheels and frozen springs.
* Use `Tools/VerifyCrashFrames.ps1 -Rate 30`, then 60 and 120. These run one advance per game frame with simulation-timed inputs and a 120 Hz recorder. Compare the three reported directories with `Tools/CompareCrashRuns.py --frames <30> <60> <120>`. For ordinary riding run `Tools/VerifyRider.ps1` on both revisions and compare their directories with `--rides <old> <new>`. Only the deliberate Impact case is exempt from equality.
* Use `-Pass Film` for a 720p frame sequence and `-Pass Sound` for a real 48 kHz stereo game submix with the local V2 bank. Both are 30 Hz replays with a half-second slate. Match all post-step fields before muxing, trim padding at submix markers and verify decoded waveforms around first contacts. Use `-End 5` for only the five matched scenes. The private films and build evidence are indexed in the [development log](DEVELOPMENT_LOG.md).
* Run the live test, Slide, Mix and Max separately. The impact-pair check injects two simulated events into one mix publication. The County replays exercise actual collisions. Simulated input cannot validate a physical controller.
