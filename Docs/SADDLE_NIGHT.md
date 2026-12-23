# Gravel under the headlight

Tyler reviews this local Development experiment. The R07 launch, handling, sky, camera, headlight settings, geometry and texture sources are unchanged. The shared M_Gravel material now removes the measured constant tilt from this particular scan before applying its original 0.63 relief. This affects all users of that material, including in daylight. It keeps the aggregate detail and the original albedo, roughness and specular response.

## Cause and control

The source normal JPEG averages red 183.9 and green 71.68. Decode and mip filtering matter. Subtracting the literal signed JPEG mean overcorrected, leaving a dark band looking back downhill. Comparing rendered normals to a flat-normal control across both affected poses at 10–40 m gave about (+0.400, −0.396) in the sampled tangent plane. At 4,505 m the central patch's encoded world normal changed from (148,99,251) to (117,130,255), within one code value of flat on average. The surface still varies per pixel.

In the original fixed 22:00 helmet view, disconnecting the masks left the uphill lane black. Flat normals and a known lit matte on the same geometry both restored light. The lamp origins and rotations agreed with the fork on captures. Mesh and lights used channel 0. There was no evidence to justify changing calibrated power, cutoff, grade following, shadow costs or exposure. The first two test poses are photo candidates inferred from the trip display.

## Replay

Use a Development Editor build on the pinned SaddleR07 cache. The binary material is checked in. Only use CreateCountyArt.py with -CountyGravelOnly in the Unreal Python commandlet when reauthoring it. From project root, use an isolated personal graphics and audio copy for fixed Night. Tests run sequentially.

~~~powershell
$v='./Tools/SaddleGap/verify.ps1'
& $v -Personal -Runs Film4-22 -Extra '-SaddleNight' -Label Parked
& $v -Personal -Runs Film4-22 -Extra '-SaddleNight -NightDetails' -Label Optics
& $v -Personal -Runs Film4-22 -Extra '-SaddleNight -NightIdle' -Label Idle
& $v -Personal -Runs Film4-22 -Extra '-SaddleNight -NightDrive' -Label Climb
& $v -Personal -Runs Film4-12-5030-Down -Extra '-SaddleNight -NightDrive -NightMenu' -Label Return
& $v -Runs Film4-17.9 -Extra '-SaddleNight -NightCycle' -Label Sunset
$dir='Saved/SaddleGap01'
$run=(Get-ChildItem "$dir/Runs/*-Parked" -Directory | Sort-Object Name | Select-Object -Last 1).FullName
python -B Tools/SaddleGap/night_metric.py "$dir/SaddleR07/Surface.bin" $run "$dir/primary.csv" --stations 4505 4830
~~~

Use Python with NumPy, Pillow and SciPy. Pass --poses 2 for Idle or --moving for Climb and Return. NightDetails outputs buffer captures in high, low, off, unmasked, flat normal, matte order. NightMenu presses Start, applies fixed Night via the graphics settings path during pause and resumes. NightCycle seeks the cycling clock at hourly intervals from 18 through 22. These are sampled conditions and scripted manual controls, not an uninterrupted evening or a physical controller sign-off.

## Image test

Intersect the actual logged 1080p camera rays with the local source triangles and take the closest surface. Restrict to the central view above the cockpit, erode boundaries and test positive incidence and beam support. The test uses the clear surveyed poses and excludes foreground scenery by framing and inspection. The geometric depth model knows the ground, banks, shoulders and pavement, not arbitrary future props. Recheck framing when changing locations, optics or view. No pixel brightness or hue is used to exclude samples.

The six primary patches had black fractions of 1.0 on the broken high beam and 0.0 after correction (display luma below 8/255). Low must lift the near and middle lane by at least 15 codes. High must add 12 over low at 23–38 m. These margins are below the working control responses. Fewer than 80 samples fails coverage. Without --stations the eight-pose diagnostic intentionally reports NO COVERAGE for the distant high-beam core at 3,194 m, where the road bends out of the beam. Report it separately. The other 23 patches passed. Moving captures are separate from timing runs. Preserve the raw logs, failed experiments and images under Saved.
