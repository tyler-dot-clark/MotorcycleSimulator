# Forest Service Road 2

This local Development Editor ride uses the single smoothed mountain from
Fire-Tower-Smoothed.zip. It does not connect to the county network. Leave the
normal Flint County shortcut in place.

For the isolated four-tile comparison, see [M2 resident](FIRE_TOWER_M2.md)
and [M3 streaming, lifecycle evidence and rider checks](FIRE_TOWER_M3.md).

The [M4 West Overlook study](FIRE_TOWER_M4.md) generates a separate
offline gravel proposal. Open its local HTML preview for alignment review.

For the separate playable junction see the [M5 ride card](FIRE_TOWER_M5_RIDE.md)
and [engineering report](FIRE_TOWER_M5.md). A, B and C retain their original data.

[M6 editable E](FIRE_TOWER_M6.md) compares a saved bend edit with the accepted D junction.

The [M1 reproduction study](FIRE_TOWER_M1.md) documents how to build and
verify a separate uncut replay of the approved blended ride.
The [M2 comparison](FIRE_TOWER_M2.md) pairs that replay with four resident
pieces and separate Xbox review profiles.

The [ride and roadside study](ROAD_GENERATION_REVIEW.md) keeps that original
landscape as the default. The Development Editor uses both tire patches
to orient the motorcycle and subdivides the pavement on sloping curves.
Add `-FireTowerBlend` for the separately staged roadside candidate. To compare
the previous two-patch ride, add `-FireTowerCoarseDeck`. Use
`-FireTowerFacePitch` for the original triangles and original pitch.

* **Fire Tower.lnk** starts uphill at The Fork. The two explicit starts are
  under **LocalBuilds/Shortcuts** as **Fire Tower - Uphill.lnk** and
  **Fire Tower - Downhill.lnk**. Both point directly to UnrealEditor.exe.
* Start the engine as usual. Hold the brake on the slope. Ride past West
  Overlook (1,047 m), The Notch (1,933 m), the steep climb (3,611 m) and
  the summit curl (5,027 m). Stop before the pavement ends.
* Recovery uses the last safe lane. Home returns to the selected end.
  County travel, the atlas and discovery are disabled on the mountain.

## Local setup

Copy the verified Data/FireTower.ftm to Saved/FireTowerRide/FireTower.ftm.
Build MotorcycleSimulatorEditor Win64 Development. With the current personal
Flint County launcher available, run Tools/SetupFireTower.ps1 once. It checks
the mesh hash, copies local preferences and recordings into a separate profile
on first setup and refuses to replace existing shortcuts. Keep the source
archive, local tile, profile, links and captures out of Git.

The launch switch is `-FireTowerRide`. Adding `-FireTowerDown` reverses the
start on that mesh. Both starts are 12 m in and 1.75 m right of center.
The mesh contains 5,063 samples over 5,061.429 m of plan distance and
182.846 m of net rise. Each lane is 3.50 m wide. Each 0.75 m gravel shoulder
drops 3 cm before transitioning to the hillside. The imported road has
no crown or banking. Exposed rock uses the existing off-road grip.

## Verification

Append `-CountyTest -unattended -RenderOffscreen` to the editor ride arguments
for each direction. Look for `FireTowerTest PASSED` and check for Unreal errors.
Add `-FireTowerViews` for helmet captures in the isolated profile. The driver
uses accelerated fixed-step inputs, so its run time is not a performance test.
It initiates a committed crash explicitly to exercise surface contact and recovery.
Controller feel and scenery acceptance require a rider review.
