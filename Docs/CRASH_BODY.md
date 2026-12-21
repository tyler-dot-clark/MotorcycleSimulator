# Crash body and water • R03b

**Local revision** · The rigid load paths below now have [two exceptions](CRASH_WEIGHT.md). After hard contact, the affected mirror or outer bar can stop carrying load. The narrow phase then checks the remaining parts. Collision probes change only for that crash. Water volume samples remain intact.

This is a provisional simulator model for the existing Flint County ride. Sensor tuning and crash observations have no real-world validation.

## Ownership and handoff

`LiveMotion.cpp` owns the 120 Hz clock and actor write. `CrashKinematics.cpp` captures the ride once. `CrashBody.cpp` advances the free or fallen body and `CrashContact.cpp` solves supports and impulses. Chaos only answers queries. Recovery creates a fresh ride state. Input reconnection alone cannot recover a crashed body or request ignition.

World positions and velocities are in metres and metres per second. The UE actor and Chaos query endpoints use centimetres. +X points forward, +Y right, +Z up on the unbanked bike. Positive pitch and roll correspond to negative Y and X axes in quaternion angular velocity. The visual actor root is 0.96 m above the nominal tire plane. Body centre is 0.39 m below the root along chassis up. The 0.57 m contact-to-centre arm is the legacy visual body convention. Ride load transfer still uses its own adjustable height and moving load distribution. The crash body does not animate a separate rider mass.

- Capture uses the same rounded tread supports, loaded-end pitch pivot, capped fork slider and swingarm angle as the coupled motorcycle. Each local hub is measured from the chassis foot. Steering rotates about the inclined headstock axis. Spring displacements freeze at transfer. Their stored elastic energy is retained as a constant bookkeeping term through rigid motion, with no invented spring impulse. Tire-to-body and clean return remain approximations, including the spring reinitialization on return.
- Centre velocity combines the deck-forward and lateral speeds, world heave rate and the rolling velocity around the contact line. Angular velocity combines world yaw, deck pitch and chassis roll rates. The provisional principal moments per kg are 0.19, 0.25 and 0.50 m² from the ride's roll moment after removing the parallel-axis term, pitch gyration and yaw model.
- Wheel spin is positive forward about the local right axle. Both configured wheel moments and speeds enter the body independently. For a tread impulse the axle component transfers to the spinning coordinate, with only the complement going to the chassis. Normal projection suppresses artificial spin impulses at transitions between tread beads. Free rotation reconstructs angular rate from world angular momentum including both rotors, using a midpoint estimate of attitude. Small finite-step kinetic drift is possible.
- A shallow, near-upright tire-only landing removes incoming normal speed once and passes remaining time to the rolling owner. A full free step integrates gravity. For a partial tick following the ride solve, the caller can suppress that kick once. Committed body contacts never apply drivetrain thrust.

## Contacts and telemetry

Each wheel has twelve overlapping tread beads. Fourteen additional probes cover the cases, tank, seat, tail, fork, bars and mirrors. Both riding and free motion use the same compound sweeps against Pawn blockers. Decorative meshes retain their original response. County surface samples handle road and terrain. Free flight bisects first terrain support eight times. Body travel aims for 14 cm or less per slice, up to twelve slices per tick. Up to four obstacle sweeps per slice preserve the remaining fraction. At unresolved corners the last safe position is held for the unsolved fraction. `Exhausted` counts these clamps and slice-cap hits.

Eight projected iterations share support among ground probes. Each uses a friction disc with separate longitudinal and transverse corrections for a spinning tire. Provisional sliding limits are dimensionless.

| Surface | Tire | Frame | Bar or fork | Mirror |
| --- | ---: | ---: | ---: | ---: |
| Asphalt | .78 | .51 | .51 | .40 |
| Grass | .48 | .43 | .65 | .51 |
| Gravel | .54 | .37 | .59 | .44 |
| Sediment | .54 | .54 | .54 | .54 |
| Obstacle | .43 | .29 | .29 | .29 |

Rolling loss uses the solved tire support impulse with coefficients .016 paved, .047 gravel and .064 turf. Airborne crash angular decay is .09/s. Stable support requires a slope the weighted friction budget can hold, speed below .07 m/s and angular rate below .15 rad/s for .45 s. Residual free-wheel spin coasts after the chassis sleeps.

The 32-entry serial ring records contact events before audio decisions. Impulses below .02 N·s are excluded from the ring, with their work retained. Discrete onset requires at least .70 m/s of approach and over 4 N·s of support. Slip and material shares are weighted by normal impulse. The ring can overwrite older evidence during an extreme contact burst.

Work terms use signed joules. `GravityJ` and `BuoyancyJ` record the change in kinetic energy at each vertical kick. `ContactJ` includes spin exchange and friction, `DragJ` records water resistance and `DampingJ` includes air, bearing, rolling and rest losses. `RepairJ` records the potential energy change of penetration correction separately. Do not double count vertical kick work against potential energy. The body budget excludes engine work, changes in steering inertia and work performed by the rolling owner before transfer.

## River

Wetness uses true water level and spherical-cap fractions weighted by cubed probe radius. Overlap makes this a bounded immersion proxy. The same terrain triangles that shape the riverbed support a submerged bike. The under-deck test rejects bridge support from above a submerged centre. Drag never reverses a velocity component and buoyancy displaces at most 41% of body weight. Full immersion therefore still permits sinking.

- Wet touch starts at any submerged probe. Crossing 1.2% immersed while moving above 1 m/s produces a localized splash. It rearms after .40 s dry.
- More than 10% immersion or an intake deeper than 1 mm commits a crash. Intake depth is sampled separately at local height .765 m for the engine observer. Brief tire contact alone can clear.
- A 98.5% immersed body is classed as submerged. Only a supported, stable rest in this condition ends in `DeepWater`. The terminal pose and intake depth persist for camera and engine observation until recovery.
- Linear drag scales with immersion times 1.7/s plus .50/m times speed. Angular and wheel-spin drag at full immersion are 3.8/s and 3/s. Buoyancy is applied through the centre. Water currents, displaced volume by component, pressure damage and buoyancy torque are outside this model.

## Direct checks

`FCrashBody::Verify` exercises momentum about the common ground datum and reconstructed hub positions for a loaded snapshot, mirrored strikes, rolling slip, a planar friction limit, blocker sweeps at 72 m/s, wet clearance, submerged motion, partial shore support and bridge rest. The original transfer comparison uses its old moments and lack of rotor momentum in the receiving body. Thresholds are 0.5% relative momentum or absolute 1e-6 kg·m/s and 1e-6 kg·m²/s near zero, and under 1 cm per hub. The spring term is the incremental quadratic energy around nominal sag. The planar fixture deliberately places the contact at the centre to isolate friction from tipping. Synthetic blocker sizes represent posts and rocks, without claiming full visual-mesh collision. See the development log for observed results, ride scenarios and limitations.
