# Materials 01 · source and surface audit

**Control** · Performance 02.1 F at `ab0c60e`, Map C, full Roadside and Vegetation 06. This is the input audit. The Materials 01 engineering report covers the selected candidate, gameplay checks and performance.

## What the rider sees in F

The landing terminal uses **RoadsideLane**. Changing only the county asphalt material would miss it. The archived F run `MShadeF1B` records 9,522 landing cuts with that terminal, 3,971 shoulder lip vertices, 13 road owners including FC-0022 and FC-0063, and 488 faces of **Kickstand** across 43.2 m². These are scene construction records. The contribution of each texture at a particular pixel depends on the masks, distance and lighting.

I checked the package references against [Farm3ESurface](../Source/MotorcycleSimulator/Farm3ESurface.inl), [SaddleScene](../Source/MotorcycleSimulator/SaddleScene.inl), [FlintScene](../Source/MotorcycleSimulator/FlintScene.cpp) and [PaddlesPlace](../Source/MotorcycleSimulator/PaddlesPlace.inl).

| Control path | Source evidence and consequence |
| --- | --- |
| `M_RoadsideLane` | Travel replaces both sealed and loose lane finishes, including the terminal. [The generator](../Tools/MapC/farm3e_art.py) takes two rotated samples of #08. Its already narrow roughness distribution gets another 0.075, centering it near 0.90. The scan supplies little independent finish variation. The 1.56 × 3.12 m repeat for #01 preserves aspect but makes stones 22% smaller than the capture. |
| `M_RoadsideField` | #01, #02, #03 and #07 supplement County vegetation, litter and rock. Farm ownership, roadside masks and root shade determine the mix. Keep these distinctions so exposed soil does not become an apparent driveway. The Asphalt 02 roughness reference also serves as a texture parameter default. Its presence alone does not establish asphalt use. |
| `M_Kickstand` | [The concrete generator](../Tools/CreateCountyArt.py) uses Rough Concrete across 2.7 m with edge grit, saw cuts and scuffs. That repeat more than doubles the apparent scale of the original grain. Keep the concrete readable beside visitor gravel and preserve the working apron and lane on the return ride. |
| Other County paths | `M_Asphalt`, `M_ShowcaseRoad` and `M_LandingSeal` reference both County asphalt scans. `M_Gravel` and `M_Concrete` use separate County triplets. Keep the control and earlier scenes accessible. The active experiment stays inside the existing Phase 4.2 footprint. |

## Local Quixel results

I cross-checked procurement passes 01–04, the materials supplement, individual source notes, local archives and the linked listings. For these nine entries, procurement records show verified claims under Fab Standard. Public listings agreed with the recorded AI permissions and indicated no AI generation. This checks published flags and the owner's acquisition records. It does not establish a new account entitlement. Keep originals, derivatives and imported packages private. The [Fab Standard summary and governing terms](https://www.fab.com/eula) distinguish incorporating assets in a project from redistributing them individually. All existing restrictions remain in force.

All nine ZIPs passed archive CRC verification. I checked JPEG dimensions from the decoded images and areas from archive JSON. Every surface or decal here has separate base color, normal, roughness, AO, bump, cavity, gloss and specular maps. #02, #03, #07, #08 and #13 also have displacement. The decals have separate opacity. Do not infer size from an advertised maximum resolution.

| Source | Local pixels · nominal footprint | Mean roughness ± SD | Before Materials 01 and selection rationale |
| --- | --- | --- | --- |
| [01 Gravel Dirt Road](https://www.fab.com/listings/ceea31b4-4b19-492f-9691-506a0336460b) | 1024 × 2048 · 2 × 4 m | .731 ± .059 | Lane and field. Good dusty body for traffic compaction. Preserve rectangular aspect. |
| [02 Wild Grass](https://www.fab.com/listings/459a98c9-6424-4a96-a625-1d915f153c8b) | 2048² · 2 m square | .830 ± .065 | Lane margin and field. Keep established cover and vary exposed ground underneath. |
| [03 Soil Ground](https://www.fab.com/listings/1e20f0ed-b2ce-46db-8aaa-54d10f56e975) | 2048² · 2 m square | .841 ± .008 | Lane and field. Useful warm fines, weak finish variation on its own. |
| [07 Fallen Oak Leaves](https://www.fab.com/listings/ef487f44-ccdf-4fa0-a2a2-b0a02e0ac9bc) | 2048² · 4 m square | .872 ± .042 | Field. Restrict the dark litter to understory and shaded ground in summer. |
| [08 Rough Asphalt](https://www.fab.com/listings/6a8487fa-3039-4e31-8415-ab27c0f69279) | 2048² · 2 m square | .829 ± .011 | Lane. Strongest fine pavement resolution here. Vary larger weathering and tire polish independently. |
| [09 Curbside Weeds](https://www.fab.com/listings/d87922e7-3131-49b3-bcd7-ae05f3731721) | 14 images at 2048² · plant and billboard UVs | — | Imported mesh variants and maps. Preserve planting. Their atlases cannot tile as roadway. |
| [11 Road Gravel Dirt](https://www.fab.com/listings/ab20521d-66ac-4d9b-a737-9c2316a2b76b) | 2048 × 512 · 2 × 0.5 m | .847 ± .029 | Archive only in F. Tileable grit with 10.0% opaque samples. Suitable for intermittent edge deposits. |
| [12 Asphalt Patch](https://www.fab.com/listings/37d2a808-f78c-40fd-b6fa-c4676ae4b8db) | 2048 × 1024 · 2 × 1 m | .814 ± .040 | Archive only in F. Non-tileable, 29.3% opaque. Use selectively and keep repair cues shallow. |
| [13 Coarse Road Debris](https://www.fab.com/listings/4cd858ab-eea4-4642-8b4d-1bcd20055464) | 2048² · 1 m square | .785 ± .035 | Archive only in F. Non-tileable, 3.5% opaque. Dark isolated stones read as loose debris. Limit to appropriate loose areas or omit. |

Measurements used every 17th pixel from (3, 3), skipping the last two border pixels. For decal statistics, only samples with opacity ≥128/255 contributed. The reported coverage is that threshold's pass rate. Roughness is the linear red channel divided by 255. These are input values before compression, lighting and shader operations.

**Normal orientation.** Across all eight surfaces and decals, correlation of red with the bump sample to the left minus the right was positive (+0.39 to +0.80). Green against the sample above minus below was negative (−0.78 to −0.40). Apply a single green inversion when importing those raw normals into the project's DirectX convention. Also transform sampled normals back from any rotated UV basis.

**Existing imports.** All 15 [Farm 3E selected surface packages](../Tools/MapC/farm3e_stage.py) matched their ArtLab originals byte for byte and their saved transfer SHA-256 values. The Batch 01 inventory reports sRGB default color, linear masks for roughness and linear normal compression **already flipped**. ArtLab's single-material swatches include AO, while the transferred five triplets omit it. The farm and road studies reference the same base scans. The ArtLab Clay and Limestone test materials are authored swatches. They add no independent scan source.

## Existing County stock

All 33 original files matched [the pinned SHA-256 list](../Tools/CountyScans.sha256). The seven relevant sets below have 1024² diffuse, DirectX normal and roughness JPEGs. [The importer](../Tools/ImportCountyScans.py) specifies sRGB for diffuse only and no green inversion. The remaining sets cover oak bark, grey planks, rusty metal and brick. [Poly Haven identifies the assets as CC0](https://polyhaven.com/license). Widths below are approximate from the published pixels per centimetre.

| Existing scan | Width | Best role |
| --- | ---: | --- |
| [Asphalt 02](https://polyhaven.com/a/asphalt_02) | 3 m | Prominent diagonal cracks make a poor continuous repeat. Consider small isolated weathered areas. |
| [Asphalt 04](https://polyhaven.com/a/asphalt_04) | 4.04 m | Broad wear at about a quarter the linear sample density of #08. Useful secondary aging layer. |
| [Gravel Ground 01](https://polyhaven.com/a/gravel_ground_01) | 3 m | Tan, variable aggregate for loose areas. Its normal needs special care. |
| [Rough Concrete](https://polyhaven.com/a/rough_concrete) | 1.23 m | Fine grain for surveyed concrete. |
| [Leafy Grass](https://polyhaven.com/a/leafy_grass) | 2 m | Existing vegetation and distant coverage. |
| [Leaves Forest Ground](https://polyhaven.com/a/leaves_forest_ground) | 1.26 m | Organic transition in sheltered areas. |
| [Rock Face 04](https://polyhaven.com/a/rock_face_04) | 2 m | Existing terrain exposure only. Avoid cliff relief in lanes. |

**Normal bias.** Sampling every 13 × 11 pixels from (4, 8) and converting RGB from bytes to [−1, 1] yielded mean XY of (+.443, −.440) for Gravel Ground 01. The two asphalt scans and Rough Concrete were within .006 of zero. County solids and the kickstand already subtract (+.400, −.396) before scaling. Reusing the raw normal without correction risks directional shading on flat ground.

## Alternatives and exclusions

The local catalog has 74 numbered records across four passes. The materials supplement repeats existing IDs and adds research rows. I checked the loose-file and ZIP member names for surface candidates, both Unreal content trees, the Atlas catalog and the waterfront registry. Filename matching can miss textures embedded inside models. There was no additional private local-assets register in the library root.

- #15 has wet rocky ground and #54 includes building concrete. Both are CC BY model dependencies with uncertain roadway scale. #45 is pipe-specific. None offers a clear advantage over the pinned concrete scan. #19 is a 25 cm non-tileable riverbed growth atlas. #20 is a 2 m cliff with 20 cm of relief. #66 is staged as a dead-leaf FBX without the advertised full map pack. These do not improve the travel surface.
- Existing grass, trees and river-stone roles retain their separate placement and collision ownership. The later vegetation passes provide no compelling road scan. #32 is wishlist-only. Retain all holds including #05, #06 and #14. Soil Ground is #03.
- The Materials Pass 01 and Wider 01 searches list Clean Asphalt, Tarred Gravel, Stadium Limestone Gravel Floor, Gravel 030, road dust, clay substitutes, damage decals and a different patch as research leads. Higher-resolution offerings of existing County assets are separate from the files on hand. No acquisition was made.

For a future supplier brief, first assess the need for **compacted pale crusher run** if tan road dust still dominates. Next consider a **moderately worn chip seal** if the same coarse grain remains recognizable over distance. A **sealed crack mask** is worthwhile only if subtle repairs remain hard to localize. Additional open cracks, heavy damage, bright loose pebbles and duplicate grit would work against this maintained-road study.
