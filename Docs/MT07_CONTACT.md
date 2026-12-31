# MT-07 wheel travel and contact

See the [latest stance and contact changes](MT07_STANCE.md) for the current build. The following records the previous wheel correction at ddf669a.

Tyler reported apparent overspin and slight floating after riding the private r09. This changes the cosmetic pose and contact shading in the existing ride. The rider profile and launcher stay in place.

## Rolling

The simulator uses effective rolling radii of 295 and 310 mm. The rendered crowns are 300 and 315 mm. Reusing the same angle led to 1.695% and 1.613% excess tread travel in the zero-slip case.

[WheelDynamics](../Source/MotorcycleSimulator/WheelDynamics.cpp) records signed tread travel using the same trapezoidal angular increment as the existing phase. The extra coordinate is a measurement only. [BikeVisuals](../Source/MotorcycleSimulator/BikeVisuals.cpp) converts it to phase using the actual mesh radius before wrapping. This keeps wheel lock, spin, reverse, full revolutions, pitch compensation and different display rates independent of frame sampling. Other bikes retain the previous phase. There is no visual speed limiter or wheel blur. Spokes can still appear to strobe at some speeds.

## Road contact

The rounded r09 tread is the sweep of an ellipse centered 254.4 mm from the axle. In the private Development editor ride, sample the local road twice to account for bank and the shifted contact point. Adjust only the fork slider and swingarm. A loaded tire visually settles by up to 3 mm. This is an appearance estimate. No additional spring force, traction or chassis displacement is applied. Ignore discontinuities and unsupported wheels. M_R09Contact supplies soft local shading on the road under each supported tire. The optional material lives in the private project outside Git. Motion 02 remains separate.

## Verification

Use the guarded Map C powered route with -ReplicaRoll and the r09 switch. It logs component directions, hub coordinates, tire travel, wheel state and the road distance under the lowest mesh vertex every tenth frame. Four frames use exterior inspection cameras. This run exercises motion, not performance. The ordinary ride has no probe. The local RoadContact.md report records the build, contact samples, limitations and independent factory checks.
