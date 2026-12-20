# Flint County sound · Sprint 23 follow-up

The Wind channel now uses [Rider Experience 2.0](RIDER_EXPERIENCE_2.md). Its mixer key, range and saved level remain unchanged. The Previous comparison selects the v0.4 wind model. The procedural airflow needs no local media.

## Listen on the personal ride

Use the [local setup and shortcut](WINDOWS_DEMO.md#personal-ride-with-recorded-sound). Wait for the title to finish loading. Listen for the stereo entrance of Ambient 1. Enter the ride and wait before starting the engine. A quiet forest and the water at Canoe Landing should sound different. Accelerate, open the full map, change destination, cancel and return. Compare the quick reversal with a longer visit through Pause → Controls → Pause. Travel to the river and kill the engine. Listen for road texture during an engine-off roll across the verge.

Under **Pause → Audio**, Master scales Engine, Menu sounds, Music and Environment once each. Factory levels are 100%, 100%, 60%, 30% and 60% respectively. Adjust each in 5% increments. V2 launchers retain the separate Original/Custom selector and six controls under Engine mix. The V2 reset affects only that mix. A gamepad reset preserves all sound levels. The version 1 player profile still reads the existing environment field. New profiles and profiles without a music field start at 30%. Saved settings, including mute, take precedence. Scene multipliers apply after this setting. Keep the personal profile, controller calibration and AudioV2.json independent.

## Adjusting individual sounds

Open **Pause → Audio → Environment mix** with either engine voice. Left and right on the D-pad or keyboard change a level in 5% steps from 0% to 200%. A level of 100% keeps the tuned sound unchanged. Master and Environment still scale the result once each. Wind, tire noise on pavement, tire slip on pavement, grass, gravel, birds, water, foliage and hard impacts/scrapes have separate levels. Grass includes its own tire brush, body slide and soft landings.

Press **A** or **Enter**, or click **Preview**, to listen to one channel. Adjust as it plays. The paused bike stays still. This is a representative sound from the same renderer, independent of the current location and speed. Bird calls repeat sooner during preview, grass alternates rolling and sliding, and water uses the same local recording or fallback as the ride. The score fades down and slider ticks stay quiet. Press again, change rows or leave to stop. A zero Master or Environment setting silences previews too.

Levels save with the player profile. Each missing channel in an older profile starts at 100%. **Restore default mix** on this page resets only these nine levels after confirmation. It leaves the group volumes, engine mix and controls alone.

For a listening check, solo each channel and try 0%, 100% and 200%. Compare the same pass on pavement with only rolling or only slip muted. Try grass, a hard scrape and the river. Check that Back restores the music, Start resumes directly without a music burst, and focus loss or controller removal stops the audition. Reopen the game and verify the saved levels. Test reset and cancellation using an isolated profile.

## Scene and signal ownership

[PlayerExperience](../Source/MotorcycleSimulator/PlayerExperience.cpp) owns the screen. Its WorldAudible predicate holds the road closed through a pending travel commit. Returning to the title or tearing down releases the previous ride. The HUD inset and engineering panels do not request music. The simulation clock, kill and input release gates are still authoritative.

| Transition | World | One continuous score |
| --- | --- | --- |
| Ready title | Silent | Rise to full scene level in 2.4 s |
| Ride to Pause | 620 Hz by 320 ms, silent by 850 ms | 80% in 950 ms |
| Ride to full map | Same release | 68% in 1.25 s |
| Pause submenus | Remains closed | Pause music continues except during environment previews |
| Environment preview | Keep the ride closed and solo a separate renderer with a 12 ms gate | Fade to silence in 140 ms. Return in 250 ms on stop, stay quiet for direct resume. |
| Resume | Reopen filter in 420 ms, dry by 650 ms | Fade out over 750 ms, hold cursor until needed |

- [EngineVoice](../Source/MotorcycleSimulator/EngineVoice.cpp) retains the last continuous feed for an interactive hold. The actual shaft phase can still stop the engine. No extra motorcycle steps or invented coast. Hard pause remains a separate silence path. The audio-clock [world fade](../Source/MotorcycleSimulator/FlintWorldFade.h) follows the full dry blend including local and synthetic layers. The same envelope runs separately on each environment channel. Reversals start from current gain and cutoff. Dry bypass returns the input directly.
- [FlintMenuWave](../Source/MotorcycleSimulator/FlintMenuWave.cpp) asynchronously checks the optional local stereo PCM16 score at 48 kHz, 9,216,000 frames. One generator interpolates that immutable loop, with a 1.8 playback trim before scene and player levels. No score means quiet menus with functioning cues and transitions.
- [FlintEnvironment](../Source/MotorcycleSimulator/FlintEnvironment.cpp) publishes compact frames from the game thread to a [stereo generator](../Source/MotorcycleSimulator/FlintEnvironmentDSP.h). The river channel, reservoir, altitude, named locations and forest cover drive blend weights. The private 18.30 s water edit uses filtered, crossfaded excerpts of the river take. Wind-battered and engine-contaminated material was excluded. No water file selects synthesized water. Other layers use generated foliage, irregular calls, speed-dependent air, contact textures, slip, hits and body drag. There is no constant wind recording.
- Front and rear road layers follow supported loads, surface, rolling speed and slip. Free body motion suppresses stale wheel reports. Air and rolling noise use extra high-frequency attenuation. Asphalt slip uses a quiet rubber resonance. Loose surfaces use a softer brush. Supported sliding and wall scrapes scale with speed. The share of grounded crash probes on grass crossfades body drag toward a soft texture. Grass impacts use a damped thump. New impact serials drive a bounded transient with severity and variation. Recovery and travel discard old transients. This sound design represents the current model, without measured acoustic calibration or directional sound propagation.
- The environment sum has a soft knee above 0.8 peak. Both sides receive the same trim to preserve the stereo image. Signals below the knee and the separate engine, score and cue paths bypass that protection. Check the complete output for clipping as well.
- [FlintCueWave](../Source/MotorcycleSimulator/FlintCueWave.cpp) pre-bakes 12 mono gestures. A 32-entry bounded queue feeds six voices. Light events have a 50 ms spacing and may use up to four slots. Matching attacks within 32 ms coalesce. Navigation and atlas code compare actual outcomes, with no ticks for idle pointer motion or continuous pan and zoom. A rejected landing stays in the map. A successful departure keeps the world down until the pawn has reset and reports arrival.
- File reads and setup occur outside rendering. Renderers consume immutable data and atomic commands or snapshots. No loading of demo MP3s, inboxes or review folders at runtime. Only the selected V2 manifest and allowlisted files are eligible for private setup.

## Private listening verification

[CaptureFlintSound.ps1](../Tools/CaptureFlintSound.ps1) creates a fresh ignored profile for each run, uses the remembered bank selection and reads the game's main submix. It captures neither the microphone nor other apps. Supply a verified Windows directory to use the standalone. Without it the tool targets Editor game mode. A capture-only app-volume override keeps the offscreen mixer active. Actual speakers may play audio during this check.

```powershell
.\Tools\CaptureFlintSound.ps1 -Windows $windows -Pass Ride
.\Tools\CaptureFlintSound.ps1 -Windows $windows -Pass Mix
.\Tools\CaptureFlintSound.ps1 -Windows $windows -Pass Slide
.\Tools\CaptureFlintSound.ps1 -Windows $windows -Pass Before
.\Tools\CaptureFlintSound.ps1 -Windows $windows -Pass Max
.\Tools\CaptureFlintSound.ps1 -Windows $windows -Pass Fallback
```

Each private run in Saved/AudioReview contains Review.log and Saved/AudioReview/Main.f32 plus Marks.txt. The tap copies the first two output channels as interleaved float32. The first marker line gives sample rate, followed by frame offsets and actions. These mark game commands, subject to audio buffers. The shoulder segment starts from a seeded engine-off rolling pose. Before recreates the hard menu mute with the same V2 engine and no score, effects or interface layers. Mix drives all nine paused previews at 100%, 200% and mute, checks the frozen ride clock, then checks score recovery and a direct resume. Max drives every group at 100% and every environment channel at 200% while retaining the V2 shaping controls. Fallback uses an empty media profile. Run separately from all other games and builds.

Slide isolates **Impacts and scrapes** and sets up a 22 m/s pavement fall. After the initial pose, the live bike determines contact and motion. Listen from the Pavement fall marker for a damped hit and a continuous abrasive sound that eases with speed. There should be no repetitive ticking, metallic ringing or residual sound at rest. The same hard-contact sound also plays on barriers. Grass still has its own slide and landing sounds.

Keep all captures, listening files, bank identifiers, original recordings, derived clips and music local. The distribution audit is unchanged. See [tests](TEST_PLAN.md) and [measured results](DEVELOPMENT_LOG.md).
