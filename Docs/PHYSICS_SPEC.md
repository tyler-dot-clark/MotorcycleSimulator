# Physics specification

**Sprint 23 crash weight** · [Current local contact limits](CRASH_WEIGHT.md) apply only to the transferred body. The normal ride model, gravity, 183 kg motorcycle plus configured rider, step rate, chassis inertia, engine and friction tuning are unchanged.

## Rider perception

The [helmet spring model](RIDER_MOTION.md) observes the completed coupled step. Its displacement, attitude, pressure and vibration are presentation estimates. None feeds back into the rider's mass distribution, grip, drivetrain, steering or suspension. The [crash study](CRASH_PHYSICS_REVIEW.md) describes the earlier baseline. See the [R03b review](CRASH_R03B.md) for the current implementation.

## Motor Works reference surfaces

The [yard](MOTOR_WORKS.md) reuses the coupled County model. Sample the projected front and rear patches independently. Asphalt grip factor is 1.0, loose gravel 0.66 and grass 0.40. The shoulder eases into grass. On the rise the derivative of the longitudinal profile supplies the normal and the projected slope for gravity. The level pad intentionally omits road roughness. Those are simulator inputs. A braking result here cannot establish tire friction or stopping distance for a real motorcycle.

## Sprint 23 · Live County motion

This section supersedes the road boundary, unsupported timeout and fall-stop descriptions below for the default coupled manual County ride. Historical tests and selectors retain their original models. All constants here are provisional.

- **Support.** The two wheel centers are 1.40 m apart along the pitched heading. A vertical probe returns the road patch, apron, junction, exposed strip or rendered terrain triangle in metres. A wheel needs a solid sample within 0.25 m of its nominal deck height, then a positive suspension load. The 5.38 m navigation margin has no physical edge. Avoid attaching to a deck from more than 0.35 m below. Deep water and the terrain limits are explicit exceptional states.
- **Tires.** Keep the 120 Hz coupled normal loads, longitudinal force and remaining lateral budget. Retain the dry patch, shoulder and turf multipliers of 1, 0.66 and 0.40 with the existing loose-grip adjustment. The road gradient and rolling resistance act along the bike. On loose ground project gravity along local right using the average contact normal. At walking speed and in reverse, the existing constraint suppresses lateral drift. When actual lean exceeds remaining lateral capacity, reduce artificial rider support progressively over excess tangent 0.01–0.14 and 2–5 m/s. Surface type alone never commits a fall.
- **Transfer.** Retain the supported roll, pitch and grip limits. Recover the loaded hub positions, rounded tread and suspension travel before switching ownership. Use the same swept spheres in rolling and free motion. A shallow scrape projects away incoming speed. An approaching part above 2.25 m/s, or above 1 m/s with over 27° lean, can commit a collision. Keep the unswept time and avoid charging another gravity step on transfer.
- **Body.** [The contact model](CRASH_BODY.md) uses combined mass at 0.57 m, moments per mass 0.19/0.25/0.50 m², 38 probes, rotor momentum, part and material friction, load-dependent rolling loss and bounded swept contacts. The bank and river use the existing terrain triangles. Gravity, immersion, corrections, contact and damping are accounted separately. The sprung pose is held during rigid motion.
- **Landing and rest.** Tire-only recontact under 4.5 m/s closing speed and 4 rad/s angular speed, sufficiently aligned with the local surface, can restore riding. [Crash ignition](CRASH_ENGINE.md) disconnects drive immediately and advances the crank independently through rest. Recoverable flight retains the previous shaft hold. Sleep requires continuous support for 0.45 s, slope held by friction, speed under 0.07 m/s and rotation under 0.15 rad/s. No slide timer, automatic recovery or simulation during menus. Deep water requires submerged rest on real support. The last valid underwater pose remains published. Invalid state and boundary exits quarantine motion. The model cannot estimate injury or safe real-world limits.

**Status — provisional.** The default assisted ride previews the 2019 MT-07. [LegacyRide.cmd](../Tools/Presets/LegacyRide.cmd) selects the original scalar approximation. The neutral engine uses [2019 MT-07 reference data](MT07_REFERENCE.md). No model has independent physical validation.

## Time and practice scoring

The ride and development neutral bench share FSimulationClock. Convert each positive finite Unreal game delta (up to one day, reject larger corrupt inputs) into 120 Hz intervals plus the prior fractional step. Snap within 1e-11 of an integer. Carry only the fraction. Execute at most eight, discard whole excess, and charge any unused tail on early exit to discarded time. No later repayment or extrapolated score. Requested = executed + discarded. Delivered game delta equals completed plus discarded seconds plus fractional residue and fractional seconds retired on recovery, within rounding. A capped frame requests more than eight steps. Keep total, maximum frame, current and longest capped run, and phase counters. Frames entering before 240 completed steps count as startup, later frames as warm. Phase totals share the same remainder.

Menus freeze mechanics and break cap streaks. Reset and recovery clear the remainder and actuator state without erasing session diagnostics. Off-route motion waits for recovery. Monotonic pawn tick intervals exclude pauses and are measured separately from delivered game time. Fixed-rate regression intentionally accelerates or slows the game relative to host wall time. EndPlay logs Timing20. Engine audio, camera, frame FPS and USB signal filters do not advance mechanics. F3 brake history still samples every four completed ride steps.

Practice uses ground-plane centimetres. Cross the right then left gate in the marked forward directions with positive speed, interpolating transverse position at the plane, including both edges. After the second crossing require 60 consecutive steps below 0.2 m/s both along the body and by swept displacement. The center determines hit or miss. Interrupt incomplete attempts on invalid input, loss of support, collision, fall, discontinuity or reset. Menu time earns no credit. The neutral gate on resumption can interrupt an unfinished attempt.

## County roads

### Sprint 19 · Signed motion and coupled chassis

Default Flint County manual rides use the following changes to the earlier road model. [CountyRoad18.cmd](../Tools/Presets/CountyRoad18.cmd) selects the two independent sprung points and assisted hill hold from Sprint 18. [CountyClassicDynamics.cmd](../Tools/Presets/CountyClassicDynamics.cmd) selects Sprint 17. All three share the same roads and setup file.

**Gravity and parking.** The body and both wheels use signed forward velocity. Positive grade means facing uphill. The chassis momentum step includes −mg sin θ even from rest. Rolling, coast and aerodynamic losses shrink speed toward zero in the direction of motion. They cannot reverse it. Rolling resistance can hold a very shallow slope. The bike starts parked after spawn or recovery. Clutch or brake use releases parking. With an open clutch or neutral, a slope can then move the bike in either direction. A stall still disconnects the motor. There is no compression parking lock. Lost control disconnects drive and resets rider intent. At rest it parks the bike. While moving, coasting and fresh braking remain possible. The drive rearm and clutch interlocks still apply.

For each candidate chassis velocity calculate tire impulse at a locked wheel, subtract it from free wheel angular momentum and limit the residual brake impulse in either direction. Below 0.03 m/s intersect each tire's friction bound with the brake range that stops wheel rotation, including the current clutch impulse. Hold only when their sum can arrest the chassis against gravity. Re-evaluate every step. Backward travel uses low-speed steering geometry with signed speed and the same swept collision, road support and recovery rules. Yaw follows v tan(δ)/L with two supported ends. This simplified backing model has no validated high-speed reverse handling.

**Chassis.** Advance a common heave and pitch state with eight symplectic substeps per 120 Hz step. The provisional moment of inertia is mass × (0.50 m)². Positive pitch raises the nose relative to the deck. For an axle at signed distance x from the center of mass and nominal height h, the contact arm is x cos θ + h sin θ. The spring sees road displacement minus heave, h(1 − cos θ) and x sin θ. Use static preload, linear spring, asymmetric damping and 1.2×10⁷ N/m² quadratic bump resistance beyond 50 mm. Ground travel is interpolated over the step. Vertical speed is carried in world space with a correction for acceleration along a fixed grade. Clamp each normal force to [0, 12 times static load] and display at most 65 mm compression. Full droop is the lesser of sag and 65 mm. Beyond it the gap can grow with pitch. Allow free rotation and zero tire force on a lifted wheel. The same spring and damper resolve touchdown.

Pitch torque sums the axle normal moments, the previous tire forces acting below the center of mass and the previous change of wheel angular momentum per second. Remove excess forward force discarded by the acceleration limit. Drag acts through the center. Prescribed pitch limits of +50° and −40° end the attempt until recovery. The upright collision proxy still follows the deck. This omits unsprung masses, explicit chain and swingarm forces, rider joints, crank gyroscopic moments and body impacts. Fork graphics have a 12 cm guard at extreme attitudes. The camera follows the chassis position while its gaze follows 42% of pitch.

**Rider and grip.** U and J move the rider's contribution to the mass distribution by up to 0.24 m forward and rearward with a 0.18 s time constant. A separate 0.36 s bracing filter and 0.065 s response approximate torso lag. Multiply filtered minus current acceleration by 0.019 s², increasing to 0.027 s² under forward drive to represent a less braced torso. The increase uses the product of smooth steps over 1.5–4 m/s forward and 0–5 m/s² acceleration. Limit displacement to ±0.17 m and ±0.30 m including requested shift. Recompute normal moment arms, lateral moment arms and reference tire loads while preserving spring preload. No key sets chassis angle or lift.

On the rear tire only, define d as the product of smooth steps over 1.5–4 m/s forward and 0.66–1.00 raw road grip. For positive tread slip scale the longitudinal force limit by A = 1 + 0.08d and compress the slip axis by K = 1 + 0.50d. This multiplies initial stiffness by A × K and moves the peak from 19% to 19% / K. For braking or the front tire use A = K = 1. With budget B, enforce (Fx / A)² + Fy² ≤ B², including in steering and reported usage. The change gives more drive on dry pavement without increasing the lateral or braking limit.

Filter longitudinal slip for the friction envelope with gain 1 − exp(−Δt max(|v|, 4 m/s)/0.38 m). Between the applicable peak slip magnitude and either lock at −100% or spin at +120%, blend grip down toward the F2 sliding value. Clear memory at rest or contact loss. F3 reports instantaneous slip. SPIN requires contact, nonnegative forward speed, tread overspeed above 0.5 m/s and both instantaneous and filtered slip above the positive peak. The implicit contact impulse still opposes current slip. These empirical constants control how much drive reaches the road before grip falls. Lift and spin can occur together. Handling and release thresholds are sensitive to grip, clutch timing, the acceleration limit and mass distribution. No independent validation of the real motorcycle is implied.

### Sprint 18 comparison

Sprint 18 applies to County balance rides. [CountyClassicDynamics.cmd](../Tools/Presets/CountyClassicDynamics.cmd) retains the earlier [Valley grade model](#valley-grades) on the same roads. Both keep the 120 Hz step, stationary hold and route constraints. The 199 m high point and peak 10.9% absolute grade are fictional. Distance labels measure plan length. The movement origin follows the deck and pitch uses the heading component along the local rise. Road ends flatten before the last 18 m. Junctions and parking aprons are level.

A proposed move must remain on the active pavement or connect through a junction. Road travel is limited to 5.38 m from the centerline inside a 5.5 m support ribbon. Each signed apron extends to 32.75 m of permitted offset. Rail sweeps can stop the body sooner. Height continuity rejects candidates over 1.5 m away vertically. Recovery recenters to a 1.95 m offset in the last valid direction, at least 23 m from a node. Leaving the modeled area triggers an artificial stop. These boundaries are gameplay decisions without real-world validation.

### Independent patches and suspension

1. Two Chaos queries check for the supporting ribbon ±0.70 m from the center. Each end samples a perpendicular road cross section near the active station. Interpolate height cubically to avoid discrete velocity steps at knots. World-space waves are sampled again when the rear wheel reaches the same place. Nominal maximum amplitudes are 0.75 mm on pavement, 3 mm on gravel and 5 mm on turf at factory roughness. This signal represents unresolved road texture. The drawn deck stays unchanged.
2. The shoulder drops up to 40 mm. Starting just past the paint, dry grip scales from 1 to 0.66 over 0.30 m, then toward 0.40 across the outer 5.0–5.5 m band. Surface labels describe the dominant blend. Only part of the turf band is reachable with the midpoint. Bridge decks, town roads, mouths and apron areas retain pavement grip. Graphics quality never changes friction. These synthetic materials do not model water, surface temperature or tire pressure.
3. Represent chassis heave and pitch using two independently sprung points with masses m times the static weight fractions. Positive travel compresses the spring about sag. At each point subtract mᵢg cos θ and a signed transfer demand from the vertical force balance. The front demand is −(Fₓ front + Fₓ rear)h/L from the previous completed step, the rear demand is opposite. At standstill use mg sin θ for the assisted holding force. Integrate gravity and transfer first. With free compression x and relative compression speed u predicted at that step, the implicit support is (mᵢg cos θ + kx + cu)/(1 + Δt(c + kΔt)/mᵢ). Use c = 2ζ√(kmᵢ), scaled by Rebound when extending. Evaluate the damping direction after the spring-only response. Apply support only over a valid deck and within reach. Clamp from zero to four times static normal load per end.
4. Limit bump travel to 65 mm and extension to the smaller of static sag and 65 mm. Separation past full extension leaves the wheel spinning with no tire force until return. Bound separation to 250 mm and match road velocity at these artificial outer stops. The pitch and heave display is limited to 14° and 30 cm relative to road attitude. Neither the collision box nor the travel path flies freely. The model omits unsprung inertia, coupled rigid-body pitch, swingarm drive geometry, side slope and body-ground contact. Both patches losing support for 24 fixed steps still ends the attempt. Lift is an outcome of the forces and setup. No scripted lift command is provided.

### Contact forces and steering

- Start with the Sprint 05 implicit axle and clutch solve. Rolling resistance follows each load times the existing coefficient multiplied by 1 + 2(1 − surface grip scale). Grip is the setup coefficient times the blended surface factor. For longitudinal slip use max(speed, 0.10 m/s) as the denominator. Keep the original linear slope up to 70% of available impulse. Beyond this knee use one quarter of the slope until the grip limit. Without lateral demand this reaches peak at 19% slip. The previous step's absolute slip blends from peak at 19% toward the sliding fraction by 50%. This is an empirical shape. It has no ABS logic.
- Keep Sprint 06 combined force sharing. At 480 Hz, relax the two side slip angles toward instantaneous slip with gain 1 − exp(−Δt max(v, 8 m/s)/length). Clear the memory on separation and below 0.05 m/s. A quadratic rounds lateral saturation from 85% through 115% of remaining capacity. The force always stays inside the instantaneous budget.
- Trail feedback uses trail × cos(rake) × (front load × sin(lean) − previous lateral force × cos(lean)). Limit the previous force to available side grip, fade in from 0.05 to 2 m/s, remove on loss of front support and cap at ±15 N·m. With full assistance the existing virtual rider compensates 92.5% of this feedback within its 36 N·m limit. A measured bar input bypasses torque steering. These values are simulated moments only.
- From rest uphill, grade opposes clutch push before the front brake reaction. There is still an artificial no-rollback and downhill stationary assist. On a descent below 0.03 m/s candidate speed, with an open clutch, supported patches and at least one stopped wheel, test the available brake and contact impulses against forward momentum including the other wheel's spin. Only settle to zero if the signed allocation can stop both wheels and chassis in that step. Keep stall and restart rules from the manual model.

| F2 Road setting | Factory | Allowed range |
| --- | ---: | ---: |
| Road texture | 100% | 0–200% |
| Loose surface grip | 100% | 50–130% |
| Rebound damping | 1.10× | 0.6–1.8× |
| Sliding grip | 78% | 55–100% |
| Tire relaxation length | 0.22 m | 0.03–0.45 m |
| Steering trail | 0.09 m | 0.04–0.14 m |
| Rake from vertical | 24.8° | 18–34° |
| Steering inertia | 0.14 kg·m² | 0.08–0.26 kg·m² |

All are provisional estimates. F2 converts lengths and inertia to US display units. Adjust physical parameters while stationary. Live parameter changes need not conserve stored energy.

## Valley grades

The Sprint 07 demo samples height along the route and holds it constant across each road section. Grade is the centered rise over 4 m of plan distance. Spawn and recovery align to the tangent. Each 120 Hz manual balance step uses the bike's pitch for longitudinal travel, then projects the new position to the road profile with 96 cm vertical clearance to the body origin. Pitch is atan(grade × heading alignment). The rider still owns yaw and roll. The front and rear probes test a ribbon to 5.5 m either side. Stop beyond 5.3 m lateral offset on land or 4.65 m over water. The shoulders have the same grip as asphalt.

Positive pitch θ adds mg sin θ to the longitudinal resistance. Supported normal weight scales by cos θ. The transfer demand uses longitudinal acceleration plus g sin θ. With zero forward speed, suppress downhill drive until a launch. Speed remains nonnegative, with no reverse rolling or side drift due to gravity. These are artificial assists. There is no camber, crest lift, grade-dependent engine calibration, independent vertical rigid body motion or validation against a real hill. The flat comparison routes use zero pitch.

The County hill checks exposed a downhill creep with both wheels stopped. On a descent below 0.03 m/s candidate speed, with zero clutch capacity, both patches supported and both wheels stopped, the wheel solver now tests whether the remaining brake torque and tire grip can arrest the free chassis momentum in one step. If so it assigns opposing impulses in proportion to the available brake impulses and settles at zero. The existing artificial stationary hold then takes over. This low-speed rule also applies to Valley. It has no effect on level ground.

## Flint Bend test surface

Use the same selected ride as the parking lot. A seamless horizontal support plane underlies pavement, shoulders and grass. No grade, camber, surface-dependent friction, deck joints, water forces or off-road motion model. A 1.95 m right offset defines the reference line for recovery and pursuit. Course distance follows the sampled centerline, not an odometer or survey.

The existing box sweep blocks on bridge rails and selected solid objects. Other scenery can be crossed. After each movement frame, a centerline offset over 12 m triggers a latched stop, reduced to 4.65 m within 36 m of the river axis in X. Reset clears this inhibit. This artificial boundary clears drive, steering and lean without modeling impact or rider injury. The lap counter allows a local recovery, so it cannot certify a clean run.

## Assisted MT-07 ride

[FMT07Drive](../Source/MotorcycleSimulator/MT07Drive.cpp) computes one forward speed per 1/120 s step for the common assisted sweep. This is a provisional locked-ratio approximation of the [reference motorcycle](MT07_REFERENCE.md). The neutral engine shares its torque and drag functions. Its free shaft integrator runs only on the bench.

- **Load.** Use curb mass 183 kg plus 82 kg rider including gear by default. Estimate 12 kg equivalent rotating wheel mass, 0.31 m rear rolling radius, 92% drive efficiency, 0.015 rolling resistance, 1.225 kg/m³ air density and 0.48 m² drag area. Level surface, no wind. No tire slip, pitch or wheelies.
- **Launch.** Select first at rest. With throttle u, use the larger of road-derived RPM and 1350 + 1450u. This artificial slipping launch prevents stalling and creep. Fade closed-throttle drag and reflected inertia from zero to full as wheel-driven crank RPM rises from 1350 to 2350. The idle helper on the neutral bench does not propel the bike. When wheel-derived speed is below 1,450 RPM and the assisted throttle request is zero, the displayed crank follows the free idle model subject to the wheel RPM floor. This branch leaves the assisted wheel force unchanged.
- **Drive.** Let k equal primary × selected gear × final divided by rear radius. Locked crank speed is k × road speed in rad/s. Drive force equals k times net crank torque, multiplied by efficiency for drive or divided by it for overrun. Blend between negative drag and the scaled full-load curve. Subtract rolling and aerodynamic forces, then divide by total mass including wheels and coupled shaft inertia J × k². Extra coast deceleration fades with throttle. Clamp speed at zero.
- **Shift assist.** Select the next gear at 9000 RPM and the previous below 3500. Remove drive and reflected shaft inertia for 12 steps while interpolating displayed RPM to the new ratio. Keep road speed continuous. Apply the provisional 10000/9800 cut and recovery rule. On contact stop or missing support restore first gear and idle. Block drive after impact until R resets the bike. Clutch and shift requests are monitored only. Stall and shift energy accounting remain open.
- **Input inhibition.** K, a rejected input or loss of control removes drive, engine drag and reflected crank inertia while coasting. Rolling resistance, drag and fresh brake levels still apply on the MT-07. The display retains the automatic RPM estimate. This is an artificial disconnect. No ignition, stall, cranking or manual clutch dynamics are implied. The neutral bench keeps running at zero throttle while locked.
- **Braking and practice limits.** Both brake requests suppress throttle. Front and rear add 6.2 and 3.2 m/s² respectively at full application, before resistance and engine drag. These values are estimates. Limit net acceleration to 9 m/s² and speed to 63 m/s. Reducing a speed ceiling while moving caps the next speed at the larger of that ceiling and previous speed minus acceleration limit × step. The ceiling is a software guard, not a prediction of top speed.
- **Tuning.** MT-07 ranges replace the legacy acceleration and speed settings with limits of 0.1–12 m/s² and 1–64 m/s. Replace taper with rider load 40–160 kg displayed in pounds and drive scale 50–120%. Extra coast defaults to zero. Brake, steering, balance, camera and throttle ramp ranges are shared.

### MT-07 steering assist

[AssistedSteering.cpp](../Source/MotorcycleSimulator/AssistedSteering.cpp) treats keyboard and gamepad steering as signed intent. This provisional controller models no steering torque, self-aligning tire forces or countersteering.

- At speed v in m/s, set x = max(0, v − 3.6) / fade range and travel factor g = 1 / √(1 + x²). The fade range defaults to 5 m/s, adjustable from 1 to 20. This keeps full travel up to about 8 mph and softens it progressively above that.
- Use a critically damped second-order response at 120 Hz. Turn-in rate is response × (0.5 + 0.75g), return rate is independent. Response defaults to 5/s and return to 4/s, both bounded to 0.5–30/s. Angular frequency is 4.743864518 times the selected rate so a step from rest covers 95% of the distance in the reciprocal of that rate. Limit velocity to approach the target without crossing it, and settle residuals below 0.00001. Low-speed 95% times are about 0.16 s in and 0.25 s back.
- Multiply the filtered position by g for visible bar travel and steering effort. Multiply that effort by min(v × (1 + boost × g) / base radius, yaw limit in rad/s) for heading rate. Parking boost defaults to 25%, adjustable from 0 to 60%. With a 6 m base radius, the factory low-speed radius becomes 4.8 m. The lean target uses the resulting yaw rate. Changing the visual handlebar angle has no effect on heading.

## Legacy ride and shared movement

UAssistedRide integrates forward-only scalar speed in m/s and heading on the game thread. It converts distance to cm at the Unreal movement boundary and speed to km/h by multiplying by 3.6. +X is forward, +Y is right and positive steering turns right. All angular rates are in radians/s before conversion to Unreal degrees. The default dynamics live in AssistedRide.h. [F2 tuning](../README.md) overrides instance values without changing the factory tune.

| Operation | Default and assumptions |
| --- | --- |
| Time | One validated snapshot per game frame. The [shared clock](#time-and-practice-scoring) advances digital inputs and mechanics together. |
| Support | A center visibility trace each frame reaches 5 cm below the box. Missing support sets speed to zero. Height is fixed on this flat course. No slope, suspension or airborne motion. |
| Drive | Full request gives 3.6 m/s². Acceleration tapers linearly over the final 20% toward 14 m/s (50.4 km/h). Releasing drive coasts at 0.45 m/s² after the throttle ramp ends. |
| Braking | Front and rear request up to 4.5 and 2.8 m/s² independently. Any braking overrides drive and coast. Sum the two decelerations and stop at zero without reversing. No axle load transfer, slip, tire forces, engine, clutch or transmission. |
| Legacy steering | Full steering gives a 6 m radius until the yaw rate reaches 48°/s at about 18.1 km/h. Above that, the radius grows to about 16.7 m at top speed. Scale that bounded yaw rate by signed steer. Integrate distance using midpoint heading. No pivoting at rest or lateral slip. Bars rotate visually up to 12°. |
| Balance | Lock collision roll and pitch upright. Visual lean target is atan(speed × signed yaw rate in rad/s / 9.81), in degrees, limited to ±18°. Interpolate toward it at 9/s. The helmet follows the lean with 35% roll. No balance torques, countersteering, falls or rider mass. |
| Contact | An upright 202 × 74 × 188 cm box with 2 cm floor clearance sweeps through the Chaos scene. Check final rotated overlap when steering. A blocking hit stops drive motion, with no bounce, sliding, damage or automatic recovery. Reset if stuck. The procedural wheels spin according to travel and their nominal radii. |

This deliberately replaces the proposed 260 kg dynamic chassis with a kinematic collision shape. The movement component owns motion exclusively. The box never simulates a second motion path. Assist is always enabled and shown on the display. The [development log](DEVELOPMENT_LOG.md) records software tests.

## Legacy in-game adjustment limits

The HUD and cockpit round km/h divided by 1.609344 to the nearest whole mph. The tuning panel also shows mph. Divide metres and m/s² by 0.3048 to get feet and ft/s². Divide centimetres by 2.54 for inches. These conversions leave the solver, scoring and stored preset units unchanged.

These are software bounds for experiments. Extreme combinations can leave too little room to stop or turn within this lot. Use R to return to spawn and F2 to revert. The PL thresholds apply to the factory bike only.

| Page | Editable ranges in stored units |
| --- | --- |
| Drive & brakes | Acceleration 0.1–8 m/s², top speed 3.6–108 km/h, throttle response 0.5–30 units/s, power taper 5–80% of maximum speed, coast drag 0–3 m/s², front and rear brakes each 0.1–10 m/s². |
| Handling | Radius 2–30 m, maximum turn rate 10–90°/s, steering response 0.5–30 units/s, visual lean 0–25°, lean response 1–20/s and visual bar travel 0–30°. |
| Helmet | Horizontal field 65–115°, height 115–185 cm, forward offset −65–0 cm, pitch −30–0°, roll coupling 0–100%, side look 0–110°, vertical look 0–45° and look response 1–20/s. |

Lowering the speed setting during a ride preserves current speed while paused. On resume the brakes or coast act normally. With drive requested above the new limit the solver reduces speed at the configured acceleration magnitude until it reaches the limit. The last drive step is bounded to prevent overshoot when using a short taper. Balance stays active for every preset.

## Neutral engine · mt07-us-2019-v2

**Implemented in Sprint 02.** The [reference bike](MT07_REFERENCE.md) provides two full-throttle crank targets and a warm idle range. Integrate forward at 1/120 s with positive load resisting the shaft. Use pre-step RPM for torque and cut decisions. Report end-of-step RPM as 30ω/π. The clock consumes at most eight steps per frame, discards and counts excess whole steps and carries the fraction. Reset clears the clock and restores idle.

| Term | Default, bounds and assumptions |
| --- | --- |
| Inertia J | 0.055 kg·m² estimated for faster response, allowed 0.02–2. Reset speed 1350 RPM, allowed 500–3000. |
| Drive | Linear interpolation of full-throttle net crank torque T(RPM) from EngineModel.cpp, scaled by configured peak / 68 N·m (peak range 1–100 N·m). Set drive = u × (T + drag) with throttle u in [0,1]. Subtract drag once in the update. At full throttle without external load or cut, net torque equals T. Partial throttle blends toward closed-throttle drag plus idle assistance. |
| Drag and idle | Drag = 5 + 0.002 × RPM in N·m. Idle helper = (1 − u) × clamp(drag at target + 0.02 × (target RPM − RPM) + ripple, 0, 20) N·m. This artificial controller can restore idle from rest. The neutral bench has no stalling or starter. |
| Limiter | Cut drive and idle at or above 10000 RPM. Resume at or below 9800. The recovery band sets a provisional cadence. Cut setting 4000–16000, resume strictly between idle and cut. One integration step can cross a threshold. |
| Load | Clamp to ±100 N·m. S applies +2 N·m (1.48 lb-ft). Negative values add torque in the isolated analytical test. Wheel torque is always zero by construction. |
| Update | Δω = (drive + idle − drag − load) × Δt / J. Limit shaft speed to 0–20000 RPM as a numerical guard. Trace saturation separately from limiter cuts. Invalid settings or nonfinite inputs leave the last sample intact. The live adapter resets and requires neutral on a rejected step. |

**Idle variation.** Add a deterministic sum of torque sines with amplitudes 0.32, 1.58, 1.34 and 0.95 N·m at 0.53, 1.67, 3.79 and 6.23 Hz respectively. Phase starts at zero at reset and after manual cranking, repeating every 100 simulated seconds. Multiply by clamp(1 − 10u, 0, 1) and fade from full strength at 50 RPM error to zero at 100 RPM error. Apply before the idle helper clamp. These values provide perceptible variation around warm idle. They are independent of the audio synthesis and have no measured combustion calibration.

For the analytical check disable drive, drag, idle and limiter and apply external torque to the same integrator. The [test plan](TEST_PLAN.md#mechanical-simulation) defines the independent arithmetic checks and idle tolerance.

## Manual MT-07 · mt07-manual-2

[FManualDrive](../Source/MotorcycleSimulator/ManualDrive.cpp) is a provisional forward-only, straight-line drivetrain with an ideal rolling constraint. It feeds the existing steering, balance and collision assists. The [reference](MT07_REFERENCE.md) supplies curb mass and stock ratios. MT07Reference.h shares these and the estimated resistance, inertia-equivalent mass, radius and efficiency with the assisted ride. The manual model has no automatic launch or shift. The manual ride spawns in neutral at zero RPM. Repositioning while parked, killed or cranking leaves the engine off. Recovery from a running or stalled state resets to neutral at 1,350 RPM as a practice assist. The starter goes directly to warm idle without a temperature model.

### One 1/120 s step

1. Consume edges in order. Below 2 m/s include neutral between first and second. Otherwise skip neutral. From neutral down selects first and up selects second. Reject end stops, an active shift, cranking, insufficient pull or a target above 10,000 road-derived RPM. Select the new ratio immediately, then interrupt coupling for 12 steps including the selection. This simplified policy has no half-click, dog contact, shift shock or clutchless shift.
2. When running, compute the neutral model's drive, idle helper, drag and hysteretic cut from the prior RPM. If the preceding step was locked, use 9,900 RPM for recovery to shorten the cut against the reflected mass. Count each transition into cut once. Keep drag active and allow RPM to fall through the solved torques. Scale net full-load torque by the ride's drive scale. Remove drive on invalid commands. Integrate free crank speed w with inertia J = 0.055 kg·m². A stall requires 12 consecutive steps below the stall threshold. It stops the crank and opens the drive. K stops without the dwell. I in neutral or with sufficient pull cranks from rest for 36 steps, applying drag compensation and a constant helper torque to reach idle. Aborting the pull in gear cancels starting. No battery, bump start or engine compression model.
3. Let M = 183 kg + rider + 12 kg equivalent wheel inertia. Opposing brake demands at each wheel are M × 0.31 m × brake setting × input. Apply both alongside drive. Free road speed v subtracts brake force, rolling and aerodynamic resistance and optional closed-throttle coast. Zero speed is a one-way constraint. Brake torque readouts are demands at rest, with zero work while held.
4. Let k be total reduction / 0.31 m. Scale wheel force per crank torque by q = 0.92k for drive or k / 0.92 for overrun. Use the sign of free crank speed minus constrained wheel-equivalent speed. Solve for synchronizing impulse (w − kv)/(1/J + kq/M). Bound the locked candidate road speed by zero, acceleration and speed limits. Reconstruct required crank impulse J × (w − k × candidate). Clamp to ±capacity × dt. Subtract the actual impulse / J from w and add impulse × q/M to v, respecting the same road limits. Free speed crossing zero under braking cannot drag the bike backwards. No speed jump is imposed by the new gear itself.
5. Capacity is zero in neutral, during shifts or cranking, with the engine off, with invalid controls, or pending deliberate clutch reconnection. Otherwise use peak × clamp((bite − pull)/(bite − full), 0, 1)². A nonzero capacity can lock even partway through lever travel when demand is low. Positive clutch torque drives the rear wheel. Negative torque gives engine braking. A pull at least max(80%, bite) permits shifting, starting in gear and reconnection. A separate I press after a kill rearms the controls before any starter command.
6. The development trace records slip work from impulse times mean relative speed during the coupling solve. It records brake work using average speed with a shortened final stop step, kinetic energy including crank inertia, and the road speed cap correction. These are diagnostic estimates. External torques, helper and constraint work, numerical integration, the final stall clamp and collision resets preclude interpreting these traces as a closed energy budget.

### Manual F2 ranges

First bite defaults to 75% pull (50–95%), full capacity at 25% (5–45%), crank-equivalent capacity 100 N·m (50–160, displayed in lb-ft), stall threshold 700 RPM (400–1,000), digital release 1.2 s (0.08–4) and gain 45% (0–100%). The model uses the assisted MT-07 rider, brake, coast, torque scale and practice limit settings as independent manual defaults. Digital pull takes 75 ms for full travel (class default range 0.07–1 s, separate from F2). The keyboard T shortcut requests 25% and X holds release. Physical clutch travel bypasses those digital lever aids. No sensor or friction calibration is implied.

## Wheel dynamics

Sprint 05 D01 uses the manual engine, gears, controls and 120 Hz clock above. [WheelDynamics.cpp](../Source/MotorcycleSimulator/WheelDynamics.cpp) replaces the ideal rolling constraint. All quantities below are provisional. The [reference](MT07_REFERENCE.md) supplies gearing, 183 kg curb mass, wheelbase and tire sizes. Loaded radii, spring response, grip, inertia and center of mass need independent measurement. The wheel solver has no battery, temperature, ABS, traction control or fall model.

| F2 setting | Factory | Bounds in solver units |
| --- | --- | --- |
| Uniform peak friction coefficient | 1.05 | 0.20–1.50 |
| Fraction of weight on front tire at rest | 0.48 | 0.40–0.60 |
| Combined center of mass above plane | 0.60 m | 0.40–0.85 m |
| Front / rear wheel inertia | 0.55 / 0.75 kg m² | 0.30–1.50 / 0.40–2.00 |
| Front / rear equivalent vertical rate at wheel | 25,000 / 35,000 N/m | 15,000–50,000 / 20,000–70,000 |
| Damping ratio for each end | 0.75 | 0.45–1.30 |

### One wheel step

1. Sample flat support at ±0.70 m from the collision center. Mass m is curb plus rider (265 kg by default). The old 12 kg equivalent remains in the conversion from F2 brake and coast settings to demands for compatibility. Only the actual two inertias appear in the wheel solve. Rolling radii are 0.295 m front and 0.310 m rear. Tire angular speed is positive forward.
2. Use the last completed acceleration a for load transfer. Front demand above static load is −m a h / 1.40, bounded to prevent negative target loads. Rear demand has the opposite sign. At each end use the static share of m as sprung mass M, damping c = 2ζ√(kM) and implicit velocity u′ = [M u + dt(demand − k x)] / [M + dt(c + k dt)]. Integrate displacement from loaded sag, limiting compression to 65 mm and extension to the lesser of 65 mm and static sag. Zero the rate at a travel stop. Split the difference of the two spring plus damper forces equally about the static loads and bound to [0, mg]. One supported patch takes the whole load. With no support both forces vanish and the isolated body coasts under drag. This approximates transient pitch and conserves supported weight. There is no vertical or pitch rigid-body integration.
3. For a trial end speed v, signed slip is (rω′ − v) / max(1.5 m/s, incoming speed). Use a linear tire response reaching the available longitudinal force at 10% slip. From 10% to 50% absolute previous slip, a smooth cubic reduces the available coefficient to 85% of peak, held thereafter. The one-step delay keeps the trial solve monotone. Slip can exceed 100% under power. At zero normal load the tire contributes no impulse. At rest allow the front brake to oppose clutch creep within both tire budgets. Static brake hold does no work. No rolling backward.
4. A tire impulse p adds p to body momentum and subtracts rp from wheel angular momentum. Solve the linear slip law implicitly using the end angular velocity, clamp the impulse and enforce a one-way brake stop. Try a locked rear drive using the free crank momentum and reflected inertia, retaining 92% efficiency in the power direction. If the necessary clutch impulse exceeds lever capacity, re-solve using the limited impulse. Locked crank speed equals rear angular speed times total reduction. Downshift protection checks both road and rear wheel speed. Bracket body speed with total available traction and solve longitudinal momentum balance by up to 26 bisections. Keep practice speed and acceleration caps as external constraints. Snap residual speeds below 0.0000001 m/s to zero.
5. Give longitudinal force priority. In Sprint 05 comparison mode request m v × assisted yaw rate laterally, split by static weight. Bound each signed demand to ±√max(0, (μ effective × load)² − longitudinal force²). Sum delivered lateral forces and divide by m v for actual yaw, zero near rest. Apply existing assisted lean and balance. D02 replaces this lateral calculation. A saturated tire can remove turning authority abruptly. F3 grip used is relative to the current sliding or peak budget.
6. Integrate wheel angle with mean angular speed. Trace kinetic energy of crank, wheels and chassis, nonnegative clutch slip estimate, brake work from applied impulse and average wheel speed, and tire loss from longitudinal impulse times end slip velocity. These diagnostics omit suspension energy, solver damping and other losses. They are unsuitable for a closed energy balance. Change physical settings at rest for comparable runs.

## Countersteering and balance

Sprint 06 D02 is an estimated small-angle single-track model on a level plane. All gains, inertias, limits and transition speeds here are provisional design choices. Positive means right for bar angle δ, roll φ, yaw rate r and sideways speed y. Keep D01 longitudinal forces and loads constant for four semi-implicit lateral steps of 1/480 s per wheel step.

1. Let v be forward speed, u = max(1.5, v), p the static front weight fraction and a = 1.4(1−p), b = 1.4p in metres. Slip angles in radians are (vδ − y − ar)/u and (br − y)/u. Each lateral demand is **static** normal load times (cornering gain × slip angle + 0.3φv/u). Use static sag for the linear stiffness reference so a change in pitch does not itself create a large yaw moment. Actual grip still follows the changing vertical load. Neither unsupported wheel contributes force.

   For D02 only, share peak grip before the longitudinal solve. Let F be the current sliding or peak coefficient times actual axle load, X = max(1, |previous longitudinal slip|/0.10) and Y = lateral demand/F from the previous slip angle, current roll and incoming speed. At nonzero speed with support and a previously unlocked wheel, limit longitudinal impulse to dt × F × X/√(X² + Y²). Preserve the original small-slip slope. Freeze this direction across the velocity iterations to keep the solve monotone. A previously locked wheel retains longitudinal priority. Clip final lateral force against √max(0, F² − actual longitudinal force²) at every substep. This is a lagged combined-slip approximation. Hard braking can still lock either end or exhaust the lateral budget.
2. Let A be the sum of lateral forces divided by mass m. Side acceleration is A − vr. Yaw acceleration is (aFfront − bFrear)/(0.50m) with estimated yaw inertia 0.50m kg·m² for m in kg. Below 0.05 m/s on the ground zero yaw rate and lateral speed to hold a stop. The forward solve ignores lateral energy exchange and steering projection. Stored energy and tire loss in the trace cover longitudinal motion only.
3. Roll inertia J = m(h² + 0.19 m²). Grounded roll acceleration is [mh(g sin φ − A cos φ) + support torque]/J minus damping times roll rate. Remove the ground moment and assistance in the air. At 55° absolute roll, 24 unsupported steps or |y| above max(2.5 m/s, 0.42v), end the attempt, clear drive and latch the pose. These cutoffs stand in for tip contact, going airborne or exceeding the small-slip regime. There is no sliding crash, rider body contact or injury model.
4. A keyboard or pad command follows a first-order filter at response/(1 + 0.02v) per second. Use the independent centering rate at release. A smooth cubic blend B from 3 to 7 m/s shifts from direct parking steering to countersteering. Hand torque is filtered intent times the raw torque setting times (1−2B). Passive centering and damping are 20 N·m/rad and 2 N·m·s/rad. Bar inertia is 0.14 kg·m² with ±35° stops. A measured angle directly constrains the bars without hand or steering helper torque.
5. The virtual rider blends parking equilibrium atan(v² tan δparking / (1.4g)) into the signed lean request. Limit magnitude by the lean setting and atan(0.80 × surface grip). Keep instantaneous braking, pitch and slip out of this request. Grip limits the delivered forces separately. The road steering controller uses current lean, lean error, roll rate and yaw feedback. It initially steers opposite the turn and then catches the lean. To catch rear breakaway, subtract the signed slip beyond the rear lateral capacity divided by nominal rear cornering stiffness, including camber. Blend quadratically from 90% to 110% of that threshold. Above the blend use one radian of correction per excess radian. The bar servo uses stiffness 160 and damping 8 in the same units as above. At full assistance it adds the difference between servo torque and hand plus passive torque, limited to ±36 N·m.
6. Support acceleration blends 48 × lean error − 12 × roll rate at walking pace into 0.6 × side acceleration × cos φ − 3 × roll rate + 11 × lean error at speed. Error here is target minus actual roll. With measured bars omit the road lean error term. Clamp to ±16 rad/s² and multiply by J for support torque. The assistance setting scales steering correction and roll support together. These can be large artificial moments. Zero disables both and retains passive damping, grip, stop and fall limits.

| F2 handling | Factory | Bounds |
| --- | --- | --- |
| Balance assist | 100% | 0–100% |
| Lean request | 34° | 10–43° |
| Parking steer | 18° | 8–30° |
| Turn and release response | 5/s each | 2–10/s |
| Raw steering torque | 8 N·m | 2–18 N·m, displayed in lb-ft |
| Tire cornering gain | 11/rad | 7–15/rad |
| Roll damping | 1.8/s | 1–4/s |

### Digital brake defaults

In D02 a full stroke takes 0.45 s to apply (0.10–1.50) and 0.40 s to release (0.08–1.50). Per fixed step move toward the held level by at most 1/120 s divided by the corresponding full-stroke time. The light level is 25% (5–60%). This input aid models no hydraulic delay, brake temperature or ABS. Analog axes bypass it. The virtual rider may continue to request lean beyond sustainable grip. A sudden or sustained high demand can lead to sideslip, corrective steering or a fall. No measured trail-braking reference underlies these tuning choices.

## Further v0.2 validation

**Review criteria.** Keep the current direct drive available. All proposed parameters need units, bounds, provenance and tests. Do not infer inertia, torque curves, gearing, mass or wheel radius from the placeholder mesh or nominal displacement.

- **Engine.** Use angular speed ω in rad/s, inertia J in kg·m² and signed torques in N·m. With positive resisting load, integrate Δω = (drive + idle + starter − drag − load) × Δt / J. Reject nonpositive inertia and nonfinite data. Convert to RPM with 60ω / (2π). Specify idle target, limiter cut and recovery thresholds, stall dwell and restart conditions in the configuration. Label helper torques and numerical clamps in traces.
- **Coupled path.** Define positive reduction as input speed divided by output speed. Compare signed shaft speeds on the same side of the clutch. Bound transmitted torque by lever-dependent capacity. Slip opposes relative motion and dissipates energy. Fully pulled or neutral transmits zero engine torque to the wheel. Model engine braking on overrun. Test locked ratios and losses separately.
- **Braking and load.** Start with straight, level rolling and a declared effective mass and rolling radius. Apply separate opposing front and rear wheel torques with a zero-speed hold rule. Account for drive and brakes together. Trace energy input, stored energy and losses. This provisional constraint cannot establish traction, brake bias limits, load transfer or tire lock behavior.

Use the [mechanics checks](TEST_PLAN.md#mechanical-simulation) as software criteria. Keep a separate evidence record for any comparison to a real motorcycle.

## Later models and evidence

1. **Powertrain refinement.** Source a torque map indexed by RPM and throttle. Use the [stock ratios and mass](MT07_REFERENCE.md) for drivetrain development. Compare loaded launches, shifts, stall and restart against independent data when available.
2. **Tires and suspension.** Compare D01 with measured axle loads, spring travel, slip and braking. Resolve tire relaxation, steering slip angles, camber, vertical travel and lift before trusting combined maneuvers. Keep one force owner per contact.
3. **Steering and falls.** Measure steering effort, steering geometry, roll response and rider mass distribution. Evaluate trail, gyroscopic moments, body motion and real steering feedback against D02. Verify actual ground contact and recovery before adding crash consequences.

For any physical claim identify the reference bike, load, surface, gear, control history and independent measured data. Predeclare tolerances, hold back comparison runs from tuning, log simulated traces and report residuals and uncertainty by condition. Without comparable evidence retain the provisional label. Never use prototype thresholds as real-world riding guidance.
