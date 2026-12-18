# Flint County art and rendering

## Ride profiles

Start one profile per session. All three use the manual bike, the Sprint 12 heightfield, the same collision ribbon, route IDs, discovery file and controls. The launchers use the project's UE 5.9 Editor game path, TAA and virtual shadow maps with four directional samples and directional resolution bias zero. Lumen lighting and reflections and hardware ray tracing are off in these presets.

| Launcher | Scene | Mirrors |
| --- | --- | --- |
| [County.cmd](../County.cmd) | High. Scanned surfaces, denser woodland and foliage movement, new lighting, river shading, set dressing and bike finishes. | Tinted static glass |
| [CountyShowcase.cmd](../CountyShowcase.cmd) | Daylight with folded foliage, pavement repairs, debris, scanned shoulders, wind ripples, storefronts and drifting cloud shadows. | Live shared rear camera |
| [CountyGoldenHour.cmd](../CountyGoldenHour.cmd) | Showcase in low evening sunlight with longer shadows and warm valley haze. | Live shared rear camera |
| [CountyPerformance.cmd](../CountyPerformance.cmd) | Sprint 12 rendering for comparison or slower hardware. | Original static glass |

Advanced use with `-County` supports `-CountyShowcase` or `-CountyPerformance`. Add `-GoldenHour` to Showcase for low sun. Performance wins if both are present. `-CountyMirrors` enables the shared capture on High. `-NoCountyMirrors` suppresses it on either enhanced profile. Leave ray tracing and Lumen off for comparable timing.

## Sight distance

High and both Showcase launchers request 16× anisotropic filtering and 0.42 tonemapper sharpening. Both Showcase launchers request 112% linear resolution with dynamic resolution off. This adds about 25% more internal pixels than native resolution. Golden Hour limits sky highlights separately from the sun and uses lighter fog starting at 115 m, lower bloom and more skylight in shade.

| Plant group | Previous cutoff | High and Showcase fade interval |
| --- | ---: | ---: |
| Grass | 85 m | 95–145 m |
| Shrubs | 160 m | 195–305 m |
| Roadside trees | 375 m | 440–640 m |
| Far trees | 750 m | 950–1,400 m |
| Canopy | 1,800 m | 2,500–3,500 m |
| Outer forest groups | None | 4,000–5,400 m |

These are configured culling ranges. Terrain, screen size and renderer settings affect visibility. The outer forest uses three kinds of simplified crown clusters without dynamic shadows. Nearer the roads, field margins and upland growth supplement the original planting. The Performance preset keeps shorter plant ranges. All profiles share the larger junction boards.

## Source register

These eleven texture sets are from [Poly Haven](https://polyhaven.com/license) under CC0. Each set uses the 1K JPEG color, DirectX normal and roughness images. The [SHA-256 manifest](../Tools/CountyScans.sha256) identifies the 33 exact inputs. Authored Unreal textures and materials are included for offline riding. Source JPEGs remain under ignored Saved storage. No user photographs, Google imagery, proprietary motorcycle models or audio recordings are part of this art import.

| Use | Set |
| --- | --- |
| Aged pavement | [asphalt_02](https://polyhaven.com/a/asphalt_02) |
| Fine pavement | [asphalt_04](https://polyhaven.com/a/asphalt_04) |
| Shoulders | [gravel_ground_01](https://polyhaven.com/a/gravel_ground_01) |
| Meadows | [leafy_grass](https://polyhaven.com/a/leafy_grass) |
| Forest floor | [leaves_forest_ground](https://polyhaven.com/a/leaves_forest_ground) |
| Exposed banks and limestone | [rock_face_04](https://polyhaven.com/a/rock_face_04) |
| Tree trunks | [jolcham_oak_bark_01](https://polyhaven.com/a/jolcham_oak_bark_01) |
| Timber | [wood_planks_grey](https://polyhaven.com/a/wood_planks_grey) |
| Masonry | [rough_concrete](https://polyhaven.com/a/rough_concrete) |
| Weathered hardware | [rusty_metal_02](https://polyhaven.com/a/rusty_metal_02) |
| Brickwork | [brick_wall_04](https://polyhaven.com/a/brick_wall_04) |

### Sprint 14 botany and sky

[Island Tree 01](https://polyhaven.com/a/island_tree_01), [Pine Tree 01](https://polyhaven.com/a/pine_tree_01) and [Grass Medium 01](https://polyhaven.com/a/grass_medium_01) provide six 1K JPEG diffuse and opacity sources. The [plant manifest](../Tools/CountyBotany.sha256) pins each file. [BuildCountyBotany.ps1](../Tools/BuildCountyBotany.ps1) lays leaf and needle cutouts along seeded stems and assembles grass clumps into two four-quadrant 2048-square atlases. CountyTwigs has smaller leaves for the near field in Showcase. CountyBoughs keeps the outer trees dense at distance. No model files are required. The [Kloofendal 48d Partly Cloudy panorama](https://polyhaven.com/a/kloofendal_48d_partly_cloudy) by Greg Zaal supplies the 4K EXR sky. All are [Poly Haven CC0 assets](https://polyhaven.com/license).

The original 1024 × 512 Radiance copy measured its peak at (614,119) from the upper left. The sky shader maps that direction to elevation 27° and azimuth 231° to agree with the scene sunlight. It crops away the photographed landscape and blends the low sky into county haze. The cloud pattern stays fixed. The fallback retains Unreal clouds. Bike, tree, field and rock geometry is authored by this project.

### Sprint 15 · Golden Hour

[Qwantani Sunset (Pure Sky)](https://polyhaven.com/a/qwantani_sunset_puresky) by Greg Zaal with processing by Jarod Guest supplies the 4K sunset panorama under [CC0](https://polyhaven.com/license). The 1K Radiance reference peaks at pixel (614,238). CreateCountySky.py maps that direction to yaw −19° and elevation 9.4° and checks the EXR SHA-256. FlintScene.cpp aims the light along the incoming ray. The sky image stays fixed in each ride. M_CloudShade varies direct light across the county over time independently of the pictured clouds. The fill, contrast, fog and sun strength are artistic choices. Exposure is fixed and motion blur remains off.

M_Verge blends existing scans and fine debris beside the road. Folded cards reuse the branch atlas and share a center UV seam. M_RiverLight uses screen-space reflections with wind-driven surface normals. Objects outside the image cannot contribute to those reflections. County signage, storefronts and canopies are generated locally. No third-party vehicle or rider models are used.

## Rebuild the art

For a targeted rebuild with existing source textures, use the same commandlet setup below with CreateCountyArt.py -CountyDistanceOnly for M_Ground, M_Leaves and M_Twigs, then CreateCountySky.py -GoldenHour for M_GoldenSky. Sprint 16 reuses the existing licensed scans and sky.

No generation step is needed to ride. For development only, start in a clean project checkout with the Editor closed. From PowerShell at the project root set UE59_ROOT to the engine installation if needed. Rebuilding replaces the generated graph contents. Commit any intentional edits first. The texture importer keeps existing packages.

```powershell
& .\Tools\FetchCountyScans.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\BuildCountyBotany.ps1
if ($LASTEXITCODE) { throw "Branch atlas failed" }
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\BuildCountyBotany.ps1 -Fine
if ($LASTEXITCODE) { throw "Fine atlas failed" }
foreach ($sky in 'kloofendal_48d_partly_cloudy_4k.exr','qwantani_sunset_puresky_4k.exr') {
    $path=Join-Path 'Saved/CountyScans' $sky
    if (!(Test-Path $path)) {
        Invoke-WebRequest "https://dl.polyhaven.org/file/ph-assets/HDRIs/exr/4k/$sky" -OutFile $path -UseBasicParsing
    }
}
$engine = if ($env:UE59_ROOT) { $env:UE59_ROOT } else { Join-Path $env:USERPROFILE 'Epic Games\UE_5.9' }
$editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = (Resolve-Path .\MotorcycleSimulator.uproject).Path
foreach ($step in 'ImportCountyScans','ImportCountyBotany','CreateCountySky','CreateCountyArt','CreateMirrors') {
    $script = (Resolve-Path ".\Tools\$step.py").Path
    $render = if ($step -like 'ImportCounty*') { @('-nullrhi') } else { @('-AllowCommandletRendering','-RenderOffscreen','-noraytracing') }
    & $editor $project -run=pythonscript "-script=$script" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" @render -unattended -nop4 -nosound -nosplash -NoLiveCoding
    if ($LASTEXITCODE) { throw "$step failed" }
    if ($step -eq 'CreateCountySky') {
        & $editor $project -run=pythonscript "-script=$script" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" @render -GoldenHour -unattended -nop4 -nosound -nosplash -NoLiveCoding
        if ($LASTEXITCODE) { throw 'Sunset sky failed' }
    }
}
```

Check the log for material compiler errors, including after loading the game. Run [County verification](TEST_PLAN.md#flint-county) and inspect the screenshots before accepting changes. A fresh machine may compile shaders on its first ride.

## Representation limits

The county is fictional. Vegetation uses deterministic geometry, masked leaves, scanned bark and distance culling. Water uses a flat surface with depth tint from the sampled bed, moving normals, profile-dependent reflections and localized foam. There is no flow simulation. Weather, daylight and ground condition remain fixed. Props on private drives are decorative. These surfaces have no effects on tire grip, terrain support or simulation timing.

The two mirrors share a 576 × 176 rear image refreshed at up to 20 Hz and cropped into reversed views. The capture follows chassis attitude, excludes the bike, omits expensive cloud and shadow effects and stops at 360 m. M_RearFill uses the rear camera's own diffuse base color to recover road detail in deep shade before applying the glass tint. This can brighten shadows compared with the helmet view. It cannot reproduce eye parallax, separate mirror adjustment or a calibrated field of view. Do not use it to assess blind spots.
