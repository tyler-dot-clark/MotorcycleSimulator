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

The riding inset keeps the county title, discovery count, north marker, pins and rider over the imagery. The frame fits the map without a destination or shortcuts footer. In Flint County, F3 adds the left instruments and clutch panel and places road telemetry below the map. The full atlas controls are unchanged.

The 770 m riding inset uses the complete 2 m/px grid up to 385 display pixels wide, then the 1 m/px grid. At 1080p it samples 385 source pixels across 336 display pixels. Request visible tiles before a 128 m margin in every direction. Roads and icons retain the same projection. After a jump, the overview can show briefly while the local tiles load. Verify at least one source pixel per display pixel in the settled starting and arrival views at 900p and 1080p.

FCountyImagery reads the catalog on setup. It selects one finest available source per visible cell, deduplicates shared ancestors and admits those sources first. Already resident parents can cover missing detail without scheduling fresh work. Only after visible cells resolve can a one-tile margin consume spare slots. If a very large viewport alone would need more than 47 unique tiles, it backs down a whole level until the view fits. This rule is separate from the sharp riding inset.

Four worker jobs at most read and decompress JPEGs. Poll accepts at most two uploads per call. The 54 texture entries hold the overview, six previews and up to 47 reusable tile textures. Their nominal resident BGRA surfaces total at most 123.45 MiB, excluding staging, driver overhead and copies. A fast pan can temporarily show lower detail. Water, parcel variation and porous canopy shadows are baked offline from world coordinates. The selected pin's name has a dark contrast backing.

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

A rejected departure discards pan, zoom and drag state before returning control to the map. The ride release gate includes held mapped buttons on entry to Map or Pause. Reconnection observes the initial poll without dispatching its presses. Loss of focus clears navigation while preserving unreleased ride controls. Kill and explicit ignition rearm still take priority.

Discovery merges prior disk credit with the live set. Windows writes a temporary sibling and replaces the existing file only after a successful write. Failure leaves the snapshot pending. A ride tick retries after one second, including when parked. Further credits coalesce. There is one last attempt on map destruction. A persistent storage failure or forced shutdown can still lose unsaved progress.

## Quality probes

Run these separately from Full on a built Development Editor. Every invocation creates a disposable directory under `Saved/Automation/QA221`. Use a fresh optional `-Name` to label a run.

```powershell
.\Tools\VerifyAtlasQuality.ps1 -Audit
.\Tools\VerifyAtlasQuality.ps1 -Audit -HD
.\Tools\VerifyAtlasQuality.ps1 -Endurance -Quick
.\Tools\VerifyAtlasQuality.ps1 -Endurance
```

The audit fixes the camera at six card, six parking, six intermediate, four crossing, overview and confirmation views. Inspect 24 new screenshots. Each view must reach its target, drain the queue and stay complete with no new reads, evictions or uploads during a one-second sample. Hits and misses count lookups including repeated polls. Requests count new jobs, decodes count accepted JPEG results. Completion measures the first observed ready resources, excluding display latency. The one-time view changes and capture stalls make this unsuitable for FPS comparisons.

The quick pilot covers seven trips and one short climb. The full soak alternates direct map openings, button cycling, mixed stick, keyboard and trigger navigation, confirmed travel, recovery, kill, rearm, cranking and 105-second Copper Gap rides. It uses real wall time, muted mixer and the profile driver's analog throttle and steering law. It repositions at the climb start. The total must reach 1,800 seconds, at least 100 verified arrivals and matching recoveries. FPS uses all frame intervals. Slow 1% FPS is the reciprocal of the mean of the longest 1% of intervals. Thread and GPU counters can lag. RHI texture categories and nominal atlas storage overlap and should not be summed. No timed screenshot readbacks.

## Regression

Run VerifyAtlas at 1600 × 900 and with -HD for 1920 × 1080. Add -Windows with the packaged Windows directory to repeat offline. Inspect Overview, Medium and MediumRaw, Bridge, Lot and Raw, Card, Confirm, Arrival, Ride and Minimap. Inspect roads over water, parking stripes and roofs, tree lines and seams. Check the rider and active pin remain distinct. First HUD observation measures until the next tick with drawn pins, with the riding overview already requested. It excludes full-resolution convergence and display latency.

The rendered test drives controller events, mouse and keyboard through the player experience. The separate -Travel test uses a disposable user directory, a fixed clock, six powered exits and a second process to check discovery. Full also runs network, input, experience and performance checks. Keep a physical controller pass separate, especially remaps, held triggers, reconnect, hints and transitions. See [Windows playtest](WINDOWS_DEMO.md#controller-playtest).
