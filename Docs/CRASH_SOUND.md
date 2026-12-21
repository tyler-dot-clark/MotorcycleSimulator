# Flint County crash sound

This is a presentation model for contact, independent of the engine voice, rider haptics and vehicle dynamics. It follows the live solver. The base mix is synthesized. The [private audition](IMPACT_AUDITION.md) adds optional recorded layers and a slip-driven chirp. Neither has measured acoustic calibration.

## Contact and timing

- The fixed step forwards contact evidence to `FCrashSound` before the older `LastImpact()` feedback policy. `Evidence` and `PeakMps` cover all forwarded candidates, including weak contacts. The body retains the detailed physical event ring. An ordinary uncommitted landing does not trigger a crash voice.
- Group dry contacts by blocker instance and surface within a 120 Hz tick. Sum signed solver work before estimating loss. Use the most forceful struck part by normal impulse times closing speed. Keep the strongest two distinct solid materials, independent water entry and confirmed brush. Reject strengths below .047. Within 32 ms require a 22% increase on that material. Through 75 ms suppress weak repeats below .31 that do not exceed the last strength. Rideable rubs get a new onset after a gap over 100 ms or a material change.
- The last 32 accepted onsets travel with each mix snapshot. This covers eight catch-up steps with two dry events, water and brush. The audio thread consumes new serials once, including when the triple buffer skips a publication. It drops events over 125 ms old and schedules up to 67 ms of relative delay to retain timing within a long frame. Twelve simultaneous voices provide overlap. If full, a stronger attack can replace the weakest remaining voice.
- World mute and menu entry consume pending events. The normal world fade applies. Recovery and travel change generation and discard the old transients. The pause audition has an independent renderer, timeline and event history.

## Sound design and controls

Use square-root saturation on normal impulse (240 N·s knee), net dissipated work (1,100 J) and closing speed (8 m/s), weighted 44/31/25%. Cap the work term at normal impulse times closing speed to keep sliding energy out of the attack. Scale by struck part and fade tiny impulses between 3 and 32 N·s. Slip controls fracture detail and loaded drag. The dry response combines a short, low, damped thump with a filtered noise burst. No synthetic rim, panel or repeated debris ticks. Brush and water keep their own envelopes. See CrashSound.h, FlintImpactVoice.h and FlintEnvironmentDSP.h.

To keep a sliding bike from sounding like a stream of individual hits, the audio renderer groups positive-impulse dry loads less than 0.85 s apart. The first retains its isolated weight. Within that group, multiply the next attack by 0.025 through 650 J loss and smoothly restore full strength at 3,800 J. Each load extends the group. This is a listening heuristic. The measured cue stream and continuous surface drag remain unchanged.

| Pause audio channel | Response |
| --- | --- |
| Impacts and scrapes | Bike body on every dry surface including soil. Pavement grit, flexing steel, trunk crack, hard rock or concrete response and neutral unknown blockers. |
| Grass | Soil compression and tearing plus continuous turf drag |
| Gravel | Loose grains and gravel drag |
| Foliage | Rustle at sampled overlap with rendered vegetation, independent of rigid obstacles |
| Water | One scaled wash with a longer tail on substantial entry |

Loaded sliding follows an envelope with 18 ms attack and 80 ms release at the physics rate, before audio-rate smoothing. This prevents a momentary shift of load from a scraping panel to a rolling tire from audibly gating the grind. Losing support removes the drag target immediately. It decays internally over 22 ms so a subsequent landing does not inherit a sustained slide.

The contact mix is centered in stereo. It does not simulate directional propagation or individual acoustic materials for every obstacle. Entry location is a visual and simulation cue. The water sound follows the entry event. Rider Experience wind, the local engine bank and all personal gains remain separate.

## Verification

Use the [crash weight comparison](CRASH_WEIGHT.md) for real County fixtures, before/after timing and interpretation.

`FCrashSound::Verify()` exercises the live stereo renderer at 48 kHz with deterministic synthetic inputs. It checks the light and heavy pair, a separate strike over a continuing slide, sustained drag and decay, strongest candidate selection, channel isolation, muted history, reset, and repeated glances. This does not test an audio device.

Run `Tools/CaptureFlintSound.ps1 -Pass Slide` for a sound-enabled game main-submix capture. Supply `-Windows <package folder>` to run a Development package. The pass starts with a 22 m/s pavement fall using the live solver. Listen through the stop for a continuous abrasive tail without repeating metal ticks. The subsequent isolated pair uses **injected** contact evidence, a 0.45 m/s glance followed by a 16 m/s barrier hit 50 ms later in a single publication. The tap checks for two audible events, a second peak over twice the first and onset separation of 47–59 ms. Recovery must leave no residual audio. Captures belong under ignored `Saved/AudioReview`. See the [development log](DEVELOPMENT_LOG.md) for actual runs and limitations.
