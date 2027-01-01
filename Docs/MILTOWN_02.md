# Miltown 02

Local successor to the Miltown Batch ride at 3e603f6. Use the dedicated Miltown 02 launcher. The baseline profile, previous bakes, staged art and the earlier MT-07 ride stay independent. No handling, rear-view cadence, control, audio or quality setting changes. This checkpoint contains code and documentation. It requires the private engineering workspace and its private data.

## Geometry contract

Use Tools/MapC/Miltown02/Roads.md. On the engineering machine run the following from the private workspace.

    & C:/Dev/Miltown02/Check.ps1

This reproduces a clean surface in Roads/Rebuilds, runs checks and compares hashes with the installed candidate. The normal release path is Generate, Release with seed, then the complete geometry checks. The installer and launcher also verify the manifest. Update expected hashes only after reviewing intentional changes. Never publish the private inputs.

The former nearest-face assignment classified whole triangles across pavement and walk boundaries. The replacement resolves the widths, tangent returns, paths, walks and court in plan, recovers constrained segments on a 5 mm grid, fits one elevation per shared vertex, and samples only inside constrained faces. Tire contact, terrain, vegetation and linework read the final geometry. Separate levels remain at W05 and W16. The final material field also uses the actual union of the connected visitor and working courts. An internal change of road ID used to create false tyre and gravel stripes even with correct contact. The 18 cm earth margin along no-shoulder access roads also carries the signed turf mask on both vertex rows. Leaving either row out exposed a uniform brown line in frames 119 and 142 of the museum run. The renderer now applies the baked court field after legacy lane dressing and checks its length, range and checksum.

Highway 155 has two 3.55 m lanes per direction plus 1.55 m shoulders throughout, including the original tie. At N005 use the inside lane for 60 west. The outside turn yields. The launch remains 32 m west of N005. W16 uses refitted headwalls and markers. Preserve closed and private movements and avoid promoting a test route into a public access decision.

## Runtime evidence

The controlled 56.61 km test completed after correcting the museum approach guide. Initial guidance passed too close to the inside grass on the turn. The regression remains a failure if a wheel leaves the road. Final full runs stopped and restarted three times. Six faster passes covered both lanes each way and both bridge ends. Neither suite dropped fixed steps. The later finish pass is render-only. The private Engineering.md records parked and moving evidence, parity, exceptions and timing separately. Tests use a disposable profile. No personal listening or physical-controller certification is implied.
