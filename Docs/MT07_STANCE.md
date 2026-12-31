# MT-07 front end and loaded contact

Tyler requested less daylight between the steering assembly and tank, using the personal bike as the visual reference. The prior private fit extended the fork and controls to suit the simulator. The new local fit uses the delivered rig dimensions. The 1,375 mm span is a model choice guided by the two photos, not a measurement of Tyler's motorcycle. Keep the factory reference separate.

## Geometry

The kit has its rear axle at −700 mm, steering pivot at +395 mm and front axle 280 mm ahead of that pivot. The [shared geometry](../Source/MotorcycleSimulator/WheelDynamics.h) centers these axles at ±687.5 mm. The 12.5 mm coordinate shift preserves the rear assembly relative to the frame. The front wheel, slider, brake, fender, fork, lamp, cluster, mirrors and bars all move rearward by 25 mm relative to the tank. The rear arm keeps its original length.

Steering, tire sampling, pitch and braking load transfer now use this shorter wheelbase throughout the private project, including the fallback. Crash probes and hub defaults use the same midpoint. No changes to tire friction, controls, mirror capture or gearing. Prior source ddf669a and the separate Motion 02 ride remain available.

## Ground

The lowest mesh point on a supported tire can settle up to 5 mm into the local road plane to represent flattening under load. The existing tread travel calculation still drives rotation. The private M_R09Ground material gives each tire a broad falloff with a dense core and adds a lighter patch beneath the engine. That patch requires two supported wheels and a valid road surface near their midpoint. It vanishes during a rigid fall, lift or large surface break. These are local shading and pose approximations.

## Checks

- The Win64 Development Editor target compiled. The independent standalone harness compiled the solver and WheelChecks against standard C++ math adapters. All 16,932 steps passed. Steady braking transferred 375.50 N against a 376.58 N reference.
- Across 15 steering positions from −35° through +35° at zero and 65 mm fork rise, the minimum estimated clearance between the tire envelope and sampled chassis vertices was 61.1 mm. This checks the mesh at discrete positions.
- The powered test uses -ReplicaRoll. Compare the loaded tread to the deck and check both profiles, the front quarter and the live rider view. Check the M_R09Ground material in the same private project. See the adjacent private Stance.md for current runtime evidence and any open checks.
