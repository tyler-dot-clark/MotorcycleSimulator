# Rebuild Miltown 02 roads

From a PowerShell prompt on the engineering machine, use this one command.

    & 'C:\Dev\Miltown02\Roads\BuildRoads.ps1'

The source-only mirror depends on the original private data directory. The command uses QGIS 3.44.16 Python. Each run makes a fresh directory under Rebuilds, copies only the active generator inputs and source, regenerates the footprint and constraints, bakes the master surface and page index, drapes paint, checks the installation hashes and runs the geometric gates. It never overwrites the ride, the baseline, an earlier test directory or a live Payload. Allow roughly 1.5 GB of disk space and a few minutes per run. Proof.json identifies any changed output. Review.html inside that run is the offline comparison. Use the copy next to this guide for the delivered run.

Use the local private inputs Cut.npz, Parcel.geojson, Controls.geojson, Return/Installation.csv, the original Miltown.gpkg and its control rasters, the MT07Ride yard, the unmodified first Miltown ride, the ValleyLife/Fit helper library and the Miltown02 test guides. Never stage those inputs in source control. The stop bars use only ML-control approach IDs. Control supports and the sign and utility inventory are supplied separately.

## Generation sequence

* Generate.py isolates each invocation, drives Release.py and refuses a mismatch against the registered 56-file candidate. Bake.py calls Footprint and Conform before fit. Graded parcels, arm widths and class priority determine the final boundaries. The 5 mm grid is for construction. Dense sites are cut into the triangle graph by exact edge recovery. Keep the direct support tags and the foliage mask tied to this output.
* V4 and Court adjust elevations only. Portal maintains distinct W16 inlet and outlet lips. Drain keeps the complete bank above the covered passage and forbids motion of any travel or apron vertex. Assemble4d, Contact and Index rebuild the physical patch and its pages. Mark samples the serialized surface, breaks ribbons at unsupported material, subdivides long triangles through changing grade and then writes the stream. It retains the existing 4 mm film and reports dropped curb ends. There is no secondary asphalt plane.
* DrainCheck probes 1,092 cover locations from inlet to outlet, rejects uncovered roof over 3 mm and requires 560 mm minimum highway cover. Verify checks continuous surface area, topology and class disagreement. Survey checks arm and approach coverage and independent two-way edge displacement between vertices. Wheels checks contact at both deck ends, highway ties, drainage and the signed trip guides. Fixtures checks 16 windows from both native road files. The old bad cases must still demonstrate a difference. See Return/Readme.md for tolerances, exceptions and the full atlas schema.
* Edit future regions at the plan inputs and the shared generator. Avoid restoring whole-face midpoint overrides or radial intersection fills. For intentionally changed output, inspect a separate build and register its hashes in that successor workspace before acceptance. Never weaken the reference checks to accept a changed delivery. The current local control files remain private.

## Delivery

Payload/Profile/Yard is the only road overlay for this candidate. Other folders are staged or historical. Development retains retired helpers for provenance only. Current PM data lives in Return. Do not combine another Roads patch with this replacement. The local test viewer is plan geometry from the serialized data. Use engine frames for actual eye-level appearance and rolling motion.


The release also generates MillFinish.bin from the final surface. Finish.json documents this display-only layer. It uses one weight per shared vertex at the ends of roads 98 and 104, including adjoining ground. Only the outside grass and actual asphalt/gravel joins receive margins. Drive ownership and contact are unchanged.
