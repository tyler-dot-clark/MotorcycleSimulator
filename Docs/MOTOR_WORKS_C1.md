# Motor Works and Canoe Landing

Tyler reviews this local Development ride. Use **Ultimate Flint County - Motor Works** from the project root. This independent copy starts at golden hour on Workshop Drive, 22 m short of N025 and facing N024. Turn around on the gravel pad behind you to see the workshop. The original county and Saddle Gap launchers have separate profiles and remain independent.

## Ride the block

* Follow the driveway about 324 m to the first junction. Turn left onto Landing Road, or bear slightly right onto Boathouse Lane to go around in reverse.
* On Landing Road, keep going past the side road at J023. At J024 take the right onto Boathouse Lane for the short loop, or continue left on Canoe Approach for the river. Go straight at J026 to reach the racks. The other branch leads into Canoe Yard. Turn around on the gravel apron and retrace the approach to J024.
* Stay on Boathouse Lane past J025. Continue toward Workshop Drive at the original junction. Orange barricades mark unfinished exits. The short circuit is roughly 2.57 km including both driveway legs. The canoe detour brings it to about 3.29 km. These are source centerline distances, before cornering or the turnaround.

## Build and repeat

The [network audit](MAP_C_INDEX.md) and [regional bake](../Tools/MapC/REGION.md) explain the two offline tools. Put the verified Motor Works output under Saved/SaddleGap01/C1. Confirm all digests against Surface.json. Use a Development Editor build, one run at a time, with the local rider prerequisites described in [Saddle Gap](SADDLE_GAP.md).

~~~powershell
& ./Tools/VerifyFireTowerM5.ps1 -Stage Build
$data='Saved/SaddleGap01/C1'
$v='./Tools/SaddleGap/verify.ps1'
& $v -Data $data -Runs Check4-18-Down -Extra '-MapCCheck' -Label Seams
& $v -Data $data -Runs Views4-18-Down -Label C1Helmet
foreach ($route in 1..3) {
    & $v -Data $data -Runs Check4-18-Down -Extra "-MapCDrive -MapCRoute=$route" -Label "Lap$route"
}
& $v -Data $data -Personal -Runs Film4-22-Down -Extra '-SaddleNight' -Label Asphalt
& $v -Data $data -Personal -Runs Check4-18-Down -Extra '-MapCDrive -MapCRoute=1 -MapCReal' -Label Real
# Only for first creation. Refuses to replace an existing profile or link.
& ./Tools/SaddleGap/launcher.ps1 -MotorWorks -Data $data
~~~

Use the [night image check](SADDLE_NIGHT.md) with the C1 Surface.bin and --poses 6. Add -MapCShots only to untimed laps. The automation has a signed-road list and a controller input generator. Neither is read by the player or the import tools. Test 1 takes Landing Road first, 2 takes Boathouse Lane first and 3 includes the gravel turnaround at Canoe Landing. Accelerated runs advance up to 20 controller steps per rendered frame. The cadence test uses the frame delta and records wall times separately from synchronous image capture.

## Local Development verification

* CFinal passed 6,250 checks including 804 tire pairs, 279 straddling a cell boundary and 172 single-hit collision traces. The largest trace discrepancy was 0.0095 mm. Boundary probes covered the asphalt lane, loose shoulder, curb and ground. The powered exercise left the lane, rejoined, stopped and restarted at J023. Four staged crash transfers recovered on the original road in both directions near FC-0020 station 133.59 m and FC-0062 station 246.42 m. Home subsequently returned to FC-0019 at 323.54 m with ignition off.
* The test removed 14,054,556 and 8,958,336 bytes of contact data respectively for 19_05 and 19_06, each to zero, then rebuilt each as generation 2. The bike and its safe pose stayed protected.
* CBlock2 in reverse and CBlock3 via the racks completed all six and ten legs respectively, with both tires supported. CBlock3 covered 3,253 m with a gravel U-turn. Canoe Yard (64) and the three truncated exits are included in the geometry checks, outside those powered laps. No player steering assist is involved.
* CReal1 completed the Landing-first circuit at normal frame cadence with the manual MT-07, local recorded layer, fixed 18:00, 1080p and mirrors set to 30 Hz. This is a controller-input replay using the real engine and tire solver. It drove 2,511 m in 340.03 s with no screenshot requests. Over 44,484 intervals the mean was 7.64 ms (130.8 FPS), p95 10.94, p99 12.27, peak 31.61. Fourteen exceeded 16.67 ms. Process physical memory peaked at 3,517 MiB. Startup discarded 39 simulation steps before the measured lap. The lap discarded zero.
* CAsphalt passed 18 of 18 projected near, middle and far lane checks at fixed 22:00 with the lamp off, low and high. The river is scenery behind the landing woods. The road follows the source endpoint and stops short of the water.

## Ownership and limits

The simulator uses the baked network only for a MapC01 data directory. Road identity, material, junction, contact role and recovery rights travel separately. Junctions retain the incoming edge where available, and only a supported through lane with both tires clear of the junction may replace the safe pose. A reset validates the current contact generation, grade and clearance. The global station used to address the mesh is distinct from a physical distance on a road. No route is selected in normal play.

The pilot keeps contact pages resident. The test explicitly releases remote CPU leaves and proves absence, stale-reference rejection and reconstruction from retained data. Rendering keeps the regional source, scenery and mesh components resident with the existing local visibility, shadow and forest windows. This is not a county-wide streaming or long-duration memory result. Road IDs are currently limited to 255. Real controller acceptance and wider device testing remain open.
