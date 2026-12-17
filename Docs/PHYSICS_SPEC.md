# Physics specification

**Status — proposed only.** Assignment 001 introduced no dynamics, tuning data or physical tests. The 450 cc designation is a design reference. Displacement alone supplies no torque curve, mass distribution or tire properties. All start values and limits below are provisional.

## Model boundaries

Use SI units internally. Record mass in kg, distance in m, speed in m/s, force in N, torque in N m, angles in radians and time in seconds. Convert speed to km/h by multiplying by 3.6. Display RPM from angular speed in rad/s using 60 / (2 pi). Declare every Unreal API unit at the adapter and test conversions including 100 cm per m. Check force and torque scaling separately before tuning.

Use a bike-local forward, right and up basis. Project velocity onto the ground plane for speed and onto the forward axis for signed travel. Positive steer requests a right turn. Define positive reported lean as rightward and explicitly test the engine rotation conversion. Keep visual camera roll separate from chassis roll.

## Parking lot approximation

Use one Chaos body for collision and motion. Test a simple ground support shape first. Apply bounded longitudinal force along the surface only while supported. Measure friction and coasting before adding extra drag. Use the same support state for all drive and brake calculations.

| Editable quantity | Starting hypothesis | Check before acceptance |
| --- | --- | --- |
| Combined mass | 260 kg including rider | Verify actual body mass and measured straight-line response. |
| Maximum drive acceleration | 1.5 m/s² | Taper drive near 22 km/h and check PL-04. Avoid teleporting or hard-clamping velocity. |
| Front and rear deceleration requests | 2.0 and 1.2 m/s² at full command | Test each channel and their sum. These are software gains, not measured brake performance. |
| Assisted turn | 12 m nominal radius at full intent on the course | Limit yaw response with speed. Check both signs and avoid pivoting at rest. |
| Stabilization | Upright target at rest, limited lean while moving | Make restoring gain, damping, torque limit and lean cap editable. Log saturation and oscillation. |
| Step timing | Start with a 1/120 s physics step if supported by the chosen integration path, at most 8 catch-up steps per frame | Record actual step times and overruns. Compare identical inputs at 30, 60 and 120 render FPS. |

In assisted mode, blend out drive under braking. Sum front and rear requests separately from throttle and oppose the direction of travel. Bound the braking impulse to prevent a sign flip near zero speed. Hold at rest on level ground. This first model does not resolve wheel slip or axle load transfer. Explicitly report that limitation in test results.

Use speed-dependent yaw and damped roll assistance with bounded torques. Start with an upright body if necessary and identify any cosmetic lean in the UI or test notes. Avoid correcting a moving body by overwriting its transform. Tune the view for comfort independently. Assistance must be visible to the rider and logged.

## Later models and evidence

1. **Powertrain.** Store a torque table indexed by RPM and throttle, inertia, drag, idle control and a limiter. Integrate net torque to update engine speed. Couple engine and driven wheel through a tunable lever friction zone and clutch torque capacity. Model primary, six forward ratios, neutral and final drive. Test torque sign, shift transitions, stall duration and restart separately.
2. **Tires and suspension.** Add front and rear contact, travel, spring and damper forces, wheel inertia, load transfer, slip and combined longitudinal and lateral grip. Bound near-zero slip calculations. Check that contact forces disappear when unsupported and that braking dissipates energy. Avoid adding tire forces twice through Chaos friction and custom forces.
3. **Steering and falls.** Progress from assisted intent to steering torque, countersteering, roll and rider mass effects. Reduce assistance only behind explicit modes. Verify turn initiation, low-speed recovery, loss of grip, ground contact, falls and reset before adding crash consequences.

For any physical claim identify the reference bike, load, surface, gear, control history and independent measured data. Predeclare tolerances, hold back comparison runs from tuning, log simulated traces and report residuals and uncertainty by condition. Without comparable evidence retain the provisional label. Never use prototype thresholds as real-world riding guidance.
