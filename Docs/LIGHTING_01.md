# Lighting 01 · Golden Hour

Local Integration comparison from Vegetation 06 `9322297`. Tyler reviews the result from the manual MT-07.

## Decision and limits

- Design philosophy, *Give every road a reason to exist*. Keep the low sun and long shadows across the pasture. The rider should also be able to read both road edges in the woods and recognize the driveway in the mirrors on return.
- World Bible, *Canoe Landing* and *First Saturday*. Preserve the seasonal outfitter, its shaded entrance and the working route to the river. Test the porch in both directions without adding artificial light sources.
- World roadmap, *Where we are* and *Phase 4*. This is lighting work within the existing 4.2 neighborhood. Keep V06 placement, sightlines, access, road identity, contact and rendering quality. No phase change, expansion or adoption.

## Compare

Start from the private [Vegetation 06](VEGETATION_06.md) **B** manual profile for both sides. A adds `-GoldenHour`. B adds `-GoldenHour -Lighting01`. Each local shortcut uses a fresh copy of the same verified Farm 3E seed. Omit `-Lighting01` to roll back. No settings migration or content changes. The original V06 A is V05 and is unsuitable for this comparison.

Leave Motor Works, check the low sun across Workshop Drive and follow the road toward Canoe Approach. Compare the transition under the trees on FC-0022 and turn into Paddles & Bait. Look back at the building, then check the opposite direction in the mirrors. Check Farm Lane on the way home. For the running sky, enable the [cycle](AFTER_DARK.md) with Golden Hour as the start.

## Lighting contract

Fixed Golden Hour captures its own panorama. The cycle material returns a stable noon reference during reflection capture. Both had little diffuse light on shaded asphalt with the V06 profile's indirect Lumen lighting off. The different captures mean intensity values alone cannot compare the resulting images.

The opt-in change raises fixed evening skylight from 0.59 to 1.24. The moving sky adds up to 0.36 before the existing twilight attenuation. The weight ramps smoothly from 15:30 to 18:00 and recedes by 20:42. These are art settings in the existing rig, not measured illuminance. No changes to sun, sky textures, recapture conditions, AO history, exposure, color grade or shadow settings.

The shared rear capture uses a base-color floor in `M_RearFill` and a tinted rear surface. At 18:00 the original darkness function still gives both the full daylight coefficient. Both camera schedulers now use the same local curve, falling to 0.22 at 18:00 and then directly to the existing 0.015 night floor. The scheduled captures and resolution are unchanged. The rear view still uses its cheaper rendering path, so exact shadow parity is outside this pass. Shared darkness, body glint, fixtures and title presentation retain their original behavior.

## Reproduce in Development Editor

Use the V06 test harness with live mirrors, matching copied settings, the same world and one process at a time. Change only the candidate flag between A and B. Check the actual sky, clock, camera and beam logs, `Veg06 converted=10557 fallback=0`, recorded engine and live rear feed.

- Use `-GoldenHour` for fixed or replace it with `-AfterDarkHour=18` for the cycling sky. In B add `-LightingSkyOnly` only to isolate the skylight from rear compensation.
- Use `-SaddleViews -FarmViews -StandViews` for up to 14 parked poses. With `-LightingViews -AfterDarkHour=6` each line of the private StandViews.txt adds world hour and beam (0 low, 1 high) after east, south and yaw. Each pose holds for 45 frames. Compare the logged capture hour and pose, including the reverse view. These seeks test the cycle shader at fixed instants.
- Use `-SaddleCheck -MapCDrive -MapCRoute=11 -VergeSettle -VergeRoad=22 -VergeFrom=85 -MapCShots -VergeClip -AfterDarkHour=18` for 20 Hz motion. The test advances three simulation updates per render and advances the sky using simulation time. Compare frame names, eyes, stations and speeds. Never use this capture for performance.
- For pacing use `-SaddleCheck -MapCDrive -MapCRoute=11 -VergeSettle -LightingPace -MapCReal` with `-CountyDaylight` or `-AfterDarkHour=18`. The three staged runs cover FC-0022 from 70 and 90 m and FC-0202 from 143 m. The test driver advances the clock while pawn ticking is disabled. Retain full CSVs and dropped-step ledgers. Compare warmed wall times excluding five seconds, GPU and render counters, process memory and the 142–146 m window. Keep any hitch investigation separate.

Local profiles, visual evidence and timing results live under the ignored Saved/Lighting01 folder. This review requires the private V06 assets and personal seed.

## Retained red oak glare

Facing out of Canoe Approach at 18:00, the retained scan's leaves reflected broad silvery patches. Disabling specular for a diagnostic capture cleared them. Changing only the retained oak leaf response reproduced that improvement with normal reflections enabled. Keep V06's original leaf texture, opacity, normals, shadowing and LODs. The correction uses one shared dynamic material for that family in Lighting 01 B. Leaf specular falls from 0.18 to 0.009 at 18:00 using the same smooth evening weight as the sky, returning to 0.18 at night. A and the V06 replacements use their existing materials.

For a fresh private checkout with the original Roadside 01 materials, run UnrealEditor-Cmd with the project and `-run=pythonscript -script=<absolute-path-to-Tools/MapC/lighting01_leaves.py> -AllowCommandletRendering -RenderOffscreen -dx12 -unattended -nop4`. The script creates the ignored M_RoadsideLeaves_Lighting01 once and refuses to overwrite it. Without it B logs a warning and keeps the original oak. The generated material and textures stay private.

Recheck StandViews at east −6690 m, south 7404 m, yaw 0 degrees, then approach the trees and reverse. The local Oak.html compares ten fixed 18:00 views against the earlier Lighting 01 B, including a pasture control. Separate cycle checks sampled noon through 22:00. Earlier timing results predate this material change.
