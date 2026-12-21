# Flint County After Dark

Sprint 23 · E06 atmosphere preview and E08 visibility checks

## Take a ride

Open **Start → Display & Graphics → Light & Air**. Use the D-pad to set **Time of day**, then **Day / Night Cycle**. Go back one level with **B**, choose **Apply & Save** with **A** and resume. The keyboard alternative is **F5**, arrows, **Enter** to save and **F5** again to close. Esc discards an unsaved F5 draft. The title always uses Golden Hour.

| Start | Dash | Saved ID |
| --- | --- | --- |
| Sunrise | 6 AM | 2 |
| Day | noon | 0 |
| Golden Hour | 6 PM | 1 |
| Night | 10 PM | 3 |

**Off** holds a fixed look. The two original skies retain their panoramas, sun and exposure. **On** runs one day in 60 active minutes. A new launch, a changed start or a change of cycle state uses the selected hour. The saved start stays independent of the live time. A pre-preview v1 profile defaults to Off. The existing CountyDaylight and GoldenHour command-line overrides force fixed lighting on startup.

For a short tour, start at Golden Hour with the cycle on. Travel to Canoe Landing, turn toward Mill Bridge and watch the river and mirrors. Around 5 minutes in, listen for crickets. At about 7½ minutes, compare low and high with L3 on a wooded curve. Come back to the lit counter at Paddles & Bait. Stop the engine to listen for water and wildlife. Owl opportunities are deliberately infrequent. For a quicker audio check set Night with the cycle off. With the Golden Hour cycle still running, early birds begin before the 30-minute sunrise.

For sunset at Fire Tower, ride there with Golden Hour held, then enable the cycle at the lookout. From 6 PM, the sun crosses an unobstructed horizon about 4 minutes 13 seconds later. Hills and trees may hide it earlier. Twilight ends around 7 minutes 42 seconds. No route or destination changes time.

## Engineering contract

- CountyGraphics owns the active scene, preset IDs and a double-precision elapsed phase in seconds modulo 3,600. CountyClock converts at 150 real seconds per world hour and 2.5 seconds per instrument minute. The pawn advances once with game delta after the menu gate and outside the simulation stepper, skipping pending travel. Neither a reset nor a crash sets phase. Off, title, map and paused panels hold time. A failed file replacement restores the prior phase. No time dilation is involved in a ride.
- CountySky uses one procedural disc opposite the incoming light and an artist-directed periodic orbit. The cloud sample excludes the original bright core. A normalized reflection capture provides a basis for skylight color and strength. Existing lit water uses changing scene lighting and screen space reflections. Moving shadow resolution follows the quality tier. Atmospheric updates are throttled, solar motion is continuous. The fixed day and evening skies use the original lighting. The title borrows fixed evening without changing the saved start.
- BikeVisuals uses a 12-hour minute code. The existing headlamp profiles remain fork-mounted and manually operated. Exposure and beam controls remain independent. Body finishes fade their simulated sky glint to 1.5% independently of mirror cadence. Actual lamp highlights and the instrument lens remain active. Beam visibility and time cues are artistic approximations.
- CountyGraphics retains weak references to the current scene’s unshadowed fixtures and shared luminous surfaces. Apply preset changes immediately. During riding, update their fades at most once per frame when darkness has changed by 0.001 or reached an endpoint. Use local spill at Motor Works, Valley Store, selected porches, Milltown and Paddles & Bait. The atlas grades the background once and preserves neutral road paint. Raw survey images bypass grading.
- The async environment worker checks each prepared RIFF PCM16 clip separately at 48 kHz. Crickets need stereo and 15–30 s, owl phrases mono and 1–6 s. A separate random stream varies nonadjacent cricket sections with linked stereo fades and gentle lulls. The base gain is 0.112 for crickets and 0.16 for owls before habitat, Birds, environment and master levels. Cricket offsets and owl intervals follow audio samples. Opportunities are 60–180 listening seconds apart in suitable darkness, 30% skipped, with a 72% preference for the deep phrase. Perches are screened against roads, water and forest cover. Calls keep world position while the listener moves.
- Use `Flint County.lnk` for the current ride. Optional comparison shortcuts below live in `LocalBuilds/Shortcuts` and do not replace the main launcher.
- Keep the four prepared WAVs in the ignored project Saved/FlintEnvironment/Night folder. After packaging, run `Tools/SetupImpactAudition.ps1 -AfterDark -Windows <package-Windows> -Bank <private-impact-folder>` once for a fresh independent local profile. It copies the personal preferences and active recordings with hash checks and creates a direct fullscreen shortcut. Relaunch that shortcut to reuse the preview preferences. No files are added to the distributable archive.
- For the local follow-up use `Tools/SetupImpactAudition.ps1 -Overnight -Windows <new-Windows>`. It takes the current After Dark shortcut as the source of preferences, engine session, wildlife and impacts. The new profile and Overnight shortcut are separate.

## Verification

Use one Unreal instance at a time. These PowerShell drivers accept `-Windows <package-Windows>` to exercise Development standalone. They use local test profiles.

- `Tools/VerifyAfterDarkSettings.ps1` drives pause and F5, migration, cancellation, unrelated edits, title, map, travel, recovery, two restarts and fixed overrides.
- `Tools/VerifyHeadlights.ps1 -AfterDark` drives matched helmet images, frame sampling and a moving lamp check. Development-only `-AfterDarkHour=18` starts a live cycle for instrumentation. The driver checks 216,000 synthetic clock advances and freezes only the diagnostic pose for matched exposures. Compare the outer guardrail at 44, 68, 92 and 116 m along Rattlesnake Cut. These are station differences, not measured optical ranges.
- At Valley Store inspect `StoreWestLow` and `StoreEastLow` at 10 PM. Both parking lenses should glow and cast a soft pool across the stalls. Compare `StoreEastDayLow` at noon. The straight-on store view misses the two poles.
- `Tools/VerifyHeadlights.ps1 -Soak` parks on Lower Bridge for a continuous 3,600-second loop and records an hourly image and elapsed time. The instrument state must match every frame. The screenshot trails the sample by 0.35 s for temporal settling. The 30 FPS cap limits idle GPU use. Use the separate uncapped captures above for frame-time measurements.
- `Tools/CaptureFlintSound.ps1 -Pass Night` records the real stereo master at Canoe Landing with three scheduled calls, at least 90 uninterrupted seconds of parked wildlife, pause, map, dawn, midday, dusk and an 80 mph sample. `-Pass NightMissing` omits only OwlFarB. Keep all captured media local.
- `Tools/VerifyEveningRoutes.ps1` runs the manual pawn at 60 Hz in batches and converts the simulated elapsed seconds from 6 PM. `Tools/VerifyHeadlights.ps1 -Route` revisits those stations for off / low pairs. The ride uses a scripted launch and conservative target speeds. The rendered comparisons are stationary.
- Use `Tools/VerifyWorks.ps1 -Views -Night` for the yard, `Tools/VerifyAtlas.ps1 -HD -AfterDark` for both map modes and `Tools/VerifyAtlasQuality.ps1 -Audit -HD` for the tile audit.
