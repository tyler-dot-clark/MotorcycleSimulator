# Motion 02 · visibility across the main view

Local UE 5.9 engineering candidate for Tyler, based on Motion 01 (fe73339). Launch with the private Motion 02 shortcut. The original project, profile, saves and shortcut remain independent. The gameplay target is unchanged. Nothing in this filter queries the player, an asset, a class, a road, a map or the crash state.

## Why the first pass missed trails

Native temporal AA can accept color from a previous occluder when a textured surface provides a wide enough neighborhood to make that color plausible. The most useful test was a large gap in depth with little screen motion. A measured foreground depth of 81 m revealed scenery around 3.9 km away. Its old outline moved about 4.6 pixels per frame while the background moved about a quarter of a pixel. The old 3–9 pixel ramp barely corrected that mismatch. On a high-contrast solid sky the native clamp already did much of the work.

The exterior observer also showed small dark outlines before AA in the lit scene. Independent controls isolated the affected patch to distance-field ambient occlusion (DFAO) history. Both forms of history require the previous sample to represent the same visible surface. Their buffers and rejection rules are separate.

## Rendering changes

- The native main-view extension runs for -Motion02 with the existing Travel021 path. It reuses the current scene color, previous primary depth, transforms and temporal history from [Motion 01](MOTION_01.md). The pass compares expected view depth with the previous jittered footprint at its reprojected location. The old 160 m depth floor is now a far numerical guard. Relative separation between 2.5% and 9.5% governs rejection of fully exposed surfaces. Camera speed no longer sets blend weight. A stationary camera can see independent motion.
- Suppress flicker at ambiguous edges by considering the whole depth footprint, subpixel displacement and whether current neighboring pixels still contain closer geometry. Near instruments and immediate edges retain their original TAA treatment. Reconstruct a slowly moving newly exposed background from a depth-weighted 5 × 5 neighborhood to avoid injecting one noisy sample into a stable texture. Fast-moving areas retain the smaller five-sample filter. Save corrected color in the same history without a full-frame copy. The parked native shading pass also rejects a nearer previous depth.
- The private process sets r.AOHistoryDistanceThreshold to 3 instead of 30 at startup. UE 5.9 DistanceFieldLightingPost.usf compares plane separation against scene depth times this parameter divided by 1000. The original .85 smoothing weight remains for matching samples, including foliage. No changes to ambient occlusion intensity, mirror capture, image scale, motion blur, lighting, vegetation, physics or global configuration.
- The native correction remains conditional on compatible AA, depth resolution, camera continuity and typed UAV support. Camera cuts, pauses, incompatible resolutions, other AA methods, third-party upscalers, enabled blur and scene captures bypass the extra resolve. The independent DFAO distance setting is process-local. No claim about modes outside the tested profile.

## Evidence plan

The private Motion02 folder contains the test labels, matching flags, measurements and links. CountyTest requires MotionSpeeds for the scripted observer. Modes 10–13 use exterior coverage over asphalt and shoulder gravel. Mode 14 crosses the stripe. Modes 15–18 under VisibilityAB isolate disabled temporal AA, zero DFAO history, tighter DFAO depth validation and disabled screen-space reflections. MotionSlice retains only frames 5 through 12. These test poses exercise image formation and have no control over the physical motorcycle in the playable ride. The powered and timing checks use the normal scheduler. No recording, readback, scripted inputs or diagnostic overrides in the launcher.
