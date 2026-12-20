# Flint County rider experience review

20 December 2026 · Local Win64 Development playtest · Manual MT-07

## Try the difference

The two project-root shortcuts **Flint County — New Rider Experience** and **Flint County — Original Rider Experience** run the same packaged game and personal profile. Close one before opening the other. Leave the motorcycle preset, lighting, helmet and graphics settings unchanged between rides. The original shortcut adds `-OriginalRiderExperience` to select the previous helmet and vibration paths. The standard shortcut uses the revised response.

1. Start from the title with A. Tap Back for the map. With no destination selected, press LB once, check **Flint River Motor Works** and confirm **Ride from here**. Hold Back and tap X for ignition. With the default gamepad bindings, hold LB for clutch, tap B for first, add a little RT and ease out the clutch.
2. Try walking pace by the bays, then weave on the pad. Check whether reversing the lean feels connected and whether the horizon settles cleanly.
3. On the marked straight, compare holding about 30 mph with accelerating through 30 in second. Close the throttle, then compare progressive and harder stops on separate runs. Use the same paint marks. Pay attention to the shift interruption and whether the dash comes forward too abruptly under braking.
4. Exit past Paddles & Bait and take Mill Bridge Road toward Old Mill. Compare settled cruise on the longer County road, then try the climb through Cedar Hollow. Check whether wind pressure feels different from a hard pull and whether you can still judge corner entry. The 100 mph comparison is in the video. The yard is short.

## What changed

The original seat, bank and wheel-lift camera largely settled into the same pose at different constant speeds. The revised view follows those same anchors and adds the rider's inertia. Acceleration moves the head back against the rider's bracing. Deceleration, a gear change or closing the throttle unloads it. Seat acceleration, residual lateral force and roll and pitch rates drive brief independent motion. A grade correction separates vertical road travel from a suspension impulse. Six critically damped responses run on the existing 120 Hz simulation clock. This path only reads the physical state.

Steady wind pressure rises with speed squared above 8 m/s. It adds setback, a small tuck and irregular motion tied to distance travelled. A separate gradual field-of-view change preserves a clear center. I left motion blur and the renderer alone to protect signs, road edges and cockpit detail. There is no added camera movement at idle. A pause holds the eye and discards momentum. Recovery, travel and input loss clear stale state. Manual look, rear look, exterior cameras and the existing crash camera keep their own controls.

Controller feedback now separates the heavy and fine motors. Drive, rear braking, grass and larger hits favor the heavy motor. Revs under load, front braking, gravel and shifts favor the fine motor. Traction loss pulses and short envelopes separate impacts and touchdown from engine feedback. The existing Vibration preference sets the overall level.

[Rider motion](RIDER_MOTION.md) lists the internal gains and units, spring frequencies, motion limits, 3.2° lens cap, airflow range and event durations. These are presentation estimates. The simulation does not use them to change grip, torque, braking or steering. The approved audio and user interface are unchanged.

## Measured effects

Default helmet, 60 Hz control samples. Measurements are additions to the original view. The original has zero added offsets.

| Situation | Observed revised response |
| --- | --- |
| Running idle and walking turn | Zero idle displacement. Less than 1.1 mm lateral motion in the slow turn. |
| 30 mph held | 0.21 cm back and 0.001° pitch at 30.00 mph |
| Accelerating through 30 mph | 3.76 cm back and 0.78° pitch at 29.97 mph and 5.59 m/s² |
| 20 / 50 / 80 / 100 mph cruise | Added horizontal field of view of 0.005° / 0.866° / 2.346° / 3.060°. The sixth-gear 100 mph run covered about 224 m in five seconds on Mill Bridge Road. |
| Roll-off after power | From 3.26 cm back to 0.73 cm forward |
| Progressive / emergency braking | 1.67 / 3.51 cm peak forward travel. Emergency stop peaked at 1.02° of nod. |
| Left-right weave | Peak 0.87 cm lateral offset and 0.31° additional roll |
| Lift and return | 13.4 cm front gap, contact regained. Peak added eye displacement 6.03 cm. |

Each of 18 scripted exercises ran in both modes at 30, 60 and 120 Hz. They seed speed and gear, then run the County simulation. At each matching cadence the logged position, speed, gear, RPM, acceleration, lean, wheel contact, gap, surface and crash fields agreed in **15,750 pairs** at recorded precision. A separate packaged 60 Hz comparison agreed in **4,500 pairs**. Editor and packaged revised traces differed slightly, up to 0.0001 mph and 0.1 rpm. These are fixed simulation cadences, independent of delivered FPS.

Timing of sampled controls matters. Comparing 30 and 120 Hz at common endpoints, the maximum speed difference reached 0.72 mph. Fore-aft and nod differences reached 0.754 cm and 0.191°. The existing crash camera has its own field-of-view transition. Its change is excluded from the riding lens cap. The runs checked constant-grade input, idle, walking, five cruise speeds, second through fourth, overrun, both braking ramps, bank, weave, road undulation, gravel, grass, lift, crash, recovery, manual and rear look, input inhibition and loss, pause, resume and travel.

## Performance

Win64 Development Editor, DX12, 1920 × 1080, offscreen County profile. Each row excludes a one-minute warmup and uses three two-minute passes. The original baseline was taken before editing at `3fcef6a`.

| Configuration | FPS by pass | 95th percentile frame time in ms | Worst frame in ms |
| --- | --- | --- | ---: |
| Original Showcase | 71.80 / 72.02 / 73.54 | 19.033 / 19.104 / 18.559 | 44.921 |
| Revised Showcase | 73.24 / 73.30 / 73.25 | 18.727 / 18.718 / 18.685 | 33.917 |
| Revised High | 87.17 / 87.02 / 87.11 | 12.977 / 12.989 / 12.979 | 33.621 |

Both revised profiles met the 60 FPS and 20 ms p95 targets on this PC. The original Showcase catch-up counter increased once during measured passes. Both revised counters stayed at three after warmup. The small difference in average FPS is within the variation of these runs. Individual frames still exceeded 16.7 ms. These results cannot predict performance on other PCs.

## Local evidence and remaining review

Open `Saved/RiderExperienceReview/` in the project. The HUD-hidden 30 fps videos are silent and 27 seconds long. `Comparison.mp4` pairs the original on the left with the revision on the right. `Original.mp4` and `New.mp4` retain 1080p. The clips cut between separate scenarios.

| Time in seconds | Scene |
| ---: | --- |
| 0.00 | Motor Works pull and upshifts |
| 7.67 | 100 mph County cruise |
| 12.33 | Weave |
| 16.00 | Emergency stop |
| 19.67 | Lift and touchdown |
| 22.33 | Uneven road |

See `Paired.jpg`, `LiftReview.jpg` and `PackageRender.jpg`. Source PNGs are in `OriginalFilm-20261220-004353-836` and `NewFilm-20261220-003836-168` under `30/Saved/Screenshots/WindowsEditor/`. Each set has 810 sequence frames and 12 additional views. The A/B trace summaries are `FinalStats.txt` and `FinalPackageStats.txt`.

I inspected matched rendered frames and had them independently reviewed. No helmet clipping, conspicuous new ghosting or gross cockpit distortion was apparent in the inspected views. A faint mirror-stalk trail was visible in both braking captures. Fine dash markings soften slightly at high speed. Speed and gear stayed legible. The footage and synthetic motor tests cannot determine comfort, vibration strength in hand, hardware disconnect timing or how convincing the effect feels. Please judge those in the morning ride.

## Crash investigation

The [independent crash review](CRASH_PHYSICS_REVIEW.md) covers 14 cases and 8,576 samples. It reproduces a water stop with the displayed tread position calculated 5.42 cm above the water, identifies loss of spin on steep slides, and shows how a symmetric hard landing can shed energy with little rotation. The recommended first steps are to keep the water pose synchronized and track momentum at the transition from wheels to body contacts. Crash behavior and sound remain intact for this comparison.
