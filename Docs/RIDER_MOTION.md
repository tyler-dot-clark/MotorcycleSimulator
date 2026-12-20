# Helmet response on the manual County bike

The original camera followed the bike's seat, lean and wheel lift. On a smooth straight those cues approach the same pose at 20 and 100 mph. The new camera adds a rider's response to changing forces and steady airflow. These are provisional presentation estimates. They have no influence on tire load, control input, chassis motion or audio.

## Signal path

1. [AssistedRide](../Source/MotorcycleSimulator/AssistedRide.cpp) samples completed coupled County steps at 120 Hz. [RiderMotion](../Source/MotorcycleSimulator/RiderMotion.cpp) reads the existing wheel and balance states. Time discarded by the simulation clock never enters the filters.
2. Six critically damped springs follow their targets. For error e, velocity u, angular frequency w = 2πf and duration t, set d = (u + we)t. The new error is (e + d) exp(−wt) and the new velocity is (u − wd) exp(−wt). This is the exact fixed-target step. Clamp targets and positions and cancel outward velocity at a limit.
3. [MotorcyclePawn](../Source/MotorcycleSimulator/MotorcyclePawn.cpp) applies the offsets in the helmet frame before the original pitch arc. Existing reach, height, FOV and roll preferences bound the additions. Manual look retains its original yaw and pitch inputs. Rear look fades the offsets out. Exterior and crash cameras keep their own framing.

Use `-OriginalRiderExperience` to bypass the response. Reset clears spring positions, rates, gust distance and derivative history. Free flight holds the last offsets. An uninitialized chassis or loss of both supports invalidates the derivative sample so the next supported step cannot read a spurious impact across the gap.

## Physical reasoning and tuning

The constants in `RiderMotionTuning` are internal. All values below describe the default response before helmet limits.

| Cue | Driver and interpretation | Tuning and bound |
| --- | --- | --- |
| Fore/aft | Signed wheel-solver acceleration plus 24% of the existing transient torso lag. This covers throttle closure, engine braking, brake force and interrupted drive without a scripted kick. Deliberate weight shift remains at the original anchor. | 0.32 cm per m/s², 2.45 Hz, ±8 cm |
| Nod | Acceleration tips the gaze up, braking tips it down. A pitch-rate term partially resists abrupt rotation during front lift and landing. | 3.6 Hz, ±1.55° |
| Height | Vertical acceleration deflects the head opposite the sprung chassis. Remove the preceding longitudinal acceleration times the current slope sine, the same term added by StepCoupled. The slope comes from the front and rear world heights after removing their offsets from the road tangent. A steady grade produces no inertial kick. | 72% of residual acceleration divided by w², 4.2 Hz, ±2.4 cm |
| Side and roll | Side velocity change plus forward speed times yaw rate, corrected for the solver's side gravity. Project across the banked torso with gravity. Side load falls toward zero in a coordinated turn. Roll rate briefly opposes the camera arc. | 3.6 Hz, ±2.6 cm and ±0.75°. Zero roll preference keeps the horizon level. |
| Airflow | Squared speed above 8 m/s increases setback and tuck through 46 m/s. Smooth deterministic gusts vary with distance at 4, 8 and 12 m scales. No idle vibration. | 3.7 cm setback, 1.25 cm tuck and 0.48 cm gust gain, within the spring bounds |
| Field of view | Smooth speed ramp from 8 to 50 m/s. No acceleration pulse, blur or optical overlay. | 2 Hz, up to +3.2° within 115° total |

## Comparison criteria

These are calculated steady targets on level ground with zero acceleration. Actual moving views also contain the chassis, rider and surface responses. See the [development log](DEVELOPMENT_LOG.md) for measured evidence.

| mph | Air setback in cm | Added horizontal FOV |
| ---: | ---: | ---: |
| 0–5 | 0 | 0° |
| 20 | 0.03 | 0.005° |
| 30 | 0.21 | 0.15° |
| 50 | 0.79 | 0.87° |
| 80 | 2.19 | 2.35° |
| 100 | 3.49 | 3.06° |

At 30 mph, compare held speed, drive and braking. Only drive should press the head farther back and only braking should bring it forward. Check bounded return after a shift and touchdown, identical output at matching completed steps across render rates, quiet idle, unchanged rear look and absence of stale offsets after travel. Check the center road, instrument and both mirrors in moving footage. Subjective comfort and speed perception require rider review.
