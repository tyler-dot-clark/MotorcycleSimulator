# Flint County · Crash weight review

Sprint 23, local follow-up to [R03b](CRASH_R03B.md). Baseline a18a852. This is a provisional game model. Impact loads below are simulated, with no independent physical or acoustic calibration.

## One-minute in-sim route

From Valley Store take Winchester Pike east toward East Fork. At ~0.13 mi listen to the grass verge, then rejoin the road. At ~0.7 mi compare the red bridge's concrete rail with a solid impact. Keep listening after the ignition cuts. Look around with the right stick, cycle X or V, recover Y or R. Release controls and deliberately restart with Back held then X, or I. For steel and woods, travel to Fire Tower and descend Overlook Road toward High Bluff. The first replay starts about 1.3 mi down that road.

## Investigating the rail kick

Reviewed all three December 20 captures. The actual rider controls and exact contact telemetry were unavailable. The developer fixtures approximate the helmet approach, lean, speed and road position using the video, minimap and transfer log. We screened 84 nearby release states per approach. Replays use the actual generated County. They are recreations. A dash speed is not a contact speed.

| Case | First contact | Main load and subsequent motion |
| --- | --- | --- |
| 190511 · Overlook Road | Frame against steel at tick 11, 5.30 m/s normal and 34.9 m/s slip | At tick 63 the front tire catches a post at 24.16 m/s normal. 6,361 N·s and −68.85 kJ. Rear wheel on pavement at 122, ignition off at 155, wheel on wood at 197 and body on soil at 200. |
| 190604 · downhill | At tick 74 the left-exit bank recreation intersects a trunk | The old rigid mirror took 3,594 N·s and lost 92.7 kJ. Now trim yields. The frame reaches that trunk at tick 75, 35.40 m/s normal. After flight the front lands on gravel at 277, cutoff at 325, rear on soil at 358. This trajectory differs from the recording. |
| 190647 · Bluff Road | Frame against steel at tick 12, 3.77 m/s normal and 41.7 m/s slip | At tick 22 the front tire catches the post at 28.46 m/s normal. 6,617 N·s and −87.89 kJ. Cut at 99, brush, soil, frame on wood at 176. |

The fixed camera and lead sweep identify the exposed lower corner of posts 4562 and 1054 on these seeds. Both hits occur at normalized instance position (−.5, −.5, −.24) and have local normals approximately (−.79, −.61, 0) and (−.70, −.72, 0). Their impulses change world velocity by approximately (+23.5, +5.0, +4.7) and (+21.9, +11.9, +7.6) m/s. A 1 mm separation follows each. No additional launch, segment-joint fix or speed-dependent flip. The sharp box corners and rigid posts are simplifications. The footage alone cannot establish that the real playtest followed this exact contact sequence.

## Scope and checks

Run one command at a time from the project root, with the Editor closed. Use the engine's bundled Python. Replace angle-bracket arguments with the review folders printed by the tools.

```powershell
Tools/VerifyRider.ps1 -Crash
Tools/VerifyRider.ps1
Tools/VerifyCrashFrames.ps1 -Weight -Rate 60
Tools/VerifyCrashFrames.ps1 -Weight -Settle
Tools/VerifyCrashFrames.ps1 -Weight -Pass Film
Tools/VerifyCrashFrames.ps1 -Weight -Pass Sound
Tools/VerifyCrashFrames.ps1 -Weight -Pass Sound -RigidTrim
Tools/CaptureFlintSound.ps1 -Pass Slide
```

Repeat the cadence pass at 30 and 120, and all three rates without Weight for the previous 13 scenes. Also run Mix and Max. Append `-Windows <archive/Windows>` for the packaged path. Use `Tools/CompareCrashRuns.py --weight <w30> <w60> <w120>`, `--frames <r30> <r60> <r120>` and `--rides <old> <new>`. RigidTrim only applies to developer crash replay. It permits a new audio pass on the original rigid trajectory, so exclude it from the integrated comparison. Settle extends the three primary cases to 30 seconds at 30 Hz without the camera duplicates. Inspect its sleep, velocity, contact and cue histories separately from the nine-shot comparison.

Within each Weight directory, CrashFrames.csv has 120 Hz state. Join Loads, Cues and Budget by case and tick. Load vectors v/a and w/o are linear and angular velocities before/after. The support manifold shares pre/post states. i/f are normalized local box position and local normal for instanced obstacles. Part indices follow FCrashBody::EPart, material indices follow FlintContact::ESurface. Work is signed (J), impulse is N·s and repair is in metres. Budget lists cumulative work, centre height, support and drag targets. The generation distinguishes separate rides. Zero-based media frame is 15 + floor((tick − 1) / 4). Use each shot's audio sample mark plus 24,000 samples of pre-roll and 400 per completed tick. Allow for asynchronous game/audio scheduling. The main submix and isolated onset audit have different clocks.

### Interpreting the results

The original recordings describe the desired comparison. Both A and B in the private edit are local, seeded game runs. They reuse the exact same images from the rigid baseline. B plays the revised renderer on those loads. Full-mix A and B taps are 48 kHz stereo with 150% wind in disposable profiles and identical gain, without clip normalization. Only the 12 ms edit boundaries fade. Times in the film are minutes and seconds.

| A | B | What to listen for |
| --- | --- | --- |
| 0:00 | 0:05 | Overlook. Modest initial contact, drag and stronger post catch, then tree and soil. |
| 0:10 | 0:17 | Upper bank. Silence between impacts apart from the live environment and engine. |
| 0:24 | 0:29 | Bluff. Rail, vegetation, trunk and settling. The original follow view still fills with leaves in both versions here. |
| 0:34 | | Integrated tip, shallow graze, then trunk and steel at equal release speed. |
| 0:46 | | Overlook from roadside then follow, Bluff from roadside then follow, and the revised bank descent at 1:04. |

The old cue stream delivered 96/96 accepted onsets. The main problem was how much information it conveyed. It collapsed blockers to one material, failed to retain the first loaded rail rub through handoff and put the entire grass impact under Grass. With the new mix and rigid motion, 148/148 reached the renderer. The initial rough-cut brush attack repeated every 100 ms, so it now rises progressively and varies smoothly in duration and spacing. At the Overlook post catch the first 50 ms main mix peak went from .106 to .166, at Bluff from .116 to .166. At the shallow bridge graze it went from .053 to .047. These are overlapping mix windows, not isolated loudness estimates.

In the integrated Editor run 163/163 accepted cues were rendered, 120 at or after engine cut. At 150% wind the stereo peak was .307837 with zero clipped samples. On the bank, no recorded contact occurs between ticks 75 and 277. No scrape target was active in flight. Once tails decayed, no body block exceeded .00001 peak between 1.10 and 2.33 s on the audio observer clock. The next contact is at 2.31 s on the physics clock. Asynchronous timing is approximate. Offline block-peak correlation estimated mixer onset offsets of −28 to +12 ms relative to tick ends, median −3 ms. The full soundtrack is never gated by ignition cutoff. Existing wind, birds, music, engine bank and switch behavior remain separate.

- The 120 Hz owner, configured mass, gravity, steering, rider response, wheel inertias, road friction and ignition model remain unchanged. After transfer, limit cumulative normal impulse per contact solve to 30 N·s per mirror and 260 N·s per side of the bar. These are provisional separation scales to distinguish light taps from major catches. Two simultaneous grip probes on one side share the budget. Reaching the bound removes that path from subsequent sweeps and ground support, including its mirror for a yielded bar. Skip separation repair for the yielded constraint and continue the remaining motion. Reset restores all probes. Visible trim stays intact. This is neither a fracture model nor a simulation of a separated rider.
- Warm-up comparisons exposed the mirror anomaly and then a 5,315 N·s grip load with mirrors alone yielding. The final bank case continues through 30 N·s mirror and 260 N·s bar loads to a 9,221 N·s frame load on the same tree. These limits do not cap frame, fork or wheel loads.
- The direct tests include 16 m/s releases on actual wood and steel, an unpowered fall at rest, and a 14 m/s shallow bridge graze. A different camera replays both rail approaches. Clock and samples come from the simulation. A render cadence is not a measured frame rate.
- Check energy from the first dynamic sample. Include translational, rotational and wheel energy, signed contact work, damping, drag and buoyancy. Compare both integrated gravity work and measured height with split repair accounted separately. Across the nine local 60 Hz shots the maximum range of the kinetic-work residual was 2.0 J. Including elevation gave 462.2 J of range on the downhill shot with 286.6 kJ initial kinetic energy. Finite gravity steps, frozen hubs and orientation integration are approximations. Position correction is measurable and particularly important at low speeds. No exhausted sweep steps in these shots.
- [Sound and routing](CRASH_SOUND.md) follow physical contacts. Instance metadata is separate from geometry. Vegetation uses an approximate world grid of rendered shrub and crown envelopes sampled around the bike, independent of trunk collision. Airborne foliage can rustle. Foliage never supplies rigid resistance. Only identified tree cores emit bark. One collision-free, non-shadowing mesh recycles twelve world-space patches with up to 44 quads each. Recovery clears the pool. Dry orbit adds up to 1.26 m distance and 1.25 m of damped world travel, with swept clearance and alternatives under canopy. Thick foliage, close stalls against obstacles and abrupt clearance changes can still obscure a view.
