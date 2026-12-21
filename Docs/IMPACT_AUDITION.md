# Sprint 23 · Private impact audition

**Approved for source publication after the rebound correction.** The target is believable physical timing with a little extra dramatic weight. The director's 80/20 description sets the artistic direction. It does not prescribe a gain ratio. The edited sources mix recorded and designed sounds. They have no acoustic calibration.

## Local launch and rollback

Use **LocalBuilds/Shortcuts/Flint County - Impact Audition.lnk** for this mix and **Flint County.lnk** for the approved ride. Each shortcut starts the package executable directly in fullscreen. Changes made in either profile stay there.

To rebuild, run `Tools/PackageDemo.ps1 -Verify` first. From a checkout with the approved personal ride installed, run the following with a **new** package and the assignment's extracted Private directory under ignored Saved.

```powershell
Tools/SetupImpactAudition.ps1 -Windows $NewWindows -Bank $Private
```

The script checks the original shortcut and active engine session. It copies and verifies the active recordings, environment, music, player preferences and presets into a fresh ignored LocalBuilds/ImpactAudition profile. It writes only the audition link. The executable requires `-ImpactAudition` and reads that profile's Saved/ImpactAudio once. Omit the flag for the old renderer. No automatic search, embedded media or second bank. Never distribute the private profile, recordings, reference archive, review captures or derived media.

## How to judge it

1. Compare the same Overlook approach at equal playback volume. Listen for a sustained steel rub, a stronger post catch, a gap in loaded scrape during flight, ground contact, then diminishing motion. The camera handoff should keep the engine, wind and location continuous. The engine can stop before the body does.
2. Compare a gentle wheel tap with a severe catch, a stationary fall and a recoverable graze. Small loads should remain small. Try identifying steel, timber and turf by sound alone before opening the key.
3. Compare an ordinary roll, an asphalt brake lock and recovery, and an unloaded or dirt exit. The chirp should break through briefly only during actual slip. Verify pause, map and recovery leave no old impact queued.

## Implementation

- **Source and lifetime** · FlintEnvironment.cpp validates each canonical 48 kHz mono PCM16 WAV (44-byte header, 0.1–1 s, non-silent) on the existing load worker. The environment feed owns immutable float buffers. The callback reads bounded cursors with linear interpolation and a rate adjustment for the device. The 12 strike voices each have at most two extra cursors. Render diagnostics go through the bounded audit queue. The game thread drains it.
- **Contacts** · Keep the [120 Hz grouping, load history and onset scheduling](CRASH_SOUND.md). FlintImpactBank.h adds at most one bike layer at a given contact time, plus eligible surface detail. The fork and severe front wheel use ForkLoad. The frame and load through the rear use Chassis. SteelLoad, Trunk and Soil follow the actual material. Mirror, brush and water keep their existing response. A small settling frame tap can use one shortened tail after a major hit, once per generation. No sleep or velocity trigger.
- **Weight** · Wheel transfer multiplies three smooth ramps over 330–1,340 N·s of impulse, 680–6,500 J of loss and 2–9 m/s closing. Below any of those ranges the wheel keeps its cushioning. On other structural parts the onset ramps over 52–320 N·s and 20–420 J. Energy and closing speed control decay. The cue seed varies pitch independently of the engine. Each available sample attenuates its own synthesized attack. Missing files leave the corresponding synthesis. Live gains do not include the offline comparison trims. The [rebound rule](CRASH_SOUND.md) acts on the attack strength before playback. Skip recorded attacks below 0.04 after attenuation, except for an eligible settling tail. A full-energy catch remains audible even immediately after a weak bounce.
- **Rubber** · FlintChirp.h examines each loaded pavement patch above 120 N and 2 m/s. Require lock, matching raw and relaxed longitudinal slip above 0.22 with more than 0.9 m/s tread mismatch, or over 0.125 rad lateral slip at high utilization. Use the stronger qualifying end. After 8 ms of confirmed signal, play a single varied fragment. Fade within 18 ms of losing the patch or grip and require 90 ms below 65% of threshold to rearm. There is no continuous new noise source. The inputs follow published ride snapshots, so very short slip between frames can be missed.
- **Routing** · The body stays on Impacts on every surface. Earth detail follows Grass and the chirp follows Slip. World volume, menu fades, reset generations, normal rolling, loaded drag, engine cutoff and independent pause previews retain their original owners.

## Reproduction on a Development package

Use one game process at a time. Keep the old package for A. Pass `-Windows $OldWindows` for the baseline and `-Windows $NewWindows` otherwise.

- Run `Tools/VerifyCrashFrames.ps1 -Weight -Pass Sound -Mix Reference -Settle` on A. Use `-ListenRoute` in place of `-Settle` on the new executable with `-Mix Body` for B and `-Mix All` for C. Add `-Bank $Private` for the private mixes. The old executable only needs its existing Weight and Settle modes. For Film use `-Weight -ListenRoute -Pass Film`. Never use silent Film as playback evidence.
- ListenRoute adds a real brake skid and release on the test lane. WheelPair is a separate diagnostic with two **injected audio loads** during a straight roll. The 68 N·s and 6,361 N·s examples exercise the same renderer without applying forces. Compare the regular nine Weight scenes independently without ListenRoute. Run `Tools/CompareCrashRuns.py --weight` with their review directories.
- Run `Tools/CaptureFlintSound.ps1 -Pass Slide -Impact All -Bank $Private`. Repeat with MissingSteel and Missing. The last five marked controls are equal frame hits on steel, wood and soil, then the same two wheel loads. Compare the first three controls blind at fixed gain. Also run Mix and Max. Use VerifyRider with and without -Crash and compare clean traces with --rides.
- The packaged Review.log reports each decoded frame count and fallback. Match CrashMixAudit reset and serial with ImpactLayer reset and id. Codes 10–15 mark playback starts in Chassis, ForkLoad, SteelLoad, Trunk, Soil and RubberChirp order. Codes 20–25 meter each layer after its channel and environment gain, before the output filter. Code 30 counts soft-trim frames. Inspect the independent 48 kHz stereo Main.f32 and Marks.txt for the final result. Use a copied personal profile with the 150% wind fixture. No per-take normalization.

Keep audio approval with the director. If impacts still feel hollow, prioritize close recordings of a loaded frame, fork and several steel deflections at different energies. Changing pitch cannot supply missing structural resonance or replace distinct takes.
