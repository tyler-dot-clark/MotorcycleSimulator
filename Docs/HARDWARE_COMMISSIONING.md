# H01 controller commissioning

**Physical checks are pending.** The [first order](CONTROLLER_BUILD.md) records a BU0836X, one knob and two switches. Delivery, Windows identity, wiring, travel and latency are unconfirmed. The first milestone covers one axis and two switches. Five independent analog controls, dedicated starter and kill switches, and mounted controls require later tests. A controller pass says nothing about motorcycle fidelity or real-world riding proficiency.

## Prepare a local record

Run from the project root in PowerShell with the [Development Editor target built](../README.md#build-the-editor-target-on-windows-x64). Close each game before starting the next. Keep the controller profile in `Saved/Controllers` and notes, captures and recordings under `Saved/H01`. Keep full device identifiers and rider data private.

```powershell
git rev-parse HEAD
.\Tools\VerifyRide.ps1 -Inputs -Rate 60
```

Require a fresh `InputTest PASSED failures=0` in `Saved/Logs/InputTest-60.log`. This exercises synthetic inputs. Record the revision, local modifications, date, Windows version, build, USB port, display refresh rate, observed FPS, bike settings and profile name. Mark each check **pass**, **fail** or **not run** with observations and a local evidence path. Leave missing measurements open.

## Director with the first board

- [ ] Complete the [first power-up checks](CONTROLLER_BUILD.md#first-power-up). Run `joy.cpl`, select the board and open Properties. Sweep the knob alone and press each switch separately. Record the product name, moving Windows axis and button numbers. Repeat after any harness change.
- [ ] Close Properties and run `.\Tools\Presets\Controller.cmd`. The bike stays paused in **F4**. Choose **Scan USB**, then **Next device** if needed. Match the product, displayed ID suffix and independently moving controls. A list position can change. The [adapter](../Source/MotorcycleSimulator/RiderUsb.cpp) selects a DirectInput instance GUID. If identity is unclear, stay in F4.
- [ ] Move the knob and enter its changing A-number on **Clutch**. Press each switch, note **Last button**, then assign **Shift up** and **Shift down**. Enter **0** for unused bindings. F4 numbers axes 1–8 and buttons 1–32. Assign each source once. Reject missing, duplicated or unexpected channels.
- [ ] Capture the smallest and largest **Raw** values with **Set** under Low and High. Use **Flip** if released gives full pull. Start with **Dead 2%** and **Filter 0 ms**. For steering later, capture Center separately and set the measured bar limit in degrees per side. If the sides differ materially, record both and resolve the mismatch before relying on a single angle scale.
- [ ] Save a new profile, for example `H01 clutch`. Restart the game, select the board again, choose **Next saved** and **Load**. Repeat the sweep and button checks. Verify identical assignments, direction, calibration and output. Do not edit IDs to bypass a mismatch. Save separate one-knob profiles for throttle and brake tests.

### Record the actual mapping

| Function | Windows / F4 channel | Raw low / center / high | Flip, dead %, filter ms | Expected output |
| --- | --- | --- | --- | --- |
| Clutch | | | | Released 0%, pulled 100% |
| Throttle | | | | Closed 0%, open 100% |
| Front brake | | | | Released 0%, full 100% |
| Rear brake | | | | Released 0%, full 100% |
| Steering | | | | Left negative, straight zero, right positive |
| Up / down | | — | — | One request per distinct press |
| Starter / kill | | — | — | Test each separately when available |

## Signal and switch checks

- [ ] **Noise and travel.** Observe each axis at rest, midpoint and full travel for 10 seconds each. Record raw minimum, maximum, peak-to-peak noise and calibrated output range. Sweep slowly ten times in both directions. Require monotonic response within measured jitter, repeatable endpoints and zero released command on every return. Flag jumps, flat spots, early clipping, failure to return or correlated movement on another channel. The knob requires manual return.
- [ ] **Dead zone and filtering.** Use the smallest dead zone that suppresses rest jitter without hiding the first deliberate movement. Retest the ten returns after changes. The [profile](../Source/MotorcycleSimulator/RiderCalibration.cpp) allows 0–30% dead zone and a 0–100 ms filter time constant. Record any filtering and repeat latency measurements. F4 steering Output shows processed intent. [Measured bar angle](../Source/MotorcycleSimulator/RiderRig.cpp) bypasses both settings in balance mode. Verify actual center jitter, direction and lock in F3 as well.
- [ ] **Switches.** Clear counts in F4. Try ten taps and one two-second hold per switch. Expect eleven increments each and no repeats during the hold. An opposite pair in one report should increment Conflicts without a shift. Sequential overlap can register the first press. Check for bounce, missed edges and phantom presses during axis sweeps.
- [ ] **Concurrent controls.** Hold partial clutch while tapping both switches separately. With a full rig, hold clutch and both brakes, sweep throttle and steer both ways. Release each independently. Require all five readings to follow only their own controls. Repeat after USB reconnect and profile reload.
- [ ] **Plausibility limits.** A valid range and a fresh poll can hide a frozen value, wiring fault or saturated sensor. Hold a steady input and observe fresh polls, then move it to prove response. Any unexplained fixed value, drift or reversed signal means stop the test and return to **Keys / pad**. There is no independent sensor witness or proven automatic stuck-sensor detection.

## Verify delivery and recovery

In the assisted game choose **Ride with USB**, release every control, tap and release **I**, then press **F3**. Compare delivered counts with physical presses. F4 counts are local to the monitor. Assigned USB axes replace matching key and pad axes. Unassigned channels remain available. Verify that **C** cannot override a mapped clutch. The assisted gearbox shifts automatically.

Close the game and run `.\Tools\Presets\Manual.cmd lot` for the following tests on level pavement. Select the matching profile again in F4. Use **F3** to observe throttle, clutch, both brakes, lock status, delivered events, RPM and gear. Use **I** and **K** when starter and kill buttons are unavailable. Repeat with physical buttons when fitted.

| Check | Action and required result |
| --- | --- |
| Neutral and restart | After leaving F4, release all axes, keys and buttons. Tap and release **I** to rearm. The stopped motor stays off. Tap **I** separately in neutral to start. Fully pull the clutch and press down for first. Require one gear change and no propulsion with clutch fully pulled. |
| Direct analog travel | In neutral compare partial pulls and releases with F4. Verify **X** cannot freeze a USB lever. Repeat with **Z** on `.\CountyRide.cmd` once the lot checks pass. Compare each brake and throttle separately using the corresponding profile. Require intermediate levels without a keyboard ramp. |
| Kill and reset | With the motor running issue kill alongside starter or shift, then repeat immediately before a focus change. Require shutdown, no queued restart or shift, and zero RPM after **R**. A held starter must never rearm. In gear require a fresh full clutch pull for restart after rearming. Confirm a deliberate restart works. |
| Focus and pause | Hold a control, open F4, operate switches, then resume. No motion or queued shift should accrue in F4. Alt-Tab away and return during another attempt. Require inhibited drive and no stale commands. Rescan on loss of DirectInput access. |
| Disconnect under load | Use the throttle profile. Unplug USB with throttle applied during a short simulated roll. Require loss indication, zero requested throttle, no further propulsion and no automatic key fallback even with **W** held. If a USB kill switch is assigned, a failed or stale read also requests engine kill. With no assigned kill, expect drive inhibition and check the motor state separately. Coasting can continue. Record the observed delay. |
| Reconnect while held | Keep the knob open. Reconnect, rescan, verify identity and profile, select USB. Attempt rearm while held. Require no launch or queued start. With fresh valid samples, confirm brake requests remain available while inhibited. Release everything, tap and release **I**, then pull the clutch fully if in gear. Start deliberately if off. Repeat with a switch held on acquisition and require no phantom request. |
| Fallback | Select **Keys / pad** explicitly in F4. Verify neutral and rearm before resuming keyboard operation. Repeat the disconnect and recovery sequence three times. Stop on any unintended propulsion or restart. |

## Measure timing separately

- [ ] **Sample age.** Record the displayed F4 Last poll age during active input and the status after unplugging. The [buffer](../Source/MotorcycleSimulator/RiderCommands.h) rejects samples older than 100 ms. Host poll time can refresh while a sensor is stuck. A stalled game cannot update the display during the stall. Use the synthetic stale-sample tests for the timeout boundary. Mark physical report age unknown without an independent timestamp.
- [ ] **End-to-end latency.** Use an available camera with known frame rate to capture the control and display together. For 20 repetitions mark the first visible switch actuation or crossing of a marked knob position and the first corresponding F3 count or level change. Calculate milliseconds as frame difference × 1000 / capture FPS. Report sample count, median, maximum, one-frame resolution, display refresh, game FPS, filter setting and any hitches. This includes display delay. Record missing responses as failures. Agree on a latency budget with the director before judging suitability.
- [ ] **Mounted controls.** Repeat the matrix with the final harness. Capture measured steering and lever travel against time. Engineering must replay identical calibrated traces with varied keyboard assists, verify unchanged measured inputs at the solver boundary and document any remaining differences. Keep H01 open until this evidence and the director's fit and response review are complete.
