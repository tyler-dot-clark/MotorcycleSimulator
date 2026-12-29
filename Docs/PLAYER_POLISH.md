# Flint County • cockpit and pause review

Sprint 23 follow-up on `codex/county-player-polish`. Keep the build, profiles, recordings and captures local. The simulator uses provisional models and cannot replace real riding instruction.

## 1 · Pause

- [x] Resume Ride, Recover Motorcycle, Return to Start, Motorcycle Settings, Controls, Display & Graphics, Audio, Quit to Title, Exit Game. Resume is the initial focus. The atlas opens from riding only.
- [x] D-pad or left stick, arrows or WASD, pointer or wheel. Select with A or Enter. Back with B, Esc or right click. Start returns to riding except during capture, editing or confirmation. Button capture uses Start or Esc to cancel so B can be assigned.
- [x] Named rows and parent stack, breadcrumbs, scroll indicator, repeat delay, stick recentring and stationary mouse isolation. Checks include the eleventh brake field, keyboard reference, prompt cancellation, two recoveries and one confirmed home.
- [x] Opening a submenu does not execute its first action. Capture and confirmation consume input. Button swaps, reset and travel need fresh presses.

## 2 · Cockpit

### Direct starts

Interactive manual Flint County rides that bypass the title use the same animated ridgeline during map loading and over the first live cockpit frames. The viewport draws behind the cover. The bike stays parked, button presses are consumed and held controls must pass the usual neutral check on release. Startup diagnostics still go to the log. The cover temporarily hides on-screen engine messages and the riding HUD, restoring them on completion or teardown. The title route keeps its own presentation.

The normal handoff requires a controller, the first rear capture request when equipped, local network contact and vegetation readiness where applicable, and quiet engine loading, compilation and render streaming queues. Allow at least 28 consecutive draws and 0.6 seconds without a stall over 100 ms. After 15 seconds from the first draw, outstanding background work can no longer hold the cover. A log entry with `ready=0` indicates that fallback and needs investigation. Normal terrain contact checks remain in force. The 0.75 second fade goes through the dark ridge color and advances by at most 50 ms per drawn frame. The independent [peripheral material check](RIDER_EXPERIENCE_2.md#first-use-of-peripheral-motion) still protects first use at speed.

For a focused check, use a fresh managed profile with the [Living County 01.2](LIVING_COUNTY_012.md) B direct launch, fixed noon, and `-CountyTest -LiveTest -unattended -RenderOffscreen -CockpitLoadingCheck -nosound`. Omit any route driver or recorder. The development check requests three UI-inclusive stills under the profile's Saved folder and exits. Inspect Covered.png for clean artwork, Fading.png for a partly visible stationary cockpit with both mirrors populated, and Revealed.png for the full ride. Require `Cockpit loading reveal ready=1` followed by a single completion in the log. On hardware, hold a trigger through the fade, release and reapply it, then check normal controls and recovery without a second cover.

### Existing review

- [x] Centered shared loading art, aligned ridge and motorcycle title without a regional banner or build number. Preserve readiness, any-button rules, scene, lighting restoration and fade.
- [x] Remove the ignition tutorial and timer. Preserve start and rearm instructions in Button Layout. Keep important fault, rearm, arrival and mapped recovery prompts below the sightline.
- [x] Six side and event symbols plus a pair. Show lock before spin on contact and lift only for coupled, airborne wheels above the existing gap threshold. Rear and front occupy fixed slots. Keep F3 diagnostics and clear hidden, reset and stale state.
- [x] Controls → Wheel Indicators explains all three shapes for both wheels. Reviewed grayscale, daylight, shade, HUD hidden and F3. Camera frames use rendered roads with forced indicator states. This does not establish how early the tire model will report real slip.

## 3 · Atlas

- [x] Remove all discovery tracking, counts, colors, persistence and retries. Keep the current road, minimap, POIs, routes within the network, motion eligibility and validated recovery.
- [x] Tap Back on release or press M from riding. Closing returns directly to riding. Holding Back first and tapping physical X or B must neither open the map nor change view or gear. Four release sequences, two stops and zero shifts in the chord probe.
- [x] Atlas checks include held inputs, focus flush, kill priority, rejected travel and retry. Each travel run checks 13 arrivals, six exits and 20 resets. A new profile creates zero visit files. A second run preserves hashes and timestamps of both seeded files.

## 4 · Controls and sound

- [x] Controls shows the selected response value and its meaning. Button Layout shows the eight assignable actions and fixed inputs, riding, map, menus and keyboard references. Swaps and restore use the live button array.
- [x] Pause → Audio → Engine mix uses Original and Custom on personal audio launches. Six gains, nine previewable environment channels, isolated resets, explicit saved music levels and the 30% factory music default retain their storage and audio behavior.
- [x] Simulated input checks exercise controller and keyboard navigation plus viewport clicks on a menu row, environment preview and both level arrows.

## 5 · Display & Graphics

- [x] Shared 19-key registry with F5. Light & Air has six, Rendering seven, Low Beam three and High Beam three. Both surfaces share hardware checks, ranges, steps, formatting and preset application.
- [x] One draft across submenus, change marks, adapter name, Benchmark, Defaults, Apply & Save and Discard. Cancel retains the draft. Start with pending changes offers Cancel, Apply & Save or Discard. A write failure leaves the previous settings active.
- [x] Ultra at 30 Hz with the existing scale, shadows and vegetation. A on the preset in Pause or RB in F5 reapplies Ultra. Existing saved mirror overrides survive loading. The measured scheduled interval is 0.03333334 s with live mirrors, independent of achieved frame rate.

## 6 · Motorcycle Settings

- [x] Exact 49-key comparison against the active manual balance and road model with individual adjustments, display conversion and reset. Drive & Brakes, Clutch, Wheels, Road, Handling and Helmet use the same field definitions as F2.
- [x] Y or R resets the current setting. The factory value, modified marker, clutch range and helmet preview use the active tuning model. Revert Changes restores the single entry snapshot across categories. Whole-bike reset starts on Cancel.
- [x] Presets supports controller naming, session notes, overwrite protection, named load, Last Session and compatible imports. A types, X erases, Y finishes, B cancels. Use LB and RB for long notes. Adjustment uses live preview. Leaving the branch saves a changed session through the existing protected writer.
- [x] Controller save, overwrite cancel and confirm, physical-key event simulation for notes, session readback, F2 round trip and reset isolation. The separate tuning test covers older profile import and incompatible values.

## 7 · Verification and handoff

- [x] Reviewed initial 33-frame sets at 1280×720, 1920×1080 and 2560×1080. Tightened short help cards, added note paging and reinforced the parent focus and hold probes.
- [x] Full 25/25 at 5dcb5c3, graphics compatibility, repeated polish checks after the note display change, Windows Development 20261219-203145-311, 1,105 unchanged personal files and title launch with sound. [Detailed evidence](DEVELOPMENT_LOG.md).
- [ ] Director playtest on a physical controller, USB hardware when connected, subjective audio and legibility at riding speed.

### Rendered frames

Local paths below `Saved/Automation/Polish/`. The packaged folder also contains `inspectLoading.png`, a contact sheet.

- 1280×720 · `1280-eebb7342a99f43bab69b305ea1bfa493/Saved/Screenshots/WindowsEditor`
- 1920×1080 · `1920-9a472fca6b684281ab56321751cddad1/Saved/Screenshots/Windows`
- 2560×1080 · `2560-8b359078c42d4416b4ad8d80ddaf99da/Saved/Screenshots/WindowsEditor`
