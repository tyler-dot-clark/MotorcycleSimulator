# The ride back

**MotoSim field guide for the next Lead Engineer and Project Manager**

Handoff edition • 30 December 2026 • UE 5.9 • MotorcycleSimulator • `codex/ranch-01` at `48a3724`

The test I would keep if I could keep only one is to ride past a place, turn around, and come home. On the way out you see the front of the house. On the way back you find out whether the driveway leads anywhere, whether the building has a back, whether the woods survived the turn, whether the road still supports the tires, and whether you remember where you are.

Tyler wanted to climb a mountain he drew. A sunset worth stopping for gave that road a destination. The same idea scales to a county. Give people a reason to take the long way back.

## 01 • Open here on day one

**Tyler is the Creative Director and the human reviewer.** He has retired MotoSim HQ. Skip all old studio sign-ins, polls, meeting queues and wake instructions. The Unreal Editor MCP is a separate connection and remains useful. Use Tyler's current instructions, the working tree, local role notes, the launcher's actual inputs and the matching feature evidence. Carry disagreements to Tyler as one precise decision with a recommendation.

**Lead Engineer** — Read [AGENTS.md](../AGENTS.md) in the working tree, check [status](PROJECT_STATUS.md), then read the private `Saved/RoleHandoffs/eng.md` if present. Inspect the checkout before touching it. Identify which ride the request concerns. Read the [reuse map](ARCHITECTURE.md#prior-work-and-reuse) and the nearest implementation and regression. If assigned visual work, go to section 04 before making an editor-visible decision.

**Project Manager** — Start with `Saved/RoleHandoffs/PM-Continuity-2026-12-30.md` on the owner machine. Read [world direction](WORLD_DIRECTION.md) and the [world roadmap](FLINT_COUNTY_ROADMAP.md). Recover the last explicit decision, the single next thing Tyler wants to evaluate and its dependencies. Give the specialists bounded assignments. Keep design, GIS preparation, proposed priorities and cross-discipline decisions coordinated. Leave Tyler his riding time.

**If you have only five minutes** — Read sections 01 and 02, inspect one relevant source and its test, then jump to the specialist section. Each section can be read independently. Old chat history is an index of questions. The latest approved decision and reproducible evidence should fit on a screen.

- [02 · Which ride and which baseline?](#s02) — Launch paths, current approvals, controls and rollback.
- [03 · Run the work](#s03) — Roles, modes, governance and first feedback.
- [04 · Use Unreal MCP](#s04) — A complete read, a fallback, receipts and recovery.
- [05 · Protect the motorcycle](#s05) — Simulation, input, audio, startup and contact.
- [06 · Build from GIS](#s06) — Roads, drainage, streaming, access and regeneration.
- [07 · Make a place](#s07) — The visual rules that survived riding.
- [08 · Carry art into Unreal](#s08) — From a studio delivery to three real properties.
- [09 · Diagnose from the saddle](#s09) — Comparisons, performance and failure patterns.
- [10 · Ship evidence safely](#s10) — Storage, Git, privacy and recovery.
- [11 · Continue without this chat](#s11) — Decision cards, prompts and unfinished questions.

```powershell
Get-Location
git status --short --branch
git log -5 --oneline --decorate
git worktree list
.\Tools\DevelopmentStorage.ps1 Status
```

These are orientation checks. For an assignment, resume its open storage ID or begin a fresh one once, before producing outputs. See section 10. Check for an active rider, editor, import or build across projects. No build, launcher or network call is needed to read this guide.

<a id="s02"></a>
## 02 • Which ride are we talking about?

The easiest way to lose a day here is to fix something beautifully in a ride Tyler never starts. The map name alone is ambiguous. All following paths are relative to the simulator root. Local shortcuts and private data may be absent on a new checkout.

**Current owner ride at handoff** — [Ranch 01](RANCH_01.md) B, the manual 2019 US MT-07, on the longer Ridge3 development network. Use the existing owner shortcut when Tyler asks to ride. Offer one latest ride by default. Keep the control accessible for engineering and give both links when he asks for a comparison. Preserve older shortcuts and personal saves.

```text
Latest     Saved/Ranch01/Play/B - Ranch 01 pilot.lnk
Control    Saved/Ranch01/Play/A - Living County 01.2 control.lnk
Earlier    Saved/LivingCounty012/Play/B - Living County 01.2.lnk
Flags      Saved/Ranch01/Play/Support/Candidate.cs
Visuals    Saved/Ranch01/Rider.html
Intake     Saved/Ranch01/Report.html
```

Both Ranch shortcuts start westbound at Old Post Road station 845 m. The common selectors are `-SaddleStart=19864.598792 -RanchStart`. Only B adds `-Ranch01`. These are additions to the full launcher. A keeps the original houses. The earlier [Living County 01.2](LIVING_COUNTY_012.md) B keeps the ordinary start. A letter has meaning only inside its family. That older B even has an internal `LC012-C` profile.

- About 70 m from the Ranch start, look left for **Sweetgum** 002 r01, open bay.
- About 122 m from the start, look right for **Clover Hill** 007 r03, double garage.
- About 580 m from the start, look left for **Saddleback** 005 r01. Come back past them in the opposite order. Check the garage approach, side elevation, power connection and the ground below the steps.

Tyler approved these three existing lots. Fifteen original ranch deliveries were evaluated in ArtLab. The other twelve ranch designs have no general placement approval. The separate manufactured-home collection has its own review and delivery state. An art approval, a successful import, a pilot approval and county-wide deployment are four distinct decisions.

**Know the other branches of the family.** [CountyRide.cmd](../CountyRide.cmd) enters the earlier county through [Ride.cmd](../Ride.cmd). The packaged After Dark ride is another baseline. [Fire Tower](FIRE_TOWER.md) is an isolated engineering mountain. The current development world uses the Saddle / Map C path through FlintBend, later road and property data, power and overlays. Study [Map C](MAP_C_INDEX.md), [Expansion 02](EXPANSION_02.md), [Living County](LIVING_COUNTY_01.md), [01.1](LIVING_COUNTY_011.md) and [01.2](LIVING_COUNTY_012.md) in that order when tracing dependency changes. Carry Ridge3 forward. The shorter Core study is historical.

**Prove identity.** Trace shortcut → target and arguments → launcher source → installed executable and data → first-use profile seed → current settings → fresh log and active feature counts. Check time, cycle, resolution, preset, frame cap, mirrors, bike, start and selected inputs. A seed can drift after the first ride. The default owner comparison here was fixed noon, cycle off, Ultra, 1080p, 60 cap, two mirrors. Preserve time controls and personal audio. A clean Git checkout cannot reconstruct private packages or profiles. A successful fallback can make the wrong house look like a successful test.

**Three clocks to keep separate.** The product's authoritative Current sprint field says Sprint 23, Keep the ride alive. The December world roadmap records Phase 4.2 at Paddles & Bait. Later specific briefs authorized work beyond that snapshot. The current ride is further along. Preserve all three facts. Tyler owns changes to the sprint, roadmap, release and phase. Check [the development log](DEVELOPMENT_LOG.md) for older history and individual feature reports for later engineering evidence.

<a id="s03"></a>
## 03 • Run the work so Tyler can steer

**Start at the decision.** Write down what Tyler should be able to see, hear, feel or choose at the end. “Can I recognize this garage from both directions and pull into it?” is enough to organize an integration pass. “Improve the county” needs a proposed boundary first.

- **Tyler** sets direction, resolves creative conflicts, rides the candidate and controls adoption, external publication and expansion.
- **PM** turns that decision into a small brief, coordinates GIS, assigns clear ownership and carries unresolved dependencies. World Design supplies history, route studies and continuity. Keep assignments separate from proposals.
- **Art** owns original models and the visual review process. Engineering returns an asset ID, revision, angle, lighting, distance, measured failure and a retest. Send a source problem back only after checking import scale, slot mapping, normals, lighting, LOD and the actual version on screen.
- **Engineering** owns implementation, integration and evidence. Resolve routine issues, preserve a known ride, explain real tradeoffs early, and keep independent checks moving when one operation blocks. Coordinate one Unreal operation on the PC at a time. Reserve a binary asset for one writer. Leave other people's edits, worktrees and processes alone.

### One small design check

For world work read [world direction](WORLD_DIRECTION.md#design-decision-check), the owner-only `DESIGN_PHILOSOPHY.md` and `Docs/Flint-County-World-Bible.md` where available, and [the shared roadmap](FLINT_COUNTY_ROADMAP.md). Include the same constraints in delegated briefs. When a draft is unavailable, name it and apply [the shared substitute](WORLD_DIRECTION.md#three-references). Keep the drafts, private history and discoveries out of published work.

Write the phase and specific objective, one decision from each reference, dependencies, exclusions, acceptance and what it unlocks. Example for a **hypothetical** barn replacement on an approved parcel:

- **Rider principle** — Preserve the view that tells you the turn is coming. Judge the roof against the skyline from the motorcycle on both passes.
- **Place constraint** — Use the existing farm entrance and field use. Leave a tractor-sized opening between the gate and building. Respect the district's history and sightlines.
- **Sequence** — Name the actual authorized phase and roadmap section. Stay on this lot. No adjoining development. Depend on a cleared delivery, a fitted site and service clearance. Accept after a cold launch, approach, turn, return, contact and reasonable timing. That enables a review of this design family. Repetition across the county needs its own decision.

For an ordinary fix one paragraph is enough. Put new ideas in proposed follow-ups. A priority change needs a benefit, dependencies and the work it displaces. Preserve accepted work when two references disagree.

### Give feedback before the work gets expensive

**Interactive** is the default. Aim for the first meaningful preview in 10–15 minutes where practical, then 2–5 minutes of focused checks for ordinary changes. **Integration** joins systems and tests their shared boundaries, often 5–15 minutes of verification. **Overnight** is for comprehensive coverage, repeats, optimization and reporting. [The workflow](DEVELOPMENT_WORKFLOW.md) defines the actual gates. Safety, contact, handling, input and release checks follow risk in every mode.

Show the first useful matched example at once. Give a concrete direction and a chance to redirect major subjective work. At basic playability send **Ready to Ride** with the preliminary launch link, starting point, what to look for and remaining tests. Leave the simulator free. If Tyler is already riding, inspect logs or code independently. If he asks for status, answer with the last proven result, what is running, what blocks riding and a realistic next checkpoint. He should never have to ask what an hour of tests bought him.

<a id="s04"></a>
## 04 • Unreal MCP at the desk

The Model Context Protocol lets the agent ask the live Unreal Editor a small question without another game launch. Use it for actual editor state, asset defaults, selections, component overrides, camera and supported authorized experiments. Use source and offline tests for generator logic. Use a game process for runtime-only geometry, tire support, actual frame times, controls and audio. A live editor can show an almost empty level while the game builds a county.

**Worked question** — Does the source oak expose the expected detail levels and slots, and is that the material the rider sees? Declare `Oak` as a live target with the path below and `Graph` as an offline check of the placement rule. The rider-view binding is a separate remaining check. Choose targets for the real job before gathering evidence. The commands below are examples for a future authorized inspection. This handoff is offline.

### Step 1 • Own the right editor

From this simulator checkout in PowerShell, for permitted live work on FlintBend, run the [inspection helper](../Tools/OpenInspectionEditor.ps1) once.

```powershell
.\Tools\OpenInspectionEditor.ps1 -ExpectedLevel /Game/Maps/FlintBend
```

It checks UE processes and the loopback listener, uses `UE59_ROOT` or the usual per-user UE 5.9 install, and can open the editor on an idle PC. Record PID and `StartedHere`. Match the absolute project path to this checkout. Verify the listener belongs to that same editor. A game, Play in Editor, someone else's clone, the practice lot, or a separate ArtLab project can all invalidate the read. ArtLab needs its own project and intended map. Never point this simulator helper at another project.

### Step 2 • Use the registered tools when present

Discover the current Unreal tools in the agent's tool inventory. Look for a direct operation or the Unreal `list_toolsets` and `call_tool` adapter. Inspect the available toolsets and argument schemas first. In a wrapper client these are individual request bodies for `call_tool`. Use the exact exposed names. In a direct client call the corresponding qualified operation with just its arguments.

```json
{"toolset_name":"EditorToolset.LevelToolset","tool_name":"GetCurrentLevel","arguments":{}}
{"toolset_name":"EditorToolset.EditorAppToolset","tool_name":"IsPIERunning","arguments":{}}
```

Stop unless the intended level is unambiguous and Play is boolean false. Correlate process, project and session again. If exposed, resolving the project's Saved directory is a useful independent check against the expected absolute path. Two projects can use identical map and package names. Keep normal prompts enabled.

```json
{"toolset_name":"EditorToolset.StaticMeshToolset","tool_name":"GetLodCount","arguments":{"mesh":{"refPath":"/Game/ArtLab/Batch01/Meshes/SM_Oak.SM_Oak"}}}
{"toolset_name":"EditorToolset.StaticMeshToolset","tool_name":"GetMaterialSlots","arguments":{"mesh":{"refPath":"/Game/ArtLab/Batch01/Meshes/SM_Oak.SM_Oak"}}}
```

Check for errors and inspect the returned `returnValue`. Use an actual returned slot name in `GetMaterial` with `mesh` and `slotName`. Query `GetTriangleCount` for LOD0 where supported. For the instance, start with `GetSelectedActors`, then use its actual path and the available `GetCanonicalActorState` or `GetUsedMaterials` schema. Look for an override. For a material, `EditorToolset.MaterialToolset` → `GetStatistics` takes a material reference. Samplers and instruction statistics can explain a hypothesis. Measure cost in the ride.

### Step 3 • When the registered client is absent

Only in that case use [EditorContext.ps1](../Tools/EditorContext.ps1) against the existing server. It is a read-only MCP client for this checkout. Pick the narrowest relevant command. A deliberate refusal, mismatch or unexpected editor state ends that operation.

```powershell
$map = '/Game/Maps/FlintBend'
.\Tools\EditorContext.ps1 -ExpectedLevel $map -Selection
.\Tools\EditorContext.ps1 -ExpectedLevel $map -Scene -Mesh /Game/ArtLab/Batch01/Meshes/SM_Oak
.\Tools\EditorContext.ps1 -ExpectedLevel $map -Material /Game/ArtLab/Materials01/M_FieldDistance
```

The probe takes package paths. It appends the dot and object name for the live request. Require `Status=Inspected`, the expected `EditorPid`, `Project`, `Level` and `Playing=False` from an object or scene query. A level-only query lacks that complete evidence. The scene sample is capped at 12 actor paths. The mesh probe resolves at most eight slots. Ranch houses have twelve. A separate full audit was necessary. Never turn a sample into a count of visible objects.

### Step 4 • Record the decision and close the loop

Keep the original output privately. Use [the exact receipt format](DEVELOPMENT_WORKFLOW.md#editor-evidence-at-handoff) with revision, context including uncommitted inputs, project, level, session, client, playing state, operation, target and output. The probe evidence stores its complete result. Registered evidence preserves the successful return value. Hash the saved evidence with `Get-FileHash`. Write a separate summary row per milestone with actual result, decision and remaining runtime work. The example assumes the evidence already exists.

```powershell
.\Tools\TestEditorHandoff.ps1 -Record Saved/Study/Editor.json -Revision (git rev-parse HEAD) -Context 'profile and input version' -Milestone Oak,Graph -LiveTarget @{Oak='/Game/ArtLab/Batch01/Meshes/SM_Oak'} -OfflineMilestone Graph
```

Use the package in the scope and the full returned object path in the live receipt. Keep a blocked live item in scope, record why and the alternate evidence. Check `Complete` and review the original response. [The checker](../Tools/TestEditorHandoff.ps1) validates records offline. Recheck changed inputs. Then verify runtime mesh, overrides, texture dependencies, location and a rider view. For a replacement, ride away and return.

**If it fails** — A listening port on 8000 proves very little. Check PID, absolute project command line, actual map, Play, approval prompt and `Saved/Logs/MotoSimInspection.log`. Relative launch paths can prevent ownership verification. If busy or uncertain, leave it alone and continue offline. Never launch a second editor, change someone else's map, bypass a denial or force-close. Ask Tyler to close his editor if compilation needs it. Only a task-owned editor opened exclusively here, still idle and reverified, qualifies for a normal close request. Stop at a save prompt. Resume storage closeout under the original ID when Unreal is idle.

<a id="s05"></a>
## 05 • Protect the motorcycle first

The road is felt through two contact patches. Preserve the feel of the manual bike even when the task sounds purely visual. This is a personal simulator. It cannot certify real-world riding skill. A button clutch cannot validate friction-zone technique. Read [the MT-07 reference](MT07_REFERENCE.md), [physics specification](PHYSICS_SPEC.md), [architecture](ARCHITECTURE.md) and [test plan](TEST_PLAN.md) before changing the model.

### Follow a symptom to its owner

- **Throttle, clutch, brake or lurch** — Record device identity, bindings, calibration, input loss, focus changes and commanded values first. Check [input verification](../Source/MotorcycleSimulator/InputVerification.cpp). Follow the enabled manual path. FEngineModel owns crank speed and limiter state. FManualDrive owns the manual momentum solve. Do not compensate for a bad device range in the engine map. Recheck launch, shifts, neutral, clutch disengagement, stop, restart and loss of focus with the relevant device.
- **Pitch, jitter or unexpected traction** — Trace [CountyContact](../Source/MotorcycleSimulator/CountyContact.cpp), [Map C contact](../Source/MotorcycleSimulator/MapCContact.inl), wheel dynamics and [suspension](../Source/MotorcycleSimulator/RoadSuspension.cpp). Compare front and rear height, normal, surface identity and station over time. Then inspect [helmet response](RIDER_MOTION.md). A camera filter can hide the rider's best evidence of a bad triangle.
- **Crash or recovery** — Tire support, body sweeps, obstacle proxies and visible decoration have distinct jobs. Check [crash review](CRASH_PHYSICS_REVIEW.md), [body checks](../Source/MotorcycleSimulator/CrashBodyTest.cpp) and [weight](CRASH_WEIGHT.md). Check the actual impact object, last safe pose, reset with wheels supported, control release, camera transition, audio and re-entry. A visible open bay must remain enterable. A closed garage needs a real barrier.
- **Sound** — Trace the selected bank and manifest through [Flint audio](FLINT_AUDIO.md), [EngineVoice](../Source/MotorcycleSimulator/EngineVoice.cpp) and the launcher profile. Confirm bank selection, loaded loops, ambience and fallback in logs. Listen under load, coasting, changing gear, stopping and returning. A silent automation pass cannot establish the mix. Preserve original recordings and personal settings. Never include the bank in routine source publication.
- **Timing** — [EngineModel](../Source/MotorcycleSimulator/EngineModel.h) uses 1/120 s. [SimulationClock](../Source/MotorcycleSimulator/SimulationClock.h) caps a consume at eight steps, retains fractional time and accounts for dropped whole steps. At 60 displayed FPS roughly two updates per frame are due. Inspect requested, executed, discarded and capped counters, separating startup from the warm interval. Unreal delta, device time and GPU frame time are different clocks. Keep one writer per state, bounded catch-up and units at explicit boundaries.

### First use is its own test case

The dark edge flash appeared once after pulling away. Waiting at the spawn never reproduced it. Speed, elapsed time and distance were correlated. The discriminating test crossed **45 mph** in a fresh process, then crossed again. The fix prepared the peripheral shaders before use and retained the motion cue. See [the investigation](RIDER_EXPERIENCE_2.md), [frame check](../Tools/CheckPeriphery.py) and `e8908ed`. [Loading](PLAYER_POLISH.md) at `075f57d` holds the existing art while the cockpit settles. A fade should cover preparation, never hide an unresolved failure.

Ranch repeated the lesson. Automated approaches had already loaded the ground. The actual cold shortcut could reach Old Post before the two contact pages were ready. `-RanchStart` primes the pages under loading before wheel alignment, with a bounded wait and existing support checks intact. Test cold startup through the exact launcher, both tires, input release, initial movement, first threshold, return and recovery. Confirm the ordinary spawn separately when shared code changes.

<a id="s06"></a>
## 06 • Build from GIS and keep the way home

### Understand the stack once

The local metre grid, centerlines, terrain, crossings, property boundaries and stable IDs are durable inputs. The map designer decides what belongs where. Generation resolves the buildable surface and writes versioned data. The game indexes and queries it. Art attaches to stable roles and local anchors. A viewport tweak becomes durable when its intent survives a rebuild.

1. **Identify the source.** The private PM notes locate Road Scout, Groundwork and the later derived inputs. Road Scout is planning context. The later fitted network already incorporates bend changes. Check which release and subset the ride actually loads. A county network length, a parent road and a currently open runtime segment are three different quantities.
2. **Preserve coordinates and ownership.** Carry parent road ID, segment, station range, direction, side, local offset, vertical datum, class, access and source revision. Check east/north against east/south in each export and convert metres to Unreal centimetres once. Test an asymmetric landmark to catch a double reflection. Opposite travel reverses rider left/right. A station descending along travel is valid.
3. **Engineer the surface.** Lock accepted horizontal and vertical alignments. New authoring follows the approved road class. Inspect grade over meaningful windows including 30 and 100 m, vertical curvature, crossfall, crown, sightline, cut/fill, shoulder, drainage, support and terrain joins. Preserve the source knots. Do not apply a second convenience smoothing pass to a fitted road.
4. **Resolve joins before dressing them.** Establish through-road ownership, throat, flare, crown endpoints, clear sight triangles, continuation of markings and the transition into the subordinate surface. Share boundaries. Check both wheel paths, narrow strips just inside and outside the seal, corners, diagonal approaches and reverse travel. An unpaved public route, private gravel, gravel shoulder and walking trail can use similar stone and still have different access and tire rules.
5. **Design access.** Trace public network → driveway throat → graded approach → usable arrival or turn → route back out. Test width, grade, apron, culverts, gate swing, open bay and obstacle clearance. Verify services and planting after the drive fits. Do not upgrade a carry path to a public road to make a graph appear connected.
6. **Bake and prove.** Rebuild twice from identical inputs into separate disposable outputs. Compare IDs, payloads, relevant hashes and changed scope. Modify one GIS input in a disposable copy, regenerate, verify dependent joins, sites, planting exclusions, service drops, signs and collision follow. Compare unaffected authored choices by stable ID. Restore the approved inputs and reproduce the original results. Version outputs and log rejected fits. Keep source art outside generated directories.

Use [Map C index](MAP_C_INDEX.md) for the Python/GDAL environment and graph procedure. Follow [living addresses](../Tools/MapC/living_addresses.py), [drives](../Tools/MapC/living_drives.py), [highways](../Tools/MapC/living_highway.py), [power](../Tools/MapC/living_power.py) and their [drive](../Tools/MapC/test_living_drives.py), [highway](../Tools/MapC/test_living_highway.py) and [power](../Tools/MapC/test_living_power.py) tests. Then follow [runtime index](../Source/MotorcycleSimulator/MapCIndex.inl), [contact](../Source/MotorcycleSimulator/MapCContact.inl), [checks](../Source/MotorcycleSimulator/MapCChecks.inl) and [ride trace](../Source/MotorcycleSimulator/MapCRideTrace.inl). Check input signatures and fallback logs before trusting a render.

### Four experiments worth inheriting

**Fire Tower.** The Fork, West Overlook, The Notch and the summit made one authored climb a test laboratory. [M1](FIRE_TOWER_M1.md) established repeatability, [M2](FIRE_TOWER_M2.md) split it into resident tiles, [M3](FIRE_TOWER_M3.md) exercised release and reconstruction. [M4](FIRE_TOWER_M4.md) produced an engineered gravel road, [M5](FIRE_TOWER_M5.md) made the junction rideable and [M6 review](FIRE_TOWER_M6_REVIEW.md) records boundary corrections. Preserve the accepted climb as a reference. Test both directions and the steep hairpin. Seeing the same scene twice proves visual continuity. Proving streaming also requires events, bytes released, reconstruction and valid support throughout.

**Hymnal Lane.** Triangles spanned the crown apex. A private grade influenced the public seal. Fixing both still left a material error only a centimetre across the edge. The local retriangulation preserved surveyed knots and constrained the crown and both boundaries. See [measurements](HYMNAL_RIDE_QUALITY.md) and [the repeatable check](../Tools/MapC/test_ride_quality.py). Measure heights and surface IDs independently. Use the same supported deck for rendering, collision and tire lookup wherever possible.

**Canoe Landing.** The timber carry followed the bottom of the drainage instead of spanning it. [Derive deck height from undisturbed banks](CANOE_CROSSING.md), retain the channel beneath, shape both landings, check center and both edges, abutments, physical support and the separate public approach. Keep the pedestrian purpose. A motorcycle able to reach a visible deck should find support there.

**A distant start.** Treat terrain rendering, contact pages, Chaos query windows, obstacles, vegetation and resident houses as separate lifecycles. [Mountain policy](../Source/MotorcycleSimulator/FireTowerStreamPolicy.inl) and [Saddle scene](../Source/MotorcycleSimulator/SaddleScene.inl) differ. Trace the active path before claiming eviction. Test first arrival, fast reversal, teleport or recovery, late reads, stale generation, pinned current and safe positions, then unload and return. Remove a protection only after proving its replacement. A bridge still on a planning map is a dependency, never authority to open the road.

<a id="s07"></a>
## 07 • Make a place worth remembering

**Ask who uses it, how they get there, and what they have had to maintain.** Contemporary rural northern Alabama is the reference. A building can be old, busy and well cared for. A new roof can sit over faded siding. A disused gate can still interrupt the fence line. Scatter alone cannot tell those stories. Use [world direction](WORLD_DIRECTION.md#world-building-techniques) as the shared reference and the private history for specific decisions.

### Read the roadside in layers

- **At the tire** — Vary aggregate, fines, wear, normal strength and roughness at sensible scales. Watch a long straight for the diagonal line that a repeating crack texture can create. Break up a uniform strip of gravel with a narrow worn seal, aggregate, soil and encroaching vegetation as appropriate. Keep the grip boundary where the engineered surface puts it. Check road-relative and world-relative texture scale at bends and transitions.
- **At the verge** — The real North Alabama field photograph showed cut grass, a distinct lip, a shaded drainage trough, a far bank and rows bending with the land. Recreate the cross section, maintenance changes and shadow before adding props. Build physical relief through the terrain pipeline where the bike can go. Keep mail access, ditches, culverts and field approaches functional. Random exposed boulders do not belong across this pasture.
- **Across a field** — Near blades supply parallax. Mid-distance clumps carry density, mowing and dry variation. Far color, texture, normals and landform carry the field beyond the last rendered blade. Compare the near/far boundary while moving. Avoid a visible ring around the bike. Continue an actual crop across the intended parcel. A repeated strip of triangular green cover reads like a row of tents.
- **At the far boundary** — A broken hedge, ditch, fence or mixed tree line can suggest the property beyond and conceal unfinished land between roads. Anchor screens to real parcel edges and water. Leave equipment gaps and views toward landmarks. Protect the long open vista deliberately. Planting every boundary produces a corridor.
- **In the woods** — Let the rider see into the woods without seeing straight through. Layer irregular trunks, high crowns, small trees, light interrupted understory, litter and ground cover. Vary density with wet ground, field management and canopy. Check oblique light on card normals, gloss and alpha at several distances. Recover detail in shade before increasing exposure across the entire landscape.

[Farm 3E](FARM3E.md), [woodland](LIVING_LANDSCAPE_02.md), [dogwood](HYMNAL_DOGWOOD.md), [Vegetation 06](VEGETATION_06.md) and [materials](MATERIALS_01.md) document successive experiments. A useful lesson from Farm 3E was how easily a technically correct comparison could show almost no visible change. Put the baseline, candidate and art target at comparable camera height, angle, light and distance. Ask which actual assets reached the screen.

### The road tells the rider what to do

Road class controls width, speed cues, shoulder, markings and signage. Preserve gravel where it belongs. Check a junction as a series of decisions on approach, at the stop and on departure. Remove terrain wedges and hard apron rectangles. Keep a subordinate driveway visually subordinate. Follow the through-road marking rule from [Roads 01](ROADS_01.md) and [01.1](LIVING_COUNTY_011.md). A gravel driveway should not arbitrarily erase a through edge line. Check actual intersection openings separately. Inspect the [paint](../Source/MotorcycleSimulator/RoadsPaint.inl) and [signs](../Source/MotorcycleSimulator/RoadsSigns.inl) under headlight as well as in noon shade. Check readable square STOP letters, rounded YIELD corners, orientation, post backs, sign placement and sight distance.

A Southern church needs room for a busy Sunday. Judge the scale of the lot, the transition into the apron and the route back to the road. At Canoe Landing the walking trail should arrive at the turnaround. Keep the arrival legible without a loop of path or an asphalt tongue cutting through gravel. Keep [Paddles & Bait](CANOE_LANDING_PADDLES_AND_BAIT.md) integrated with the bank and usable clear spaces. For utilities, trace a plausible feed through supports to a receiver, check sag and crossings, and keep poles out of drainage and turns. Check both directions and the mirrors.

**Five review views that earn their cost.** A first approach at helmet height. A slow pass across the join. A stop at the decision point. The return at a different angle. One distant location that exercises the same rule. For a local art pass use the smallest subset that answers the question. Elevated views help diagnose alignment. The motorcycle view decides whether the place works.

<a id="s08"></a>
## 08 • From the artist's file to a usable property

**State what has actually happened.** Keep separate fields for source owner, permission, asset ID and revision, received files, tested import, cleared use, fitted site, active runtime binding, visible appearance and Tyler's decision. An inventory row cannot fill the other fields.

### Intake and isolation

For relevant asset work run the shared lookup once from the simulator root using a compatible interpreter. Read the warning rows and holds. The second line illustrates a targeted lookup.

```powershell
python -I -B ../MotoSim_Fab/AssetCheck/asset_check.py --list
python -I -B ../MotoSim_Fab/AssetCheck/asset_check.py --show 04 41
```

Check the actual procurement registers, package contents, license, attributions, source notes and previous studies. Check local originals separately, including Blender staging. Inspect ArtLab study inventories, simulator Content, `Content/Atlas/v1/catalog.txt`, [waterfront roles](WATERFRONT_ASSETS.md) and the relevant audio manifest. Preserve existing holds. Report the search scope, candidates, chosen subset, reason and gaps before expensive work. A warning makes the inventory incomplete. Never send licensed files to a public repository or to another agent's external service.

**Protect originals.** Receive an independent approved manifest. Verify identity, file list, sizes and SHA-256, including the source model, export, maps and delivery manifest. Quarantine a mismatched revision. Keep the good ones moving. Use private, immutable revision folders and separate outputs. Stage only what has been approved. Audit after a clean reopen. The [Ranch recipe](RANCH_01.md) contains the actual command sequence.

### What we learned from the first fifteen

1. [Prepare](../Tools/Ranch01/prepare.py) and [exchange](../Tools/Ranch01/exchange.py) checked 245 files across 15 deliveries. Test asymmetry and axes on one representative pair before batch work. The Ranch15 FBX contract used the legacy static importer, factor 100, automatic scene unit conversion off, Y reflected once, +Z up, local −X road face and a ground pivot. This is specific to that exporter. For the next family remeasure bounds against the source in metres. Never guess a second corrective scale by eye.
2. Check named slots, UVs, normals and handedness, texture color space, packed channels, roughness, glass, metallic response and the actual dependencies. Wait for asynchronous compilation to finish before measuring. The 32-pixel placeholder once looked like bad source art. The reopened ranch audit found five textures per house, including 2048 × 1024 brick and slate maps, and all twelve slots. Inspect the result rows and shader log even when the process exits successfully.
3. [Render](../Tools/Ranch01/render.py) and [compare](../Tools/Ranch01/sheets.py) clean silhouettes and asymmetry in isolation, then compare the gate view at real scale. A rough gable in an earlier image was on the procedural control. Thin trim on the new models can break into dashes in strong light. For the latter, compare baked fine relief at 25 and 55 m, keeping real vents and silhouette. Evaluate flat blinds, glass and garage glare separately.
4. [Stage](../Tools/Ranch01/stage.ps1) only approved revisions with both editors closed and package paths preserved. [Fit](../Tools/MapC/ranch_fit.py) to existing stable sites with local offsets. [Test](../Tools/MapC/test_ranch_fit.py) setback, terrain, entrances, stairs, occupied masses, clear bays, vegetation, service drop, determinism and source integrity. Reject an unsuitable site rather than stretching the model. The original second bake matched CRC 3979561650 for those inputs only.
5. [Runtime](../Source/MotorcycleSimulator/Ranch01.inl) keeps the procedural fallback. Validate identity and transforms, references, obstacles and shared gravel visual/contact triangles. [Fixtures](../Tools/Ranch01/ride_fixtures.py) and [probes](../Source/MotorcycleSimulator/RanchProbe.inl) check the actual pilot. Inspect the first object hit by a probe. A ray inside a solid garage can hit the enclosure before the step behind it. Test empty space with the same care as solid space.
6. Repeat the binding read on return. These houses stayed resident while surrounding scenery streamed. A new process demonstrated a new load. Three one-LOD homes are a pilot. Before any wider proposal, measure material slots, draw submissions, memory, distance representations, silhouette transitions and the real on-road cost. Preserve stable placements when swapping models.

### A worked next question for Art and Engineering

The incoming PM notes identify a possible pole-barn review. This guide commissions no work. Start with [PoleBay](../Source/MotorcycleSimulator/LivingOutbuildings.inl) to recover the existing approach orientation. The local axis can differ from the ranch family. Show one view from the gate and one from inside looking back toward the road. Compare a drive-in bay with a rear wall against a genuine through bay. Measure actual clear post spacing and the lowest brace or beam. Keep a supported yard under the opening. One enclosing collision hull would seal it. Test entry, turnaround or through exit, reversing, and contact at the posts. A rider should be able to predict the result before entering.

For any family, map stable roles to optional models in one registry. Record expected dimensions, pivot correction, orientation, scale bounds, ground alignment, LOD, shadows, collision and fallback. Keep placement seeds independent of model choice. Swapping a roof or gate should leave the neighbors in place.

<a id="s09"></a>
## 09 • Diagnose from the saddle

### A practical failure notebook

**“It still flickers.”** Reproduce the exact view. At Canoe Landing stop across the gravel facing the trail between the sign and canoe rack. Look at trees and shaded ground. Compare standing still until history settles, creeping, steady motion and stopping. Hold camera and time constant, then change one of fixed versus running light, noon versus golden hour, and headlight off versus on. A headlight can conceal the symptom. A still cannot establish temporal stability. The earlier return-only check missed the worst direction.

[Performance 02.1](PERFORMANCE_021.md) and [Graphics 01](GRAPHICS_01.md#canoe-landing-stability-follow-up) are the starting evidence. Fixed light once disabled shade stabilization and the wider near split even while the bike moved. The follow-up retained those protections under fixed light and moved named Ultra to native TAA at 100% from TSR at 80%. Custom settings can differ. Tyler saw a substantial reduction with residual shimmer. Keep that limitation open. Confirm the active path in [CountyGraphics](../Source/MotorcycleSimulator/CountyGraphics.cpp). Distinguish whole patches pulsing from leaf-edge shimmer, shadow cascade changes, intersecting surfaces and LOD changes. Prefer pose-matched small-region statistics and a short motion sample over dozens of static images.

**“The whole after picture is brighter.”** Lock time path, solar angle, exposure controls, sky capture, shadow settings, preset and camera. Fixed Golden Hour and a running clock showing 18:00 historically produced different fill. Compare a sunlit reference and shaded pavement, house, bark and sign in the same view. Preserve warm open fields and woodland depth. Check one landmark directly and in the mirrors. Inspect [CountySky](../Source/MotorcycleSimulator/CountySky.cpp), [BikeVisuals](../Source/MotorcycleSimulator/BikeVisuals.cpp), [Lighting 01](LIGHTING_01.md) and [Lighting 02](LIGHTING_02.md). Check night, low and high beam, signs, title, dash and interiors if changing shared darkness response.

**“The trees haven't changed.”** Prove the variant and site. Trace asset ID → package → mesh slot → runtime override → bound texture → rendered instance and distance representation. Check whether the desired tree was replaced only near the camera, whether an old distant crown is still visible, and whether one legacy family remains. The historical 10,557 replacements in Vegetation 06 are a baseline for that scope. Recount the current scope. [Saddle shadow continuity](SADDLE_SHADOW_CONTINUITY.md), [tree transitions](SADDLE_TREE_TRANSITIONS.md) and [shadow overflow](SADDLE_VSM.md) document earlier tradeoffs.

**“It only hitches right there.”** Log station, direction, speed, page or component events, exposure and simultaneous applications. Exercise the same location from different starting points. For the historic FC-0022 issue, starting at 70 and 90 m helped separate the 142–146 m location from elapsed time. Use Farm Lane as a control where relevant. Correlate frame, game, render, GPU, memory and lost steps. A competing game or Blender session is a confounder. Never close Tyler's applications. See [frame pacing](WATERFRONT_FRAME_PACING.md) and [Performance 02](PERFORMANCE_02.md).

### Evidence worth keeping

For matched frames keep pose, FOV, speed, weather, time path, preset, AA, resolution, mirror state, loaded data and settle time comparable. Change one factor or explicitly name a bundle. Inspect at native size before sending. Use [the prepared preview](../Tools/Preview.ps1) only for its supported experiments. For instance `.\Tools\Preview.ps1 -Area Barn -Compare -Lighting GoldenHour` is a Farm study. Running it will not evaluate Ranch 01. For a replacement, first ask whether the viewer can identify the change without your caption.

Use 16.67 ms as the 60 FPS frame budget. Capture-free warmed runs measure pacing. Cold runs measure entry, missing dependencies and first-use spikes. Keep screenshot readback, film and mirror diagnostics separate. Record the warm exclusion, average, p99, maximum, count over 33.3 ms, CPU/GPU times, memory and lost steps when available. A capped average alone gives little evidence of headroom.

**Concrete calibration from [Ranch 01](RANCH_01.md)** — One paired comparison, two 165 m sections at 195 and 650 m, fixed noon, Ultra, 1080p and mirrors. Excluded the first five seconds of each section from timing. B averaged 59.95 and 59.98 FPS, p99 18.10 and 17.63 ms, worst 21.10 and 20.74 ms, no frames above 33.3 ms and no lost steps. A averaged 59.98 and 59.99. A separate drive capture reached 932 ms. Do not mix the readback stall into pacing or pretend it never happened. A separate check saw both mirrors refresh near 30 Hz. These are historical results for three lots, not a capacity estimate for hundreds.

The two mirrors can sample different parts of one persistent rear capture. Verify both glass bindings, distinct views, changing content and actual refresh over time. Counting capture requests misses stale outputs. Readbacks verify image submission, not monitor scanout. The [Ranch probes](../Source/MotorcycleSimulator/RanchProbe.inl) and [Graphics study](GRAPHICS_01.md) describe the evidence boundaries.

<a id="s10"></a>
## 10 • Leave the machine and history healthy

### Storage is part of the job

One audit found the simulator at roughly 345 GB with more than 74,000 directories. We once came within about 4 GB of filling the drive. Long image sequences, raw frames and repeated isolated profiles add up. At 1920 × 1080, one four-byte BGRA frame is about 7.9 MiB. Ten seconds at 60 Hz is about 4.63 GiB before other outputs. Decide the question and minimum sample first.

Run the following at the appropriate boundaries, replacing the example ID and mode. Use one ID through A/B runs, retries and context resets. Check existing work before Begin. Review outputs before End.

```powershell
.\Tools\DevelopmentStorage.ps1 Status
.\Tools\DevelopmentStorage.ps1 Begin -Assignment ExampleStudy01 -Mode Interactive
# Run the authorized work through a managed producer.
# Inspect retained evidence, holds, failed runs and viewer links.
.\Tools\DevelopmentStorage.ps1 End -Assignment ExampleStudy01
```

- Read [test storage](DEVELOPMENT_WORKFLOW.md#test-storage) and [recording lifecycle](RECORDING_LIFECYCLE.md). The normal cumulative ceiling is 5 GiB, Overnight 15 GiB. Warn from 512 MiB, justify from 1 GiB, keep 30 GiB free. Only Tyler can increase the allowance. Scratch cleanup never resets it.
- Prefer the managed [Saddle runner](../Tools/SaddleGap/verify.ps1), Preview or regression infrastructure. Use the documented `Run` adapter for synchronous custom writers with an estimate, purpose and controlled output. Do not wrap personal shortcuts or detached children. Preflight build products, DDC and unmanaged caches separately.
- Keep baseline inputs, measurements, code, conclusions, reproduction steps, active defect evidence and required comparisons. Pin holds with a reason and release condition. Protect original audio, video, licensing, personal settings, launcher targets, receipts, GIS, collaboration files and worktrees. The private handoffs in Saved are continuity records. Never assume an ignored file is disposable.
- Close with `Closed=True`. If PendingReview, inspect the private report, classify every unresolved output and repair links. Resume End under the same ID after writers stop. Report generated, recovered, retained and free bytes, unresolved outputs and broken viewers. Never delete a whole Saved directory or use a broad Git cleanup.

### Build only what the change needs

Read [README](../README.md#build-the-editor-target-on-windows-x64), [regression](REGRESSION.md) and the feature-specific checks first. With the PC free, from the simulator root in PowerShell using a verified `UE59_ROOT`:

```powershell
$project = (Resolve-Path .\MotorcycleSimulator.uproject).Path
$build = Join-Path $env:UE59_ROOT 'Engine\Build\BatchFiles\Build.bat'
& $build MotorcycleSimulatorEditor Win64 Development "-Project=$project" -WaitMutex
```

Alternatively, for an authorized regression that needs a build, `.\Tools\VerifyRegression.ps1 -Tier Smoke -Build`. Select the affected tiers from [the runner guide](REGRESSION.md). A zero-action incremental check is worth reporting precisely. Inspect logs for warnings and missing inputs even after exit code zero. Keep build, editor, game and benchmarks serialized. The regression lock does not cover unrelated direct launches.

**Choose checks by risk.** Pure documentation needs links, commands, scope and diff review. Art needs live object evidence, bindings, rider views, LOD and clearance. A road or junction needs profile, boundary, contact, drive, crash and recovery checks. Input, physics and timing need affected deterministic suites plus actual device or trajectory evidence where applicable. Label checks implemented, compiled, runtime-tested, regression-tested or independently physically validated only to the level shown. Name skipped gates. Never claim Xbox feel from scripted throttle.

### Git and privacy

Start with [contributing](../CONTRIBUTING.md). Use an isolated feature branch and one human reviewer. Inspect branch, upstream, worktrees, dirty and untracked files. Stage only named owned paths. Inspect the complete staged diff, including generated binaries and configuration. Never stash, clean, reset or overwrite someone else's changes. Commit at useful recovery points. A source commit, playable local experiment, shared review branch, merge, tag, package and release are separate events.

Before any explicitly authorized push verify the destination, scope, ancestry, every outgoing commit and historical blob, then confirm the remote ID. Stop on divergence or changed scope. Preserve main and tags unless explicitly assigned. Never publish the two private drafts, original recordings, personal profiles, local launchers, screenshots, proprietary packages, credentials or private handoff notes. A public source review can describe the local evidence and the fallback. It does not grant redistribution rights. Follow the owner release process only when Tyler specifically designates it.

**If recovery is needed**, first stop creating new outputs. Preserve the failed revision, settings and log. Reopen the known control via its own profile when safe. For Ranch use its A shortcut or omit only `-Ranch01` from an equivalent test setup. Remove both remote-start selectors for the ordinary county start. Verify logged selectors and real runtime support. Restore the exact accepted inputs before assessing a regression. Avoid rewriting history to undo a launch option.

<a id="s11"></a>
## 11 • Continue without this chat

### Pass the smallest complete brief

Keep one short card per active decision in the existing handoff or relevant feature notes. Long investigations can live behind links. When the chat grows, preserve the exact dangling question, failed approaches and the last known good evidence. A successor should be able to resume without repeating a benchmark or uploading a transcript.

```text
Decision Tyler needs / named reviewer
Branch + commit / local edits to protect / active storage ID and state
Exact ride / launch source / input and profile fingerprints / control
Authorized scope / explicit holds / dependencies / phase
Rider, place and roadmap decisions, one each
Closest source and test / what they already establish
Reproduction location, direction, speed, time, camera and symptom
One change tried / evidence path / what failed and why
Playable link and rollback / actual build, runtime and regression evidence
Remaining uncertainty / next smallest useful check / stop condition
```

**Starter for the Lead Engineer**

> Read the working AGENTS.md, current status and local engineering handoff. Verify branch, open work and the actual ride before proposing changes. Use the smallest relevant source, test and world references. Preserve the last ride and private inputs. For visual work verify the correct live Unreal session and object, then show the first useful rider view. Tell Tyler when he can ride. Keep the decision, evidence and remaining risk easy to recover.

**Starter for the Project Manager**

> Read the private PM continuity note, current owner direction, world references and last feature report. State the next decision Tyler can make in one sitting. Give each specialist a bounded result, authoritative inputs, exclusions and acceptance check. Record proposals separately from approvals. Protect uninterrupted riding and keep the next dependency visible.

### The unresolved questions I would keep

- **How much detail survives motion?** Before widening building deployment, compare thin trim, glass, roof silhouette and bay readability from both directions. Preserve the three approved lots. Choose a replacement only after a matched rider comparison and a measured cost.
- **Where can the road go next?** The PM's Saddle Gap study is a proposal. Verify crossing readiness, safe endpoints, access, restoration and performance before extending any segment. A line on an atlas grants no access. Marquee Lane remains a design question for the right properties and assets.
- **What still moves when the rider stops?** Keep a short, reproducible Canoe Landing observation if shimmer returns. Name the direction, moving region, cycle state and settling behavior. Preserve the current remedy while testing one hypothesis.
- **Will we still recognize it after regeneration?** For each new family, carry one disposable upstream edit and a return trip through to stable identities, working access and unchanged neighbors. The reward for automation is keeping authored character when the road moves.

These questions are suggestions for review. Tyler chooses what comes next.

### To Tyler

The image I would put on the last page is the motorcycle at the pumps under a dark sky, a lit shop window off to the right, and enough road disappearing into the dark to make you curious. You kept noticing the details that made the world believable. The church needed a parking lot big enough for Sunday. The walking trail needed somewhere to go. The barn needed a way back out.

Those were engineering requirements hiding in plain sight. Thank you for teaching me to look for them. It has been a blast.

**To the next team** — Take the long way home once in a while. Look in both mirrors.
