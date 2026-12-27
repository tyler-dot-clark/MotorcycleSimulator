# Farm 3E visual trial for Flint Bend

Tyler reviews this local, default-off Phase 4.2 comparison. It leaves roadway design, public access and phase sequencing alone. The [world decision check](WORLD_DIRECTION.md#design-decision-check) informed three decisions. Use a visible, two-way surface cue that agrees with the front and rear wheels. Keep the farm, visitor parking and pedestrian crossing legible as different places. Stop at the populated Yard07 area and leave all promotion decisions to Tyler.

## Roadside 01 interactive study

Tyler reviews this reversible Phase 4.2 correction on the same verified Yard07 inputs. The rider principle requires visible surface changes to agree with tire contact in both directions. The World Bible favors an open working valley, with Canoe Landing legible as a public gravel turn. Roadmap Phase 4 limits this pass to the existing neighborhood. No new roads, terrain bake, changes to the training lot or automatic adoption. The next decision is Tyler's ride review.

Use the Farm 3E B setup below. Run the county material recipe with both `-Farm3EOnly -Roadside01` to generate the five private M_Roadside materials. Leave the prepared oak, the two ordinary Farm materials and both rides untouched. For interactive play add `-Roadside01` to the B game arguments only. The local console-free shortcut is `Saved/FlintCounty3E/Roadside 01.lnk`, outside the original Rides pair. It uses the same seed verification and per-session profile copies.

Compare `./Tools/Preview.ps1 -Area Roadside -Variant B` with that command plus `-Roadside01`. Check the field at Workshop Drive, the gravel margin and the approach and return at Canoe Landing. Require continuous clipped cover, clear tire paths, no sudden growth ring in motion, original access and collision checks and matching wheel contacts. Use the short FarmClip windows and route 6 for a timing spot check. Keep the North Alabama field reference private. Look for the sequence of clipped lip, shaded low point, far bank and bending cut runs.

The new grass follows existing triangles. Cover 0 dominates the sampled field. Existing harvested parcels keep their independent hay pass. The lighter blade subset extends about 37 m across eligible ground and fades over 21–58.8 m from the eye at the comparison preset. Farm 3E clumps remain accents. No visual-only ditch or traction edit is involved. The approved oak supplies scanned leaves and bark, with reshaped high forks and tapered crowns plus a porous distant interior. These are stand-ins for distinct species. Decorative field stones are excluded separately from mapped river stone and vehicle obstacles.

## Reproduce the pair

Use the existing UE 5.9 Development Editor setup and the accepted Yard07 files. The personal, ignored inputs are prerequisites. This feature does not supply a redistributable map, recordings or a packaged executable.

1. Verify the [original Boathouse comparison](BOATHOUSE_ARTLAB.md) with `./Tools/MapC/RideArtLab.ps1 -CheckOnly`. Use the accepted B profile with both crop rows. No ArtLab project is required to play.
2. On a clean personal setup, follow the local preparation steps below. Use the [county material authoring procedure](COUNTY_ART.md) with `Tools/CreateCountyArt.py` and the additional `-Farm3EOnly` flag after staging and preparing the dependency set. This creates M_Farm3ELane and M_Farm3EField in the private County folder. No laboratory lighting, level or external project mount is required. Never stage generated packages in Git.
3. Close other Unreal sessions and build with `./Tools/VerifyFireTowerM5.ps1 -Stage Build`. Run `./Tools/MapC/RideFarm3E.ps1` from the project root. The same command with `-CheckOnly` verifies the generated pair without launching. The generator refuses a changed manifest, mismatched launcher receipts and extra shortcuts. Preserve prior outputs under a separate review directory before deliberately changing a provisioned set.
4. Open exactly one shortcut in `Saved/FlintCounty3E/Rides`. Each session starts from a verified private copy. Exit and launch A to restore the control. Nothing persists between A and B. The two launchers use the same binary and flags except for the independent session directory and `-FlintCountyFarm3E` on B. The original Boathouse pair still controls the earlier crop trial independently.

## Local preparation and rights

Only prepare this content with locally verified rights, the two procurement manifests, original source notices and the approved Farm 3E zinc-gate version of ArtLab. Close other Unreal instances first. Preserve existing prepared folders. The code in Git alone cannot reproduce the licensed visuals.

1. From the simulator root run `python -B Tools/MapC/farm3e_stage.py <ArtLabProjectRoot>` for the source list digest. Review the recursive dependency list, license notes and ignored destination paths. The local comparison uses 93 packages. Pass `--approved <reviewed-digest>` to copy into an absent, ignored Content/ArtLab. The tool checks hashes, refuses a project dependency outside the subset and opens new files exclusively. The optional `--extend` is only for a reviewed superset of a prior staging manifest. Do not use it to overwrite a modified package.
2. In the development project run UnrealEditor-Cmd with `-ExecutePythonScript=<absolute-path-to-Tools/MapC/farm3e_prepare.py> -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -AllowCommandletRendering -RenderOffscreen -noraytracing -Farm3EOnly -unattended -nop4 -nosound -nosplash -NoLiveCoding`. This stage needs the editor subsystem. It audits references and creates the detail reductions, fading, plant normals and owner-relative fitting materials on the copies. Check Prepared.json, build the county materials separately and verify compiled shaders in a new game log. Staging success alone is insufficient.
3. Retain the acquisition notices. Asset 04, [Northern Red Oak by SachinGames](https://www.fab.com/listings/3ccde119-1eef-4e5a-8962-877f5873a472), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), is triangulated, shaded using bark and leaf textures, masked, instanced with varied transforms and reduced to five detail levels. No endorsement implied. Other selected assets remain subject to their individual local records. Do not distribute the Unreal packages, inspection captures, recordings or inventory. Keep held items excluded.

## Implementation boundaries

- `Farm3ESurface.inl` checks the accepted input identities and optional materials at scene construction. A rejected study leaves the native presentation in place with a reason in the log. Refresh those identities only after re-auditing a changed GIS bake. No bake is modified. The opt-in is Development Editor only.
- The renderer consumes existing triangles. It sends road offset and width, signed distance to the actual class seam and private gravel depth to `farm3e_art.py`. The last is derived from unmatched perimeter segments of the turn/drive union, indexed in three-metre cells. It does not assume that a private track has a road station. The original color and use maps carry the actual apron, sweep and court layout. The trial keeps the concrete, water, rock, deck and terminal paths. It changes neither the query mesh nor its normals.
- `Farm3ECover.inl` and `Farm3EPlants.inl` add locally seeded templates to the existing streaming queues. Geometric exclusions include contact faces, equipment space, water, homes, openings, stems and hay stacks. Stubble is restricted to harvested ground. Green, dry and weed variants use the selected lab meshes. Check FarmPlants.csv for positions and page ownership. Aggregate is visual only.
- `Farm3EOaks.inl` and `SaddleWoods.inl` replace selected deciduous crowns with instanced SM_Oak. Use the five mesh levels, the native distant representation and original collision. Keep conifers, protected dogwoods, site visibility, established terrain and tree ownership. Inspect the inventory lines alongside images. A registered instance, a recently rendered component and a tree visible in one frame are different measurements.
- `Farm3ECraft.inl` uses the actual hay mesh and lab wood, zinc, metal, oxide, recess and hardware finishes. Boards, roofs, leaves and hinge details are reconstructed relative to each owner. A complete downloaded barn would change its footprint.
- `Farm3EPlaces.inl` dresses each owner in its existing frame. Open zinc leaves keep their original collision boxes. The doors and porch are decorative. No new interior, road or destination exists. The carry bearings stay unchanged.
- `MapCChecks.inl` stages helmet witnesses. `MapCDrive.inl` provides optional unscored motion and wheel ledgers. The Editor patch result records the face returned by the existing query. Grip, surface selection, controls and the dynamics equations are untouched. The live wheel surface used by the environmental mixer is recorded before acoustic mixing, so this is not a comparison of audio samples.

## Audit a review

Use `Tools/SaddleGap/verify.ps1 -Personal -Farm3ESeed` with the same data and travel flags as the launchers. Never reuse labels. Keep automation captures, drive traces and normal timing in separate runs. Add `-FarmInventory` on the B survey passes only. The local engineering handoff includes the invocation lists. Do not run multiple Unreal sessions. This viewer expects the FC3Rev label set, including Ride2B and Barn2B, and links back to the rejected FC3RideB public turn. A subsequent trial needs its own namespace and matching label lookup in the reader.

```text
python -B -m unittest discover -s Tools/SaddleGap -p "test_*pacing.py"
python -B Tools/SaddleGap/farm3e_pacing.py --labels FC3RevA01 FC3RevB01 --output Saved/FlintCounty3E/FinalPace.json
python -B Tools/MapC/farm3e_tracks.py
python -B Tools/MapC/farm3e_verify.py
python -B Tools/MapC/farm3e_review.py
```

The last three commands use a local Python with NumPy and Pillow. Before rebuilding the viewer, retain the pre-build Reference.json, three-way Barn.html and Engineering.md. Use `farm3e_map.build` with the final B ride log and its plant ledger. Run `farm3e_manifest.py` with that CSV, ArtLab project, procurement directory and all final B survey logs. Do not mix revisions. Review mismatched page counts, held items and missing texture bindings. Keep the sibling SaddleGap01/Runs directory intact for full-resolution links. The broader, legacy county atlas is deliberately unavailable on this experimental network.

Proposed adoption gate after Tyler's ride: revisit any visible transition at fixed helmet pose, confirm input provenance on the next approved bake and repeat the matched performance and contact audit before changing a default.
