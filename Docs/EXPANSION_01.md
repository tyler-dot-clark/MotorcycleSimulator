# Hidden Basin boundary trial

Local Development Editor experiment. Tyler reviews. The accepted Graphics 01 Ultra ride remains the control. No production roads, phase changes, streaming plugins, route approvals, settings migration or release changes.

## Decision and limits

Keep the workshop departure, fork choice and return leg readable from the saddle. Preserve the existing carry, access decisions and land uses. Respect the active waterfront work and eight property holds. This trial follows the authored Old Landing stub through one cell boundary toward Old Mill Creek and stops short of the proposed crossing. The gravel arm is Blue Heron Lane. Home and Hymnal remain separate profiles.

The [editor evidence procedure](DEVELOPMENT_WORKFLOW.md#live-editor-first) applies to the oak, ground material and verge bindings. Keep the graph check offline and use game evidence for streamed support.

The original graph describes possibilities. The current generated yard takes precedence for implemented segments, overrides, access and artwork. The preview labels the historical Graphics B profile as Graphics B. The two new shortcuts call that profile A and the trial B. Use the original launcher or A to roll back. Never point the original profile at the trial files.

## Rebuild privately

Use fresh output directories and the local QGIS Python environment already used by Map C. Run from the checkout root. The trial expects the accepted LandingCorn01 joined profile, adjacent first-loop and working-land material, and the private Groundwork source. Do not overwrite the playable tree. Substitute a fresh experiment root for replay, pass the corresponding network path explicitly and compare the regenerated hashes before using it.

```powershell
$world = 'Saved/SaddleGap01/Flint County'
$control = 'Saved/LandingCorn01/Joined'
$trial = 'Saved/Expansion01'
python -B Tools/MapC/network.py $world "$trial/Survey"
python -B Tools/MapC/expansion_boundary.py $world $control "$trial/Ready"
python -B Tools/MapC/expansion_pages.py "$trial/Ready/Yard" --cells 2005 --network "$trial/Survey/network.json"
python -B Tools/MapC/expansion_pages.py "$control/Yard" --out "$trial/Pages" --network "$trial/Survey/network.json"
python -B Tools/MapC/test_expansion_pages.py -v
python -B Tools/MapC/expansion_boundary_test.py $world $control "$trial/Ready" "$trial/Study"
python -B Tools/MapC/expansion_survey.py --out "$trial/Survey" --candidate "$trial/Ready/Yard"
python -B Tools/MapC/expansion_assets.py
```

The unit test uses the default private paths. Supply matching saved logs to the atlas with `--landing-log`, `--candidate-log`, and `--hymnal-log` to include engine observations. A surface load alone cannot confirm travel over an individual segment. Keep local input manifests, viewer output, launcher profiles and owner feedback private.

## Ownership and contact

Source IDs and stations survive profile-local slots. The original Dairy Road and Creamery Ridge Road do not share identity with the two pilot additions. Slots remain fixed during the trial. Offline tests exercise recycling, capacity, corruption, delayed reads, splits, duplicate identities and edge tolerances. Do not serialize a live slot or assume this implements county-scale save migration.

Only the opt-in combination of Performance 02, a pilot profile and `-Expansion01` reads the contact manifest. Use the tested Graphics 01 B flags with the paired generated Yard and Landing.bin. CRC guards on materials deliberately reject a different generation until reviewed. The importer retains original source geometry in metres, positive south in the game. Use actual triangle bounds. Placement temporarily needs a complete lookup, which is discarded before riding. A contact leaf opens only after disk, size, checksum, parent, coordinate, station, material and lookup validation. A worker owns decode, the game thread transfers ownership and advances the generation. Failed reads retain existing support and block unsafe entry until restart.

In this test a 170 m request margin covers the 116 m accent cutoff with 54 m to spare. At an illustrative 40 m/s, even a 100 ms read travels 4 m and a 25-frame vegetation preparation at 60 Hz travels about 17 m. A two-second look ahead, velocity-dependent guard, recovery pose, pending destination and 235 m retirement margin account for approaches, direction changes and mirrors. These are provisional for one cell. Retirement discards obsolete work on completion. It does not interrupt an operating-system read. The existing shadows, camera, controls, asphalt and gravel dynamics are unchanged.

The new independent seed stream regenerates shade and dry-ground accents from existing plant anchors with slope, cover, surface and clearance filters. It uses the existing #58, #59 and #71 mesh bindings. Components have no collision. Existing skyline, stem collision, global surface arrays, water, world metadata and mesh packages remain shared. The exporter still joins the original woodland and the scene still creates all its geometry. The placement lookup is a startup cost. This is a partial residency proof. Actual GPU deallocation, county-scale scheduling, multi-channel drainage, long-range horizons, and dynamic ownership across multiple simultaneous cold districts remain open.

## Verification

Use the managed private runner, with no editor, other game or personal ride active. Build MotorcycleSimulatorEditor Win64 Development. Use the normal Map C route 11 runner with `-CountyTest -SaddleCheck -MapCDrive -MapCRoute=11 -VergeSettle -PaceSingle -MapCReal -PaceMetrics` and an isolated profile for every run. A signed `-VergeRoad` and `-VergeFrom` select the powered approach. Compare FC-0022 from 90 m, first arrival on 68 from 350 m and both directions across 563.425 m. Measure fresh mirror images separately via `-P2Delivery`. The seek-hour option runs the clock. Use `-GoldenHour` or `-CountyDaylight` without a seek for fixed light.

Additional mutually exclusive diagnostics under those test flags

* `-ExpansionViews` parks at matched rider views. Only the first is available in A.
* `-ExpansionRoundTrips` drives an accelerated sequence of contact probes and parked poses. It does not simulate ten physical rides. Check memory, active groups, collision rays, generations, fresh and stale recovery on each leg.
* `-ExpansionFault -ExpansionDelayMs=300` tests cancellation on reversal and a second pending request. In a disposable copy only, flip byte 32 in Expansion-2005.bin, preserve its original manifest, and add `-ExpansionBad` to expect refusal.

The next proposed proof is W14 before W04, plus a separate culvert. Require continuous approaches, safe travel on and under the spans, crash and recovery tests, water and rail checks and representative riding evidence before opening a connection.
