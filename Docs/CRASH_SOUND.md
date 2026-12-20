# Flint County crash sound

This is a presentation model for contact, independent of the engine voice, rider haptics and vehicle dynamics. It follows the live solver. It has no recorded impact reference or measured acoustic calibration.

## Contact and timing

- The fixed step forwards contact evidence to `FCrashSound` before the older `LastImpact()` feedback policy. `Evidence` and `PeakMps` cover all forwarded candidates, including weak contacts. The body retains the detailed physical event ring. An ordinary uncommitted landing does not trigger a crash voice.
- Each step retains the strongest solid onset and a separate water entry. A continuous rideable barrier scrape gets one attack per run, separated by a break longer than 100 ms. Suppress solid aftershocks within 75 ms only if weaker or equal and below 0.36 normalized strength. A harder collision can follow immediately. Multiple contacts inside the same step blend into one solid attack.
- The last 16 accepted onsets travel with each mix snapshot. This covers eight catch-up steps with both solid and water events. The audio thread consumes new serials once, including when the triple buffer skips a publication. It drops events over 125 ms old and schedules up to 67 ms of relative delay to retain timing within a long frame. Ten simultaneous voices provide overlap. If full, a stronger attack can replace the weakest remaining voice.
- World mute and menu entry consume pending events. The normal world fade applies. Recovery and travel change generation and discard the old transients. The pause audition has an independent renderer, timeline and event history.

## Sound design and controls

For closing speed `v` in m/s, severity starts at `sqrt(v / (8 + v))`. It keeps increasing above 12 m/s. Normal impulse adjusts this gain from 0.66 to 1, with a further factor of 0.68 for tire strikes. Slip controls the sharp attack. Continuous drag follows loaded contact slip, with a smooth onset from 0.15 to 5 m/s, increasing toward 24 m/s. Material shares crossfade the beds. They fade as contact or motion ends and on submersion. Riverbed contacts contribute evidence without an impact sound. These provisional controls live in `CrashSound.h` and `FlintEnvironmentDSP.h`.

| Pause audio channel | Response |
| --- | --- |
| Impacts and scrapes | Damped pavement impact and continuous grit. Barrier contact adds a short metallic attack and brighter rubbing. |
| Grass | Muffled impact and irregular soft brush |
| Gravel | Blunt impact, loose grains and chatter |
| Water | One scaled wash with a longer tail on substantial entry |

Loaded sliding follows an envelope with 35 ms attack and 80 ms release at the physics rate, before audio-rate smoothing. This prevents a momentary shift of load from a scraping panel to a rolling tire from audibly gating the grind. Losing support removes the drag target immediately. It decays internally over 22 ms so a subsequent landing does not inherit a sustained slide.

The contact mix is centered in stereo. It does not simulate directional propagation or individual acoustic materials for every obstacle. Entry location is a visual and simulation cue. The water sound follows the entry event. Rider Experience wind, the local engine bank and all personal gains remain separate.

## Verification

`FCrashSound::Verify()` exercises the live stereo renderer at 48 kHz with deterministic synthetic inputs. It checks the light and heavy pair, a separate strike over a continuing slide, sustained drag and decay, strongest candidate selection, channel isolation, muted history, reset, and repeated glances. This does not test an audio device.

Run `Tools/CaptureFlintSound.ps1 -Pass Slide` for a sound-enabled game main-submix capture. Supply `-Windows <package folder>` to run a Development package. The pass starts with a 22 m/s pavement fall using the live solver. Listen through the stop for a continuous abrasive tail without repeating metal ticks. The subsequent isolated pair uses **injected** contact evidence, a 0.45 m/s glance followed by a 16 m/s barrier hit 50 ms later in a single publication. The tap checks for two audible events, a second peak over twice the first and onset separation of 47–59 ms. Recovery must leave no residual audio. Captures belong under ignored `Saved/AudioReview`. See the [development log](DEVELOPMENT_LOG.md) for actual runs and limitations.
