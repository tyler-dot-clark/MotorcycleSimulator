# Flint County art and rendering

## Ride profiles

All launchers use the same manual bike, Sprint 12 heightfield, collision ribbon, routes and controls. The startup choice determines the available scene assets. F5 switches skies and adjusts rendering during an enhanced ride. The launchers use UE 5.9 Editor game mode with virtual shadow maps. Lumen lighting, Lumen reflections and hardware ray tracing remain off.

| Launcher | Scene | Mirrors |
| --- | --- | --- |
| [CountyRide.cmd](../CountyRide.cmd) | Showcase with saved settings. First start uses daylight and Ultra. | Live shared rear camera |
| [County.cmd](../Tools/Presets/County.cmd) | High. Scanned surfaces, denser woodland and foliage movement, new lighting, river shading, set dressing and bike finishes. | Tinted static glass |
| [CountyShowcase.cmd](../Tools/Presets/CountyShowcase.cmd) | Daylight with folded foliage, pavement repairs, debris, scanned shoulders, wind ripples, storefronts and drifting cloud shadows. | Live shared rear camera |
| [CountyGoldenHour.cmd](../Tools/Presets/CountyGoldenHour.cmd) | Showcase in low evening sunlight with longer shadows and warm valley haze. | Live shared rear camera |
| [CountyPerformance.cmd](../Tools/Presets/CountyPerformance.cmd) | Sprint 12 rendering for comparison or slower hardware. | Original static glass |

Start with `-County -CountyShowcase` to use the saved light, or add `-GoldenHour` or `-CountyDaylight` for an explicit starting value. These flags do not lock the in-game choice. Legacy `-CountyPerformance` wins if both scene flags are present. `-CountyMirrors` enables the shared capture on High and `-NoCountyMirrors` disables it on either enhanced profile.

## Environment and graphics

Press **F5** to pause. Use the mouse or arrows to change the highlighted value. **Enter** applies and saves. **D** stages defaults. **B** runs the engine's short synthetic benchmark, which can briefly stall the viewport. The recommendation only changes the draft. **Esc** or **F5** closes and discards pending edits. Release controls to rearm. The controller also maps the open panel to D-pad, bottom face button for Apply, right for Close, left for Defaults and top for Benchmark. The same settings are available in Pause → Display & Graphics. In Rendering, press A on the preset row to reapply it. In F5 use RB, R or the quality label. Reapplying Ultra selects 30 Hz while preserving the existing Ultra quality tier. Saved refresh overrides are respected on load.

Settings live in `Saved/County/Graphics.json`. Missing, malformed or unsupported files load defaults. On Windows a complete replacement must succeed to commit. An unsupported file is preserved. The simulator shares the settings between enhanced launchers, independently of bike tuning. Live mirror availability follows the launcher.

| F5 preset | Reconstruction | Scale | Grass and tree ranges | Shadow rays | Rear limit |
| --- | --- | ---: | ---: | ---: | ---: |
| Performance | TSR where supported | 75% | 51% | 1 | 10 Hz |
| High | TSR where supported | 90% | 78% | 2 | 15 Hz |
| Ultra | TAA | 100% | 100% | 4 | 30 Hz |
| Cinematic | TAA | 112% | 119% | 6 | 30 Hz |

F5 Performance changes rendering within the existing scene. The separate legacy launcher also omits enhanced assets. Scale is 67–120% of output dimensions. Grass and tree controls change culling distances. Shadows also lower directional resolution on the two faster presets. The benchmark suggests Ultra at GPU index ≥260 and CPU ≥135, High at ≥180 and ≥90, otherwise Performance. These are provisional hardware heuristics. Use actual ride frame times to choose.

Daylight and Golden Hour switch between two fixed panoramas with matching light and fog. Sun intensity runs from 50–150% of each sky's base, valley haze 0–180%, cloud shade strength 0–100%, nearby plant motion 0–200%, and exposure −1.0 to +1.0 EV. Cloud shade controls the shadow on the ground. The clouds in the photographed sky remain fixed.

## Hardware compatibility

The current adapter and shader platform determine availability of [Unreal TSR](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine). Unsupported saved TSR selections return to TAA at 100% or higher. The renderer never synthesizes intermediate frames. This project ships without optional vendor plugins. At Sprint 17 review [NVIDIA](https://developer.nvidia.com/rtx/dlss) restricted its UE 5.9 beta to Preview 2, and [AMD](https://gpuopen.com/learn/ue-fsr/) documented support through 5.8. Recheck before introducing DLAA, DLSS or FSR. Validate the exact engine build, licensing and runtime capability detection first.

## Sight distance

Enhanced launchers use 16× anisotropic filtering, 0.35 sharpening and fixed scale. The table below shows Ultra fade distances. Golden Hour limits sky highlights separately from the sun and uses lighter fog starting at 115 m, lower bloom and more skylight in shade.

| Plant group | Pre-Sprint 16 cutoff | Ultra fade interval |
| --- | ---: | ---: |
| Grass | 85 m | 95–145 m |
| Shrubs | 160 m | 195–305 m |
| Roadside trees | 375 m | 440–640 m |
| Far trees | 750 m | 950–1,400 m |
| Canopy | 1,800 m | 2,500–3,500 m |
| Outer forest groups | None | 4,000–5,400 m |

These are configured culling ranges. Terrain, screen size and renderer settings affect visibility. The outer forest uses three kinds of simplified crown clusters without dynamic shadows. Nearer the roads, field margins and upland growth supplement the original planting. The legacy Performance launcher keeps shorter plant ranges. All profiles share the larger junction boards.

[CountyMeadows](../Source/MotorcycleSimulator/CountyMeadows.cpp) fits pasture, timothy and rush clumps to local slopes. Groups of crossed grass strips and seed stalks extend from roughly 9–88 m beside roads. M_Ground uses matching swales, grass, cut hay, soil and filtered crop rows to carry detail farther. It leaves physical terrain untouched. [ValleyGroves](../Source/MotorcycleSimulator/ValleyGroves.cpp) reserves a broad corridor around roads for branched trees, with open and woodland habits. Solid, shaded cores and atlas sprays cover longer views. The foliage shader uses softened normals and decreasing backlight at distance. Sprint 17 reuses the CC0 branch, bark and ground sources below. All tree geometry remains procedural.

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

For a targeted rebuild with existing source textures, use the same commandlet setup below with CreateCountyArt.py -CountyDistanceOnly for M_Ground, M_Leaves, M_Twigs and M_CloudShade. CreateCountySky.py -GoldenHour separately rebuilds M_GoldenSky.

Use `CreateCountyArt.py -CountyLampOnly` with the rendering commandlet options below to author only M_Headlight. This original angular mask has no source texture or external dependencies. The bike provides separate parameter sets for dipped and main optics.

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

The two mirrors share a 576 × 176 rear image refreshed at up to the selected 10–30 Hz limit and cropped into reversed views. The capture follows chassis attitude, excludes the bike, omits expensive cloud and shadow effects and stops at 360 m. M_RearFill uses the rear camera's own diffuse base color to recover road detail in deep shade before applying the glass tint. This can brighten shadows compared with the helmet view. It cannot reproduce eye parallax, separate mirror adjustment or a calibrated field of view. Do not use it to assess blind spots.
