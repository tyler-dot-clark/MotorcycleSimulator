# Physics specification

**Status — assisted flat-lot prototype.** All gains and limits are provisional. The 450 cc description is a styling reference. No independent motorcycle measurements have been used to tune or validate this model.

## Implemented approximation

UAssistedRide integrates forward-only scalar speed in m/s and heading on the game thread. It converts distance to cm at the Unreal movement boundary and speed to km/h by multiplying by 3.6. +X is forward, +Y is right and positive steering turns right. All angular rates are in radians/s before conversion to Unreal degrees. The default dynamics live in AssistedRide.h. [F2 tuning](../README.md) overrides instance values without changing the factory tune.

| Operation | Default and assumptions |
| --- | --- |
| Time | One clamped input snapshot per game frame. Accumulate 1/120 s steps, at most eight per frame. Retain fractional time and drop excess whole steps on a hitch. Count affected frames and warn once. Input ramps are frame-based. |
| Support | A center visibility trace each frame reaches 5 cm below the box. Missing support sets speed to zero. Height is fixed on this flat course. No slope, suspension or airborne motion. |
| Drive | Full request gives 3.6 m/s². Acceleration tapers linearly over the final 20% toward 14 m/s (50.4 km/h). Releasing drive coasts at 0.45 m/s² after the throttle ramp ends. |
| Braking | Front and rear request up to 4.5 and 2.8 m/s² independently. Any braking overrides drive and coast. Sum the two decelerations and stop at zero without reversing. No axle load transfer, slip, tire forces, engine, clutch or transmission. |
| Steering | Full steering gives a 6 m radius until the yaw rate reaches 48°/s at about 18.1 km/h. Above that, the radius grows to about 16.7 m at top speed. Scale that bounded yaw rate by signed steer. Integrate distance using midpoint heading. No pivoting at rest or lateral slip. Bars rotate visually up to 12°. |
| Balance | Lock collision roll and pitch upright. Visual lean target is atan(speed × signed yaw rate in rad/s / 9.81), in degrees, limited to ±18°. Interpolate toward it at 9/s. The helmet follows the lean with 35% roll. No balance torques, countersteering, falls or rider mass. |
| Contact | An upright 202 × 74 × 188 cm box with 2 cm floor clearance sweeps through the Chaos scene. Check final rotated overlap when steering. A blocking hit stops drive motion, with no bounce, sliding, damage or automatic recovery. Reset if stuck. Wheel rotation uses 32 cm cosmetic radius. |

This deliberately replaces the proposed 260 kg dynamic chassis with a kinematic collision shape. The movement component owns motion exclusively. The box never simulates a second motion path. Assist is always enabled and shown on the display. The [development log](DEVELOPMENT_LOG.md) records software tests.

## In-game adjustment limits

The HUD and cockpit round km/h divided by 1.609344 to the nearest whole mph. The tuning panel also shows mph. Divide metres and m/s² by 0.3048 to get feet and ft/s². Divide centimetres by 2.54 for inches. These conversions leave the solver, scoring and stored preset units unchanged.

These are software bounds for experiments. Extreme combinations can leave too little room to stop or turn within this lot. Use R to return to spawn and F2 to revert. The PL thresholds apply to the factory bike only.

| Page | Editable ranges in stored units |
| --- | --- |
| Drive & brakes | Acceleration 0.1–8 m/s², top speed 3.6–108 km/h, throttle response 0.5–30 units/s, power taper 5–80% of maximum speed, coast drag 0–3 m/s², front and rear brakes each 0.1–10 m/s². |
| Handling | Radius 2–30 m, maximum turn rate 10–90°/s, steering response 0.5–30 units/s, visual lean 0–25°, lean response 1–20/s and visual bar travel 0–30°. |
| Helmet | Horizontal field 65–115°, height 115–185 cm, forward offset −65–0 cm, pitch −30–0°, roll coupling 0–100%, side look 0–110°, vertical look 0–45° and look response 1–20/s. |

Lowering the speed setting during a ride preserves current speed while paused. On resume the brakes or coast act normally. With drive requested above the new limit the solver reduces speed at the configured acceleration magnitude until it reaches the limit. The last drive step is bounded to prevent overshoot when using a short taper. Balance stays active for every preset.

## Proposed v0.2 mechanics

**Design only.** The first [sprint](CURRENT_SPRINT.md) of v0.2 runs an uncoupled engine. The current direct drive stays available. All proposed parameters need units, bounds, provenance and tests. Do not infer inertia, torque curves, gearing, mass or wheel radius from the placeholder mesh or nominal displacement.

- **Engine.** Use angular speed ω in rad/s, inertia J in kg·m² and signed torques in N·m. With positive resisting load, integrate Δω = (drive + idle + starter − drag − load) × Δt / J. Reject nonpositive inertia and nonfinite data. Convert to RPM with 60ω / (2π). Specify idle target, limiter cut and recovery thresholds, stall dwell and restart conditions in the configuration. Label helper torques and numerical clamps in traces.
- **Neutral bench.** Begin running with no wheel connection. External load is a test input. Compare the solver first to a constant net torque calculation with control loops disabled. Then run idle, throttle ramp, limiter, release, load pulse and reset. A speed cap from the assisted bike has no place in this calculation.
- **Coupled path.** Define positive reduction as input speed divided by output speed. Compare signed shaft speeds on the same side of the clutch. Bound transmitted torque by lever-dependent capacity. Slip opposes relative motion and dissipates energy. Fully pulled or neutral transmits zero engine torque to the wheel. Model engine braking on overrun. Test locked ratios and losses separately.
- **Braking and load.** Start with straight, level rolling and a declared effective mass and rolling radius. Apply separate opposing front and rear wheel torques with a zero-speed hold rule. Account for drive and brakes together. Trace energy input, stored energy and losses. This provisional constraint cannot establish traction, brake bias limits, load transfer or tire lock behavior.

Use the [mechanics checks](TEST_PLAN.md#mechanical-simulation) as software criteria. Keep a separate evidence record for any comparison to a real motorcycle.

## Later models and evidence

1. **Powertrain refinement.** Source a torque map indexed by RPM and throttle. Document primary, six forward ratios, neutral and final drive. Compare loaded launches, shifts, stall and restart against independent data when available.
2. **Tires and suspension.** Add front and rear contact, travel, spring and damper forces, wheel inertia, load transfer, slip and combined longitudinal and lateral grip. Bound near-zero slip calculations. Check that contact forces disappear when unsupported and that braking dissipates energy. Avoid adding tire forces twice through Chaos friction and custom forces.
3. **Steering and falls.** Progress from assisted intent to steering torque, countersteering, roll and rider mass effects. Reduce assistance only behind explicit modes. Verify turn initiation, low-speed recovery, loss of grip, ground contact, falls and reset before adding crash consequences.

For any physical claim identify the reference bike, load, surface, gear, control history and independent measured data. Predeclare tolerances, hold back comparison runs from tuning, log simulated traces and report residuals and uncertainty by condition. Without comparable evidence retain the provisional label. Never use prototype thresholds as real-world riding guidance.
