# First controller bench

**Proposal · December 16, 2026 · US pricing.** Start with one USB joystick board, one knob and two switches. The knob stands in for any continuous control. Each switch stands in for a direction on the shifter. Prove the electrical path before spending money on a frame. No purchases, physical compatibility tests or delivery arrangements have been made.

## First order

| Qty | Item | Purpose | Approx. USD |
| --- | --- | --- | ---: |
| 1 | [Leo Bodnar BU0836X, LBE-1030](https://leobodnar.com/shop/index.php?main_page=product_info&products_id=180) with push terminals and USB cable | Reads eight independent analog channels and 32 button inputs. Select the connector-equipped version. Windows sees a generic joystick. | 89.08 |
| 1 | [Adafruit 4493, wired 10 kΩ linear knob](https://www.adafruit.com/product/4493) with included lead | First axis test and reusable spare | 3.95 |
| 2 | [Adafruit 819 roller microswitch](https://www.adafruit.com/product/819) | One per shift direction. Use common and normally open contacts. | 3.90 |

**$96.93 parts subtotal.** Estimates use listings in USD and exclude tax, shipping, duties, tools and local wiring supplies. Check checkout currency. For US orders the [board seller](https://leobodnar.com/shop/index.php?main_page=shippinginfo) estimates 1–5 working days by UPS or FedEx and 14–28 working days by airmail. Dispatch and customs can add time.

**Local supplies.** Get 22 AWG stranded hookup wire in three colors, a stripper, four insulated 0.187-inch female quick disconnects matching the switch tabs and wire gauge, a matching crimper or pre-crimped leads, lever splices rated for both actual wire sizes, labels, a multimeter and an insulating base with standoffs. The board accepts 20–24 AWG. Adapt thin sensor leads through splices to 22 AWG tails. The included knob cable ends in header pins. Use a mating breakout or terminate a spare lead for the splices. Avoid loose pins in the board. No Arduino, firmware, motor driver or separate power supply is required for the bench.

## Second order after the USB test and a fit check

The following are candidate parts. Prices are for the listed quantities. The controls have compatible nominal signal ranges on paper. Signal quality, connector order, combined current draw, return forces, cable fit and Windows axis order still need measurement.

| Physical control | Candidate and mounting concept | Approx. USD |
| --- | --- | ---: |
| Steering | [TT 6127V1A60L.5](https://www.digikey.com/en/products/detail/tt-electronics-bi/6127V1A60L-5/2620660) or [same sensor at Bodnar](https://www.leobodnar.com/shop/index.php?main_page=product_info&products_id=387). Absolute angle over 60° total, 5 V supply, 0.5–4.5 V output. Solder terminals. | 21.43 |
| Right grip | [THR-35WG twist throttle with left grip](https://electricscooterparts.com/throttlesstandard.html) for 7/8-inch bars. [Wiring](https://electricscooterparts.com/manuals/THR-35.html) | 21.95 |
| Clutch and front brake | Two [THR-159 cable sensors](https://electricscooterparts.com/throttlesstandard.html), each pulled by a separate cable lever. [Wiring](https://electricscooterparts.com/manuals/THR-159.html) | 49.90 |
| Right foot | [THR-90 foot pedal](https://electricscooterparts.com/throttlesstandard.html). Bolt to the foot platform and map to rear brake. [Wiring](https://electricscooterparts.com/manuals/THR-90.html) | 23.95 |
| Left foot | Reuse both roller switches. Add a pivoting toe lever with a spring return and stops. | Switches included above |

Second order electronics total about $117.23. Both orders together come to **$214.16** before the mechanical assembly or extras. [CNX-283 extensions](https://electricscooterparts.com/throttle-extension-cables.html) start at $7.50 each. Where a CNX-52 mating connector is confirmed, terminate an extension at the board end to keep the original lead intact. Verify the actual connector on the grip before ordering. Match function end to end using continuity with power disconnected.

## Fit before buying metalwork

1. **Copy the riding position.** With the MT-07 parked securely and off, measure grip-center spacing, grip height and reach from the seat, and peg height, spacing and fore/aft offset from the same reference. Note the toe distances to each pedal. Mark those points with tape around a stable chair. Check knee, lever, cable and monitor clearance throughout travel. Leave the motorcycle intact.
2. **Move the bars on a real pivot.** Use 7/8-inch control ends, matching risers, a rigid plate, a supported shaft with bearings and a fixed base. The bearings carry hand loads. Couple the shaft lightly to the sensor underneath. A spring can center the pivot and a damper can resist sudden changes. The sensor only reports angle. It cannot apply torque. Start with passive return, cover pinch points and test the mount unloaded. No powered feedback in this version.
3. **Match the range.** For a 1:1 coupling to the 60° sensor, use a provisional ±25° mechanical stop with the sensor centered. This leaves about 5° margin at each end. The sensor has no stops. If more travel is needed, change the linkage or choose a wider sensor before ordering. Have someone solder and strain-relieve its three leads if needed.
4. **Check the levers.** Use left and right cable levers with bar clamps, adjusters, outer housings and compatible barrel ends. Measure cable pull against the sensor stroke before buying a pair. Try one assembly first. Provide independent return resistance and stops so the sensor does not take the lever load. A spring or elastomer can give the brake a firmer feel. These early brakes measure displacement. Force sensing and hydraulic hardware can wait.
5. **Build a separate foot platform.** Give both feet fixed rests. A left rocker lifts into one switch and presses into the other. Both switches open in the center. Keep foot loads off the switch cases with travel stops. A held direction sends one request until the lever returns. Simultaneous directions should be flagged. Neutral selection belongs to the gearbox policy. Keep the right pedal analog so partial braking and combined braking can be measured.

## First power-up

- Use the [board wiring guide](https://leobodnar.com/products/BU0836X/BU0836X.pdf). Unplug USB before changing wiring. Keep the bench independent of any motorcycle harness, battery or motor. Use the specified 5 V, signal and ground terminals for each axis. Verify pin functions from the specific sensor sheet. Before connecting several devices, verify the available current budget with the supplier.
- Start with only the Adafruit knob. Its red lead goes to +5 V, black to ground and white to the selected axis input. Check the wiring and exposed strands before connecting USB. In Windows, open `joy.cpl`, select BU0836X and open Properties. Confirm a smooth sweep and stable readings at both ends.
- Unplug, connect each switch between its button input and ground, then reconnect and test each separately. Log the two button numbers. Add one analog control per power cycle. The board detects connected axes at power-up. Recheck the mapping after the final harness is attached.
- Record left, center and right for steering and both endpoints for each other control. Test the released state repeatedly. Hold the clutch, turn the grip and press both brakes together. Look for unwanted movement on other axes. Stop if a control sticks, reverses unexpectedly or affects a different control.

## Software work before delivery

The [current input adapter](ARCHITECTURE.md#rider-commands) has throttle, brake and steering inputs. Generic joystick support, a manual clutch and shift events are pending. No hardware is needed for the first three checks.

1. **M03 command tests.** Use scripted inputs for five axes and ordered shift and starter presses. Check fast taps, holds, simultaneous brakes and a partially pulled clutch at 30, 60 and 120 Hz. Require one event per press even on frames with zero or many simulation steps. Receiving a shift request is separate from executing a gear change.
2. **Calibration and diagnostics.** Build an isolated input monitor for raw readings, calibrated values, event counts, source age and device state. Check offset, inversion, noisy center, clipping and invalid ranges. Preserve steering degrees separately from assisted intent. Store calibration independently of bike presets.
3. **Loss and recovery.** Inject stale data, unplug, focus loss, pause and reset. Require drive inhibition, no queued shift and deliberate rearm after released controls. A missing clutch must never be interpreted as engaging the drivetrain.
4. **Windows integration.** Evaluate the bundled GameInput Windows plugin using [Epic's controller settings](https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/GameInputBase/UGameInputDeveloperSettings). The local UE 5.9 install flags this backend as beta and the older RawInput plugin as deprecated. Keep the adapter replaceable. Verify the board's identity, axis order, event delivery, latency and disconnect behavior on actual hardware before connecting the ride. Keyboard and gamepad must remain usable.

The first working hardware milestone is watching all five independent readings and both shift events in the monitor. The later [H01 checks](BACKLOG.md#later-work) still require a mounted rig and recorded tests.
