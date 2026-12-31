# Miltown and Highway 155

Private Development Editor ride based on local MT-07 r09 revision 1256bed. Use the dedicated launch profile in the containing Miltown directory. This branch requires the installed private district, art and shader inputs. A checkout alone does not contain a playable GIS bake.

## Launch and wayfinding

The latest director instruction moves the start to the northern Highway 60 and 155 junction. Use FC-0007R at forward station 1719.184195 m, 32 m clear of N005 toward Miltown. Follow Highway 60 west over the Flint. Turn right onto Stone Wall, right onto Old Market and right again at the museum sign. The lane ahead is for deliveries. Pull through the tandem bike bays and use the turning head. To recover a missed Stone Wall turn, use Grain and Old Market. Ride-guide.html maps the loop choices. The independent r09 launcher retains the earlier church start.

## Implementation

- The connected network extends FC-0075 past the existing stub, tapers to two lanes, connects W16 and W05, and retains the other eight barriers. Recovery and lane appearance distinguish the two-lane part of 155. Rebuild the county input hashes and power header together after surface changes.
- The Miltown switch adds installed per-host transforms, instanced parts, post seating, grade-fitted fences, dark-time material transitions and two bounded surface finish layers. The legacy network validates first. MillPower accepts the extension in feed order from VL1841 and keeps buried runs out of the cable render pass. The private GIS return stores the 3D service paths.
- Trees use the existing county nursery and paging paths. The optional TreeLedger diagnostic also records the bound instance transform. C03 supports the sight screens. The field treatments use Crops25. Motorcycles retain the prior dynamics, visual stance, panel, mirrors and Motion 02 renderer.
- Test-only MapC route 25 uses signed leg lists and fitted steering and speed targets loaded from MillTrip files. MillLast runs consecutive trips. The script holds the bike at rest in the museum strip before restarting. Verify both tire patches, engine, stability, every signed road and the final recovery. Compact runs batch 112 updates per render, can wait for asynchronous contact pages and must never be used to estimate real-time performance.
- Keep the control and candidate profile folders independent. Private verification outputs, actual installed hashes, omissions and measured results are in the enclosing engineering handoff. Keep profiles, local build inputs, bindings and captured views out of source control.

## Final rendering pass

With Miltown active, components for ValleyArt and Crops25 can leave the render pass beyond the individual instance range plus a conservative allowance for the entire tile diagonal. This keeps all rows and models and their original per-instance ranges. The separate timing pass improved the two established sites relative to the first integrated run. The three new sites still averaged about 47 FPS at 1080p Ultra. See the private Engineering.md for measurements and limitations.
