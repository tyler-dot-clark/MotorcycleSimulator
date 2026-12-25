# Waterfront asset replacement

Canoe Landing is the small test case for replacing art while a ride remains open for review. Tyler reviews the ride and approves any asset acquisition. This workflow uses the existing Development Editor game build and needs no downloads.

## What a placement means

[The bank generator](../Tools/MapC/riparian.py) reads the finished bed, the downstream profiles and the existing vegetation. It finds washed soil, bars, woody banks and sheltered openings from elevation above water, bank grade, cover, nearby stems and distance to the hand carry. A fixed world cell draw per role produces each candidate. The cradle, bridge access, landing and the public road have priority. Ground samples and transforms are local east, south and up in metres.

- The cobble and shingle roles resolve through [the shore registry](../Source/MotorcycleSimulator/Riparian.inl). Each row of `Shore.txt` holds role number, an unsigned 32-bit key from role name and grid cell, east, south, yaw in degrees and variation scale. Duplicates fail the bake. Keep grid pitch and role names stable. A change in the number or order of assets cannot reseed these cells.
- Role 1 is a rounded river cobble, nominally 39 × 28 × 19 cm. Role 2 is smaller gravel, 10.5 × 7.3 × 5.1 cm. The registry accepts 0.5–1.5 times nominal size. Both defaults are decorative, aligned to the final bed, without individual shadows. The runtime positions each center 9% of its height above the terrain so the base stays embedded. The visible surface can change without changing the bed, grip or support.
- The existing woodland pipeline supplies the other roles. Mature hardwood, streamside scrub, sedge, exposed roots, timber, twig and leaf litter resolve to existing nursery codes in `Woods.bin`. The woodland renderer retains its established page, shadow, collision and distance rules. Sedges and scrub use available vegetation surrogates. Living cover supplies soil variation without a second collision layer.

## Try another look

Use the [waterfront](CANOE_LANDING_WATERFRONT.md) profile. Duplicate a local launch shortcut and append a space and `-ShoreMesh` to the target after its existing arguments. Never edit the accepted shortcut. The engine sphere already used by the project is deliberately uncomplicated. Flattened, darkened and instanced as the cobble role, it makes a clear comparison with the broken rim and faceted cap of the procedural version. No bespoke scanned static cobble is present in the project. `-ShoreMissing` instead requests an absent asset to exercise the fallback. Remove the extra argument to restore registry defaults. These switches act only in a loaded waterfront.

Park beside the launch and inspect a gravel pocket on both sides of the waterline. Check the creek from below the timber too. Compare the same look direction in daylight and with the headlamp at night, then inspect the reverse view in a mirror. Look particularly for levitating edges, clipping, a wrong long axis, shiny cut faces, heavy overdraw and sudden silhouette changes. A good bounds fit cannot guarantee that a mesh has rock where a model's bounding box suggests.

The two `Shore role=` lines in the UE log report instance counts, the number using static art, procedural fallback count, placement and ground digest, and worst accepted local bounds error. For a reproducible test, run the two looks against one bake. Use QGIS Python and pass the two actual logs in this order.

```powershell
python -B Tools/MapC/riparian.py Saved/Land10/BaseFinal Saved/Land10/ReviewFinal
python -B Tools/MapC/riparian_check.py Saved/Land10/BaseFinal Saved/Land10/ReviewFinal --logs $ordinary $alternate
```

Only run the first command to create a **fresh** output directory. The second checks untouched source data, regeneration, waterline populations, protected openings, four corruptions, role identity, accepted bounds and unchanged shingle placement. A different art path should require neither command to regenerate the playable data.

For the separate creek pass run the same generator with `Saved/Land10/BaseFinal Saved/Land10/ReviewBanks --creek`. This adds clustered cobbles, ferns and scrub and shortens grass only near the narrow stream. Run the checker with `Saved/Land10/BaseFinal Saved/Land10/ReviewBanks --compare Saved/Land10/ReviewFinal` to verify the central 2.2 m stone clearance, existing placements and main river remain intact. Use logs from that same bake for an additional mesh comparison.

## Register, evaluate and remove a local mesh

1. With Tyler's approval, import a licensed Unreal static mesh into a local content folder excluded from publication. Verify the folder is ignored before importing. Keep the download, examples, textures and materials private unless separately cleared. Use the project's Unreal version. Open the mesh in the Static Mesh Editor and check dimensions in centimetres, pivot, LODs, material slots, normals and texture memory. Keep the visible stone free of unrelated ground planes or other props.
2. Copy the asset reference. In `Shore::Models` replace just the selected role's empty path with its object path such as `TEXT("/Game/Local/Bank/Stone.Stone")`. Drop any class prefix and quotes around the copied reference. This one registry lives outside GIS and scatter code. Preserve role number and intended dimensions. Recompile the editor target and run the same data without the demo switch.
3. Use `Orientation` to map the source axes to +X long and +Z up. Prefer multiples of 90 degrees. The resolver centers the local bounds and fits each axis to the requested size. A residual `PivotM` offset in role-frame metres allows minor corrections up to 10% per axis. Check source proportions before accepting nonuniform scaling. Invalid, missing, empty and misaligned fits use procedural art. Accepted oriented box size must agree within 1 mm on all axes. The generator's chosen scale range must remain within registry limits.
4. Keep `FollowBed` enabled for stones. The optional ISM has no gameplay collision or navigation influence. Both current roles are decorative. Any future use of `IndependentCore` needs separate review of the axis-aligned-in-height crash proxy on slopes in both looks. It never supplies tire support. Keep `Cast` off for tiny details unless a matched shadow budget supports enabling it. Zero fade distances preserve native mesh LOD with no extra distance cut. Enable a nonzero interval in centimetres only after verifying a compatible per-instance fade material and approach from both directions. Procedural stones use the normal terrain tile batching.
5. Compare counts, original and alternate captures, CPU, GPU, memory and shadow warnings before adopting. Keep the original copied profile, check the fallback and ride over and under the bridge again. For packaged delivery a later assignment must include any optional soft paths in cooking and confirm redistribution rights.
6. To remove a look, clear its registry path and recompile. Check that the procedural count returns and the old placements match. Use the editor's reference viewer before removing any content. Preserve Tyler's source files.

## What still needs engineering

The generic static replacement demonstration covers the two stone roles. Bark and wind-responsive vegetation need canopy envelopes, persistent shadow frames, separate crash proxies, material wind compatibility and distance tests before direct Fab swaps. Canoe cradles, boat racks, building assemblies and bridge parts need sockets and stable anchoring to surveyed support and traffic clearances. Roads, ramps and decks need an independently verified tire surface. Terrain and river finishes need compatible UV, depth, flow and light inputs. None should be replaced by importing a marketplace scene wholesale.

For this bank the highest value future assets would be varied native sedge and wet-ground understory, then a small regional set of scanned creek stones and driftwood with intact root flares, then a weathered canoe with realistic gunwales. Repeated grass silhouettes and simplified bark reflect source quality. Brush hiding the launch is a placement issue. Bright water, missing depth or a disappearing shadow needs rendering work before choosing another model.
