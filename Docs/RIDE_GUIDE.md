# Ride and tuning guide

[Build from source](../README.md#build-the-editor-target-on-windows-x64) · [Garage 05 setup](GARAGE05_INTEGRATION.md) · [Garage controls](GARAGE_05.md)

Run [CountyRide.cmd](../CountyRide.cmd) for the public county ride. Garage 05 uses a separate launcher and ignition command. Find the comparison rides, controller bench and manual practice modes in [Tools/Presets](../Tools/Presets).

[Flint County](#flint-county-free-ride) · [Xbox and keyboard](#xbox-free-ride) · [Manual MT-07](#manual-mt-07) · [Controller bench](#controller-bench) · [Tuning](#tune-while-riding) · [Development references](#development-guide)

**Personal Flint County sound** · [Listen and set up](FLINT_AUDIO.md). Open Pause → Audio for Engine, Menu sounds, Music and Environment. The optional local score plays on the title, in pause and on the full map. The ride itself stays music-free. Choose [Environment mix](FLINT_AUDIO.md#adjusting-individual-sounds) to preview and adjust nine sounds while paused. Press A or Enter, then use left or right to hear each change.

**Sprint 23, local County ride.** Try the [Winchester Pike grass and bridge runs](CURRENT_SPRINT.md#two-rides-to-try). The ride continues off pavement. After a crash, look around or change view and press **Y** or **R** whenever ready. Release controls before restarting the engine.

[Current project status](PROJECT_STATUS.md) · [Regression checks](REGRESSION.md) · [Windows demo](WINDOWS_DEMO.md) · [Hardware commissioning](HARDWARE_COMMISSIONING.md)

A personal Unreal Engine C++ project for practicing motorcycle controls and recognizing hazards from a first-person helmet view. It is not a substitute for real-world motorcycle training.

**Win64 Development Editor.** [Ride.cmd](../Ride.cmd) opens the assisted 2019 US Yamaha MT-07 on a closed 394 × 262 ft course (120 × 80 m). [Neutral.cmd](../Tools/Presets/Neutral.cmd) opens the [2019 US Yamaha MT-07](MT07_REFERENCE.md) neutral engine test. [LegacyRide.cmd](../Tools/Presets/LegacyRide.cmd) retains the v0.1 speed model and presets. All models are provisional. The [audit](PROTOTYPE_AUDIT.md) covers the assisted bike. Full acceptance and physical validation remain open.

## Flint County free ride

For a console-free personal ride with optional local MT-07 recordings, run [local shortcut setup](WINDOWS_DEMO.md#personal-ride-with-recorded-sound) once after packaging. Double-click **Flint County.lnk** in the project root. Development shortcuts stay in `LocalBuilds/Shortcuts`.

A configured personal standalone shortcut loads **Audio V2** by default. Use **Pause → Audio → Engine mix** to adjust Custom or return to Original. The source checkout and standard development package omit recordings. Without a private profile the game uses synthesized sound.

In Flint County, **F3** shows or hides the left instrument and clutch panels along with detailed telemetry. The riding map has no footer. **M** or a tap of **Back** opens the atlas directly from riding. Closing returns to the motorcycle. Only the current road is highlighted.

### Xbox free ride

Wait for **PRESS ANY BUTTON TO START**, release the controls and tap **A**. At the trading post hold **Back** first and tap **X** to start. With **LB** fully pulled, tap **B** for first, squeeze a little **RT** and release **LB**. Pull **LB** again as you stop. Use **Start** to pause. On a keyboard use **Enter** on the title and **Esc** to pause.

| Action | Xbox default | Keyboard |
| --- | --- | --- |
| Throttle and front brake | RT and LT | W and Space |
| Rear brake and clutch | A and LB | S and C |
| Shift up and down | RB and B | E and Q |
| Steer and look | Left and right sticks | A/D and arrows |
| Toggle high or low beam | L3 | L |
| Look behind | Hold R3 | Use the look arrows for a partial shoulder check |
| Cycle camera and recover | X and Y | V and R |
| Move forward and back on seat | D-pad up and down | U and J |
| Signal left or right, repeat to cancel | D-pad left and right | Comma and period |
| Open the aerial map | Release Back alone, or Start → Map | M, or Esc → Map |
| Pause and resume | Start | Esc |
| Start or rearm, kill | Hold Back then tap X or B | I or K |

Use the left stick or D-pad to move, left/right to adjust, **A** to select and **B** for one level back. **Start** resumes unless a dialog or input editor needs attention. Use **Controls → Button Layout** for live assignments, confirmed swaps and riding, map, menu and keyboard references. Back + X and Back + B always use the physical buttons. **Controls → Wheel Indicators** explains the lock, spin and lift symbols. The motorcycle starts each session in neutral with low beam and the engine off. Switching views, pausing and recovery retain the beam.

**Motorcycle Settings** shares the full F2 setup. **Y** or **R** resets the selected field. **Revert Changes** returns to the values at entry. Leaving Motorcycle Settings saves the session. Under **Presets**, type on the controller with **A**, erase with **X**, finish with **Y** or cancel with **B**. The [review checklist](PLAYER_POLISH.md) covers the new pages.

Release ride inputs before resuming. If drive is inhibited in gear, pull the clutch again. After a kill or controller loss, release all controls, use **Back + X** or **I** to rearm and release it. If the engine is stopped use the command again to start, holding the clutch in gear. [Playtest checklist](WINDOWS_DEMO.md#controller-playtest).

**Current manual ride** · Double-click [CountyRide.cmd](../CountyRide.cmd) to ride the manual MT-07 with coupled suspension and signed hill movement. Compare [Sprint 18](../Tools/Presets/CountyRoad18.cmd) or [Sprint 17](../Tools/Presets/CountyClassicDynamics.cmd) on the same route. All three use your graphics and balance profiles.

- **Hills** — Recovery parks the bike. Squeeze either brake before pulling the clutch on a slope. After taking control you can roll downhill in either direction. Watch for **BACK** above mph. The speedometer shows magnitude.
- **Clutch** — Release **C** normally for a gradual return. Hold **Z** while releasing **C** for a rapid return, nominally 80 ms. **X** still pauses release. USB clutch position stays direct.
- **Rider** — Hold **U** to move forward or **J** to move back. Release to center. Look for **FRONT LIFT**, **REAR LIFT**, **LOCK** and **SPIN**. Use **R** after a fall. **F2 → Road** tunes bumps, loose grip, rebound, sliding friction, tire response, trail, rake and steering inertia. Adjust at rest. **F3** shows each wheel’s surface, load, slip, travel and lift, plus pitch, rider position, steering torque and brake history. Try Copper Gap and the descent from Fire Tower. These are [provisional physics](PHYSICS_SPEC.md#county-roads). On the current County ride, some positive slip is normal under power. **SPIN** means both current and filtered slip are past the modeled tire peak. The wheel can still transmit drive.

The golden-hour title restores the saved ride lighting on entry. Daylight is the default. Change it from **Start → Display & Graphics → Light & Air**. Choose **Time of day** (Sunrise, Day, Golden Hour or Night) and **Day / Night Cycle** (Off or On). Return one level for **Apply & Save**. To use the Ultra mirror update on a previously saved profile, select **Rendering → Quality preset**, choose Ultra and press **A** even if it already says Ultra. **F5** pauses the bike and opens Environment & graphics. Use the arrows to edit the same two rows, **Enter** to apply and save, then **F5** to resume. Release riding controls before continuing. **B** benchmarks the PC and suggests a preset. Press **Esc** to discard pending edits. The selected start returns on every launch. See the [After Dark preview](AFTER_DARK.md) for the clock and local wildlife setup.

**Headlight tuning** — Display & Graphics and F5 have separate low and high beam sections. Adjust output and horizontal half-spread for each. Increase the low cutoff angle to bring the upper edge closer. Raise high pitch toward zero to aim farther ahead. Press **Enter** to save and **F5** to ride. Factory values are **100%, 32°, 1.2° below level** for low and **100%, 9°, −1°** for high. The Defaults button resets the entire graphics draft. Use the six values above to reset just the headlight.

[Daylight Showcase](../Tools/Presets/CountyShowcase.cmd) and [Golden Hour](../Tools/Presets/CountyGoldenHour.cmd) still open the same ride with an explicit initial sky. [County.cmd](../Tools/Presets/County.cmd) starts with lighter scenery and static mirrors. [CountyPerformance.cmd](../Tools/Presets/CountyPerformance.cmd) retains the legacy renderer without F5. See [rendering profiles](COUNTY_ART.md) and [suggested routes](FLINT_COUNTY.md).

Double-click [County.cmd](../Tools/Presets/County.cmd) for the **31.1-mile road network** on the manual MT-07. Let the scenery settle, click the game and release all controls. Tap **I** to start. Hold **C**, wait a beat, tap **Q** for first, hold **T** for gentle throttle and release **C**. Use **W** for more throttle and **A/D** to steer. [Full controls](#manual-mt-07).

- **First climb** — go over the red bridge, turn left at East Fork for Copper Gap. At the saddle choose Hickory Rise for a 6-mile return via East Fork or Fire Tower for the long ridge. From the tower take South Mountain to Lookout Dam. [More routes and landmarks](FLINT_COUNTY.md).
- **Explore** — **H** hides the HUD. **M** or releasing **Back** opens the [aerial map](COUNTY_ATLAS.md) and freezes riding. Pan with the left stick, mouse drag or arrows. Zoom with RT/LT, wheel or +/−. X fits the county and Y centers the motorcycle. D-pad chooses a place by direction. LB/RB or Page Up/Down cycle the seven destinations. Click a pin or press A/Enter to focus the nearest place.
- **Test** — Ride behind Paddles & Bait or travel to [Flint River Motor Works](MOTOR_WORKS.md). Ride to the marked positions for repeat runs. Recover Motorcycle normally returns you to the workshop apron while you’re in the yard.
- **Fast travel** — On the postcard choose **Ride from here**. Confirmation starts on Cancel. Press right and then A or Enter, or click the travel button. B or Esc backs out one step. Release riding inputs to rearm at your parking bay. R3 or F6 on the map toggles reduced motion. O hides or restores overlays for comparison. Signs show local exits and miles. There is no GPS guidance.
- **Recover** — **R** restores the last safe lane and direction. **N** cycles 24 road starts. **Home** returns to the trading post. All three park in neutral. Tap I if the engine was off. On a climb, T alone can stall the engine. Hold X partway through the clutch release and add throttle with W before letting the lever all the way out.
- **Boundaries** — use the roads, signed lots and Motor Works. The other private drives are scenery. There is no traffic, speed enforcement or lap scoring here. The grades and riding physics are provisional.

## Flint River Valley demo

Double-click [Valley.cmd](../Tools/Presets/Valley.cmd) for the **5.71-mile North Alabama circuit**. Click the window and release the controls. Tap **I** to start. Hold **C**, wait a beat, tap **Q**, hold **T** and release **C** gradually using the automatic keyboard ramp. Steer with **A/D**. [Full manual controls](#manual-mt-07).

- **H** hides the overlays for a clean helmet view. The instrument cluster stays on the bike. Tap H again to restore the panels. **F3** brings back telemetry.
- **N** advances one stop and resets the bike into neutral. **Home** returns to the country store. **R** recovers in the right lane nearby. Let go of the controls after each jump. Start with **I** if the motor was off.
- **Quick demo** — from Home, two taps of N on separate frames reach the red truss at Flint Crossing. Two more reach the uphill sweep at Hickory Rise. Two more reach High Bluff overlooking the valley. Each skip cancels lap credit.
- **Full ride** — stay on the main road through both bridges and all 11 sectors. The route climbs roughly 296 ft. Roadside drives and fields are scenery. There is no traffic. The [grade model](PHYSICS_SPEC.md#valley-grades) uses automatic hill hold and a fixed deck height under the bike.

## Manual MT-07

Double-click [Manual.cmd](../Tools/Presets/Manual.cmd) for the **manual MT-07 with countersteering and balance on Flint Bend**. For the parking lot run `.\Tools\Presets\Manual.cmd lot` from PowerShell. The bike starts in neutral with the **engine off**. Click the window, release the controls and **tap I once**. Wait for the engine to catch and the HUD to show NEUTRAL. For Sprint 05 steering use `.\Tools\Presets\Manual.cmd wheels` or `.\Tools\Presets\Manual.cmd wheelslot`. For Sprint 04 ideal rolling use `.\Tools\Presets\Manual.cmd classic` or `.\Tools\Presets\Manual.cmd classiclot`.

1. **Select first.** Hold **C** to pull the clutch. Give it a tenth of a second, then tap **Q**. The pull takes about 75 ms plus frame rounding. Pressing both keys together can miss the shift. Look for **G1**. Keep C held until you are ready.
2. **Move away.** Hold **T** for light throttle (25%) and release **C**. The keyboard lets the clutch out over 1.2 seconds. The white pointer moves across the green band. While the marker is moving, hold **X** to pause the keyboard release. Watch for **X HELD** and an amber pause marker. Release X to continue. A tap with the lever already released only shows a hint. X has no effect on an assigned USB clutch. Press C to pull the lever again. **W** requests full throttle.
3. **Shift.** Let off the throttle, hold C, tap **E** to shift up or **Q** to shift down, then release C. At less than 4.5 mph a step up from first or down from second selects neutral. At higher speeds the same step shifts directly between first and second. N on Flint Bend still jumps to the next section.
4. **Stop.** Use **Space** for front brake and **S** for rear. Pull C before the engine stalls. To hear a stall, try stopping in gear with the clutch released.
5. **Restart.** After a stall hold C and tap **I**. After **K** (kill), release all controls, tap and release I to rearm, then tap I again to start. Hold C for the second tap if in gear. **R** returns to neutral. It restores idle after riding or stalling and leaves a parked or killed engine off. **Home** on Flint Bend starts a fresh run.
6. **Tune.** Open **F2 → Clutch** to change first bite, full capacity, torque limit, stall threshold, digital release time and engine volume. The percentages are lever pull, with 100% fully pulled. **F3** shows clutch torque and slip RPM. Release the controls after leaving a menu. Pull C again to reconnect drive if the HUD says INHIBITED.

Balance rides share 49 settings and notes under `Saved/Tuning/Balance`. Use **F2 → Presets → Import last wheel session** or import a named Sprint 05 setup. This copies 30 shared settings and notes, starts the eight handling and three brake key settings plus eight road settings at factory values and leaves the original alone. Save under a new name to compare changes. Earlier 38- and 41-setting Sprint 06 presets retain their existing values and notes.

The Sprint 05 comparison starts with factory settings and keeps 39 settings and notes under `Saved/Tuning/Wheels`. To bring over a previous setup, use **F2 → Presets → Import last manual session** or choose a named classic manual preset. The eight wheel settings start at factory values on import. Check the result before resuming or saving a new preset. The 31-setting classic manual files in `Saved/Tuning/Manual` stay untouched. Assisted and legacy tunes remain separate. A mapped USB clutch replaces both digital ramps. Verify signals in [F4](#controller-bench) before enabling a device. No physical controller is required for keyboard riding.

**Quick sound check.** Once idling in neutral, press **K** to hear shutdown. Release all controls. Tap and release **I** to rearm, then tap **I** again to start. Let the idle settle, tap W twice, then hold W for two seconds and release. Listen for the pulse spacing to tighten, a repeating strong and soft note at the limiter and a falling note. The optional local recording supplies the starter, first firing, idle and shutdown. Higher revs and the fallback voice use synthesis. Use **F2 → Clutch** to set the level. In a manual ride, let go of W while staying in gear. Listen for the pitch to follow RPM down with the road speed. Pull C and listen for a quicker drop to idle. The [manual test](TEST_PLAN.md#manual-ride-and-audio) also writes a 12-second third-gear example to `Saved/Automation/MT07Coast.wav`.

For an 11-second preview of the local mix, play `Saved/Automation/MT07Ignition.wav` after the manual test. Keep `Saved/EngineAudio/MT07-v1.wav` when cleaning generated files. It contains private audio and is absent from Git. See [audio setup](ARCHITECTURE.md#manual-drivetrain-and-audio).

**Read the blue-violet dash.** Speed in mph is on the right. A center dash and green lamp mean neutral. The red lamp indicates zero engine RPM. The bottom bar reads in thousands of RPM. The HUD retains numeric RPM. The left side shows local time and session trip miles. The trip continues across resets and excludes checkpoint jumps. The full fuel bars are decorative.

### Try trail braking in the simulator

[Manual.cmd](../Tools/Presets/Manual.cmd) uses progressive keyboard brakes on both maps. Watch the front and rear percentages in the top left.

- Hold **Space** for front brake or **S** for rear. Each builds independently from zero to full in 0.45 s. A shorter tap requests less pressure.
- While holding a brake, press **Shift** to ease toward 25%. You can also start with **Shift + Space** or **Shift + S** to go directly toward light pressure. The modifier applies to both keyboard brakes.
- Try holding that light pressure while steering with **A/D**. Release the **brake key first** to taper to zero. Releasing Shift first while holding the brake builds back toward full pressure. The default full-to-zero time is 0.40 s, so 25% takes about 0.10 s to release.
- **F3** shows the last four seconds of front and rear commands above absolute lean angle. The right edge is now. Vertical lines mark seconds. The traces show requested pressure, not measured hydraulic force. Use the tire panel to check grip and lock.
- **F2 → Drive & brakes** lets you change both times and the light pressure. The analog front trigger and mapped USB axes follow their own inputs directly. Full braking or an abrupt analog input can still produce a skid and a steering correction.

### Try countersteering

1. Start with **Balance assist** at 100%. Press **F3** to see separate Bars and Lean markers. Positive means right. At walking speed **A/D** turn the bars directly. At about 30 mph on Winchester Road, briefly press **D**. Look for the bars to move left first, then the bike to lean and turn right. **A** mirrors this. The virtual rider manages the initial push and the steering correction.
2. Try a short tap, a longer hold and a release. A tap gives a smaller request at higher speed. A hold still reaches full intent. Actual lean and path depend on speed, available grip and braking. The bar marker magnifies the first 10° either way. Read the number for larger angles.
3. **F2 → Handling** separates turn response, release response, parking steer and lean request. Reduce assistance in small steps. At zero, the keys request steering torque and the virtual rider stops catching the bike. You may need opposite input to recover. This is experimental.
4. **BIKE DOWN** stops the attempt. Release all controls, press and release **R**, then tap **I** to start again. If the HUD requests rearming, follow that prompt first. The tip limit, slide cutoff and automated support are simulator aids.

### Try wheel dynamics

1. In the sim, press **F3** for front and rear wheel RPM, load, signed slip, suspension travel, grip used and contact. Use **V** for an exterior look at the fork and swingarm. The speedometer tracks the bike's motion even when a wheel locks.
2. Start with **T** and release **C** gradually. Compare that with a hard W launch. Watch the load move rearward. Positive slip means tread speed exceeds road speed. A SPIN alert marks excessive wheelspin.
3. On the Winchester straight, compare **Space**, **S** and both together from the same indicated speed with the clutch pulled. Watch front load and fork compression rise. Negative slip indicates braking. A LOCK alert means that wheel has stopped rotating while the bike is still moving.
4. Stop and open **F2 → Wheels**. Save the current setup, change **Road grip** from **1.05** to **0.35** and repeat. This changes the whole surface. Try a gentle turn, then add braking to see the remaining grip for steering decrease. Restore your setup afterward. The session saves on resume.

The [tire model](PHYSICS_SPEC.md#wheel-dynamics) and [balance model](PHYSICS_SPEC.md#countersteering-and-balance) are provisional. There is no ABS, traction control, grade change or impact physics. Simulated stopping distances are unsuitable for real-world decisions.

## Flint Bend

Double-click [FlintBend.cmd](../Tools/Presets/FlintBend.cmd) for a **3.22-mile two-lane loop** inspired by Winchester Road and the Flint River. Click the window, release the controls and use **W** to leave the farm. Steer with **A/D**, brake with **Space** (front) and **S** (rear). Release the controls and tap **I** if the HUD asks you to rearm. This course shares the assisted MT-07 tune and F2 presets with [Ride.cmd](../Ride.cmd), which still opens the parking lot.

- **Home** starts a fresh run on the 880 m (0.55 mi) Winchester straight. Compare acceleration or brake applications at the 60 ft, 330 ft, 1/8 mi, 1,000 ft and 1/4 mi boards.
- **N** jumps to the next of eight starts. Try two taps from Home for the orchard bends or five for the truss bridge. Look right with the arrow key on the first crossing to see the river landing.
- **R** stops and realigns you in the forward right lane nearby. Release the controls after any reset. The HUD warns about reverse travel, collisions and leaving the route.
- The map shows position along the loop and distance to the next start. Cross every sector in order to count a lap. N and Home clear lap credit. A local R recovery preserves it.

The fictional route has flat pavement, static scenery and no traffic. The bridge rails block the bike. Some roadside objects are decorative. The grass has the same grip as asphalt and the bike stops beyond the course boundary. See the [road tests](TEST_PLAN.md#flint-bend).

## Controller bench

Open [Controller.cmd](../Tools/Presets/Controller.cmd) or press **F4** during a ride. The bike and scoring pause. The demo works without hardware. Drag A1 through A5 for steering, throttle, clutch, front brake and rear brake. Try several at once and click **Tap** on the shift rows. Counts in this panel are separate from requests delivered during riding.

**Back to riding.** Choose **Keys / pad** or press F4. Release all controls, tap **I**, then use W. After a kill, focus loss or device change, wait for neutral controls before tapping I. A held starter cannot unlock the bike. **F3** shows clutch pull and delivered switch counts on the assisted ride. Only [Manual.cmd](../Tools/Presets/Manual.cmd) connects these inputs to the gearbox and clutch.

**With the first order.** Follow the [bench wiring and power-up checks](CONTROLLER_BUILD.md#first-power-up). When Windows sees the controller, open F4 and choose **Scan USB**. Use **Next device** to find the BU0836X if needed. The game never selects hardware for driving on startup.

1. Move the knob and match its changing A-number to the **Clutch** row. Set all unused assignments to 0. Use the number fields to type or drag. The monitor shows fractions of full scale.
2. At the lowest raw reading click **Set** under Low. At the highest click **Set** under High. For steering also capture the straight-ahead Center. Use **Flip** when released and full pull are backwards. Start with filter 0 ms and dead zone 2%. Increase them only if the lever jitters. The filter adds delay.
3. Press each switch and enter its **Last button** number under Shift up or Shift down. Test each several times. A held button should count once. Conflicts mean overlapping shift directions.
4. Enter a name such as **First bench**, then **Save**. Use **Next saved** and **Load** after selecting that device next time. Hardware profiles are separate from F2 bike tunes. Keep the first setup stationary until the readings are predictable.
5. Choose **Ride with USB**, return the knob and keys to their released positions and tap I. Assigned axes replace their keyboard equivalents. Unassigned axes still work on keys or gamepad. F3 should show the knob and switch requests. To recover a lost device, open F4 and scan again or explicitly return to keys. Demo cannot take over a ride.

## Try the engine in neutral

Double-click [Neutral.cmd](../Tools/Presets/Neutral.cmd) after building the Editor target. Click inside the game and release all controls. The motorcycle stays parked. The top-left panel shows engine RPM, throttle, test load, limiter state and dropped simulation steps.

1. Hold **W** to rev from a varying idle around 1,350 RPM. Try a short tap to judge pickup and coast. Holding W reaches the provisional 10,000 RPM cut and 9,800 RPM recovery cycle. Release W and wait for idle.
2. Hold **S** at idle to add a 1.48 lb-ft resisting load. Watch RPM dip, then release S to see it recover.
3. Press **R** to return to idle. Release all controls before revving again. **Alt+F4** closes the bench.

This mode uses the shared MT-07 sound without a wheel connection. It bypasses course scoring, F2/F3 and rider presets. Use Ride.cmd for the MT-07 ride. To reproduce the recorded sweep and inspect the CSV, follow the [engine test instructions](TEST_PLAN.md#mechanical-simulation).

## Ride

Double-click [Ride.cmd](../Ride.cmd) from the project folder after building once. On this PC the Editor DLL has already been built. The launcher opens a 1600 × 900 standalone game using UE 5.9. Click inside the game, release all controls, then press W. Close the game with Alt+F4. Another option is to open the project and select Play → Standalone Game. The map builds its geometry when play begins.

| Action | Keyboard | Gamepad mapping |
| --- | --- | --- |
| Accelerate | W | Right trigger |
| Front brake | Space | Left trigger |
| Rear brake | S | Bottom face button |
| Clutch pull request | C | Left shoulder |
| Shift up / down requests | E / Q | RB / B |
| Starter request or rearm after lockout | I | Back + X |
| Kill drive until rearmed | K | Back + B |
| Steer left / right | A / D | Left stick X |
| Look, release to center | Arrow keys | Right stick |
| Cycle helmet, side, front and rear views | V | X |
| Reset to start in lot or recover nearby on Flint Bend | R | Top face button |
| Restore normal lighting during a ride | F1 | Keyboard |
| Tune the bike or resume | F2 | Keyboard and mouse |
| Toggle ride telemetry | F3 | Keyboard |
| Controller bench | F4 | Keyboard and mouse |
| County environment and graphics | F5 | Arrows to edit, Enter to apply, Esc to close |

The assisted MT-07 starts in first with assisted launch, shifting and balance. The HUD shows gear, engine RPM and mph. The clutch and gear changes are handled for you in this preview. Press **V** while parked to inspect the bike. Mirrors are decorative. The [custom controller plan](ARCHITECTURE.md#physical-controller) covers actual bars, throttle, levers, switches and pedals.

Follow the mint arrows. Tap W to keep the display around 7–8 mph for the marked route. Tap D through the right bend, then A through the left. Holding a direction gives a 15.7 ft turn radius on the MT-07 factory tune at parking speeds. Steering becomes more gradual above 8 mph. Straighten at the second gate and brake in the amber box. Both brake bars can fill at once. A stop below about 0.45 mph for half a second after gate two scores the bike's center. Press R after a collision or to retry, then release all controls.

The updated bike can cross the short lot quickly. For a first straight run, release W around 25 mph and try both brakes. Use F2 to set a low practice speed limit for the turns. The closed course cannot demonstrate top speed.

## Tune while riding

The HUD and cockpit show whole mph. F2 takes speed in **mph**, acceleration, coast drag and braking in **ft/s²**, turning radius in **feet**, and helmet height and offset in **inches**. The MT-07 starts with a separate factory tune. Its rider weight includes riding gear and starts at about **181 lb**. The original v1 presets and session remain accessible through [LegacyRide.cmd](../Tools/Presets/LegacyRide.cmd). Each ride restores its own last session.

1. Press **F2** anywhere on the course. Movement and scoring freeze at the current pose. The display holds your last inputs. Drag a slider or click its number, type a value and press Enter. Hover over the number for the range and factory value. Changed rows turn mint.
2. Use **Drive & brakes** for acceleration and speed limits, throttle response, rider weight, drive torque, extra coast drag and both brakes. The MT-07 uses 100% drive torque by default. Legacy mode includes the old power taper instead of rider weight and torque. Use **Handling** for turn radius, turn rate, steering and lean response, maximum bank and bar travel. Use **Helmet** to preview the camera and adjust head movement.
3. Add **Session notes** about what worked or felt wrong. To keep a separate copy, type a name and click **Save preset**. Choose **Presets** and click a saved name to load it. Existing names require a second click to overwrite. Names allow 1–48 English letters, digits, spaces, hyphens and underscores.
4. Release the riding controls and press **F2**, **Esc** or **Resume**. The bike continues from its previous speed. **R** resets without losing your tune. Use **F3** during a ride to see steering, lean, brake and throttle requests, frame rate, resets and simulation hitches.

### Adjust steering feel

In **F2 → Handling**, start with Steering response at 5.0/s. Try a short A or D tap at walking speed, then a brief press on the straight at 25–30 mph. F3 shows signed bar travel after assistance, where 1.00 means full right.

| If you want… | Adjust |
| --- | --- |
| Slower movement back to center | Lower **Return to center** from 4.0/s. It controls release independently of turn-in. |
| Tighter parking turns | Raise **Parking boost** from 25%. The summary shows the resulting low-speed radius. |
| Gentler steering at speed | Reduce **Steering fade range** from 11.18 mph. This sets how quickly steering softens above about 8 mph. |
| Faster turn-in across speeds | Raise **Steering response**. **Handlebar travel** only changes the visible angle. |

Previously saved MT-07 sessions keep their existing values and receive the new steering defaults when loaded. Legacy handling stays separate.

**Reset** on a row restores that setting. **Revert edits** restores settings and notes from when the panel opened. **Factory defaults** restores the built-in bike and clears the working notes. Loading or reverting never edits a named file.

The game saves **Last session** on resume and normal exit, then restores it at the next launch. It holds one rolling snapshot. Keep named presets for comparisons. For later engineering review, the local file `Saved/Tuning/MT07/LastSession.json` includes your notes, active preset name, timestamp, settings, factory values and changes. Ask Codex to review your last session when you want a change made permanent. Nothing is uploaded or applied to source automatically.

Named MT-07 files live in `Saved/Tuning/MT07/Presets/`. Legacy files remain in `Saved/Tuning/Presets/` and `Saved/Tuning/LastSession.json`. Back up `Saved/Tuning/` before cleaning Unreal's Saved folder. An incompatible session is preserved and autosave is blocked. Save a named preset, close the game and move the incompatible file aside before restarting.

## Build the Editor target on Windows x64

Run PowerShell from the directory containing `MotorcycleSimulator.uproject`. This example uses the detected installation. Adjust `$engine` for another machine. Save work before closing the Editor if Live Coding blocks the build.

```powershell
$engine = Join-Path $env:USERPROFILE 'Epic Games\UE_5.9'
$build = Join-Path $engine 'Engine\Build\BatchFiles\Build.bat'
$project = (Resolve-Path .\MotorcycleSimulator.uproject).Path
& $build MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex
$LASTEXITCODE
```

Check the exit code, action list and warnings. A zero exit code with "Target is up to date" means the previous outputs were accepted. For another installation set `UE59_ROOT` in the launching shell. To run directly from the same PowerShell session use

```powershell
& "$engine\Engine\Binaries\Win64\UnrealEditor.exe" $project -game -windowed -ResX=1600 -ResY=900 -NoLiveCoding -nosplash
```

## Project layout

- `Source/` holds the game and Editor targets and the single `MotorcycleSimulator` runtime module.
- `Config/` contains the project defaults. Keep Android File Server disabled and its token empty in tracked configuration. Review local overrides and credentials before staging.
- `Content/Maps/PracticeLot.umap` is the game and editor default. It stores the game mode override, course actor and rider start. Its one-time creation script is in `Tools/`. No regeneration is needed.
- `Tools/VerifyRide.ps1` runs the [automated game checks](TEST_PLAN.md). Logs and captures stay under `Saved/`.
- `Tools/VerifyEngine.ps1` runs the engine checks and verifies the trace at `Saved/Automation/EngineBench/Sweep.csv`.
- [VerifyManual.ps1](../Tools/VerifyManual.ps1) runs the manual mechanical model, ride, trace and audio checks. See the [test plan](TEST_PLAN.md#manual-ride-and-audio).
- `.vsconfig` describes requested Visual Studio components. Generated solutions, build output and local backups are ignored. Check binary-only plugins for required vendor files before adding them.

## Development guide

| Need | Document |
| --- | --- |
| Working rules and evidence labels | [AGENTS.md](../AGENTS.md) |
| Prototype scope and pass criteria | [Project specification](PROJECT_SPEC.md) |
| Input, simulation and presentation boundaries | [Architecture](ARCHITECTURE.md) |
| Provisional model, units and validation | [Physics specification](PHYSICS_SPEC.md) |
| Seven development milestones and v1.0 | [Roadmap](ROADMAP.md) |
| Baseline assessment and design decisions | [Prototype audit](PROTOTYPE_AUDIT.md) |
| Next deliverable and exit checks | [Current sprint](CURRENT_SPRINT.md) |
| Ordered requests and acceptance criteria | [Backlog](BACKLOG.md) |
| Risks, observed issues and verification gaps | [Known issues](KNOWN_ISSUES.md) |
| Original 50-hour plan | [Sprint 01 archive](SPRINT_01.md) |
| Reproduction steps and measurements | [Test plan](TEST_PLAN.md) |
| Work performed and measured results | [Development log](DEVELOPMENT_LOG.md) |
