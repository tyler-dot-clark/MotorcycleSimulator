# Flint County from Above

[Ride controls](../README.md#xbox-free-ride) · [Acceptance](CURRENT_SPRINT.md) · [Measurements](DEVELOPMENT_LOG.md)

## First ride

Release Back by itself or press M. From Pause choose Map. The motorcycle is the white arrow with a mint edge. Dark pins are destinations. Use X for the county, then cycle with RB until you see Fire Tower. Press A to request **Ride from here**. The default is Cancel. Press right and press A again. Release the controls after the fade. Start the engine if needed. The bike faces out from a marked bay. Recovery returns here until the safe pose advances.

| Task | Xbox | Desktop |
| --- | --- | --- |
| Pan and zoom | Left stick and LT / RT | Drag or arrows, wheel at pointer or minus / plus |
| Focus | D-pad by direction, LB / RB in order, A for nearest | Click a pin, Page Up / Down, Enter for nearest |
| Fit or recenter | X or Y | X or Y |
| Request, then confirm | A, right, fresh A | Click both actions or Enter, right, fresh Enter |
| Cancel, close card, return | B in stages | Esc in stages |
| Reduce motion for this session | Right stick click on map | F6 on map |
| Inspect imagery without overlays | — | O |

The map uses real time while the riding simulation is paused. Back+B and K retain emergency priority. Normal travel eases in and fades over 340 ms before handing the request to the bike. Reduced motion removes the camera easing and shortens that fade to 120 ms. Throttle, manual engine control, handling and lights stay with the riding systems. Release the controls before resuming. Traffic and routing are absent. The store has the same actions as every other destination.

## From county geometry to the map

The original [county](FLINT_COUNTY.md) is authoritative. X increases east, Y south. FCountyProjection converts Unreal centimetres to metres and maps metres to screen pixels relative to the camera center. The view, clipped roads, pins, pointer and heading share that convention. Small offsets keep overlapping icons accessible. The screen-space hit targets follow the rendered pins. Read the live labels and the scale bar for size. Maximum zoom covers 180 m vertically.

The offline survey captures terrain height and cover every 3 m, projected triangles from the constructed county and instance locations. The CPU baker draws a fixed summer overhead view with directional relief, shadows, individual crowns, fields, surface variation and water. These details are interpretive. This is neither real satellite photography nor a one-for-one reproduction of every blade of grass or the current time of day. The six postcard views are actual Unreal camera captures of the locations. The concept art and brief are not runtime assets.

The square spans 12,288 m centered at the origin. The 1,536 px overview is a fallback. Higher levels use 768 px cores and two guard pixels per side. At 4, 2 and 1 m/px all tiles are available. At 0.5 and 0.25 m/px the pyramid covers road corridors, including parking. Remote areas retain the last detailed parent. No extra scene camera runs while riding.

The 770 m riding inset uses the complete 2 m/px grid up to 385 display pixels wide, then the 1 m/px grid. At 1080p it samples 385 source pixels across 336 display pixels. Request visible tiles before a 128 m margin in every direction. Roads and icons retain the same projection. After a jump, the overview can show briefly while the local tiles load. Verify at least one source pixel per display pixel in the settled starting and arrival views at 900p and 1080p.

FCountyImagery reads the catalog on setup. Four worker jobs at most read and decompress JPEG data. Poll accepts at most two uploads per call. The 54 texture entries hold the overview, six previews and up to 47 reusable tile textures. The nominal decoded pixel surfaces total about 124 MiB before transient staging, driver overhead or copies. This bound is separate from the entire game's measured working set. Parents draw first and visible tiles have priority over a one-tile margin. A rapid change of scale can briefly show a coarser image.

## Rebuild

Build Development Editor using the [README](../README.md). Close any running verification first. From the repository root run the following with the existing UE 5.9 and Visual Studio tools.

```powershell
.\Tools\BakeCountyAtlas.ps1 -Preview
.\Tools\BakeCountyAtlas.ps1 -ReuseSurvey
.\Tools\VerifyAtlas.ps1 -HD
.\Tools\VerifyAtlas.ps1 -Travel
```

For a fresh full bake run `.\Tools\BakeCountyAtlas.ps1` without switches. The first command above gathers the survey and preview views. Reuse is for iterating on shading from that same local survey and its six captures only. Regenerate after changing terrain, road samples, water, aprons, structures, foliage placements, capture poses or destination IDs. Keep the raw binary, executables, captures and user saves in ignored locations. Check the inventory against the catalog for stale tiles. The versioned runtime images and catalog in Content/Atlas/v1 ship together. A change of layout, projection, world span or tile format requires a version bump across the tool, loader, package checks and DefaultGame.ini.

## Arrival contract

[CountyDestinations.cpp](../Source/MotorcycleSimulator/CountyDestinations.cpp) assigns a stable ID to each bay. The order is Valley Store (AB), Fire Tower (JD), Canoe Landing (KL), Old Mill (LA), Milltown (WH) and Lookout Dam (SJ). Resolve from the frontage frame and stripe spacing. Validate the apron, grade, wheel supports, motorcycle corners and a blocking sweep all the way out. If the bay fails, stay on the map with the old pose intact. No lane fallback.

The map supplies an ID. The pawn owns recovery, engine state, kill priority, pending jumps, camera and reset count. Travel starts stationary in neutral and never awards visit credit. Leave the lot and ride at least 25 m on a road to earn discovery. Continue to use Saved/County/Visited-v1.txt.

## Regression

Run VerifyAtlas at 1600 × 900 and with -HD for 1920 × 1080. Add -Windows with the packaged Windows directory to repeat offline. Inspect Overview, Medium and MediumRaw, Bridge, Lot and Raw, Card, Confirm, Arrival, Ride and Minimap. Inspect roads over water, parking stripes and roofs, tree lines and seams. Check the rider and active pin remain distinct. First HUD observation measures until the next tick with drawn pins, with the riding overview already requested. It excludes full-resolution convergence and display latency.

The rendered test drives controller events, mouse and keyboard through the player experience. The separate -Travel test uses a disposable user directory, a fixed clock, six powered exits and a second process to check discovery. Full also runs network, input, experience and performance checks. Keep a physical controller pass separate, especially remaps, held triggers, reconnect, hints and transitions. See [Windows playtest](WINDOWS_DEMO.md#controller-playtest).
