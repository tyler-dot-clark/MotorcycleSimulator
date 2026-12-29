# Choosing the next useful check

Use plain language in the brief. “Adjust the gate finish” uses **Interactive** by default. “Integration — verify the new surface against both approach roads” selects combined checks. “Overnight — measure warmed runs and review coverage” selects broad work. See [the standing instructions](../AGENTS.md#development-modes) for targets and authority. A mode never changes ownership or grants release permission.

## Live editor first

For an editor-visible change, answer one concrete question in the existing Unreal session before spending time on a ride. For example, identify the selected oak and its actual leaf material, adjust an authorized test copy, then compare the same camera and light. Use the registered Unreal MCP tools when present. Confirm the editor's project and level first. Discover the available tools, then use narrow reads such as `GetCurrentLevel`, `GetSelectedActors`, `GetCanonicalActorState` and `GetUsedMaterials` when offered. Check one representative object before requesting an inventory. A loaded actor count cannot establish visible instance counts. Record the tool, object and finding in the handoff.

### Preparing an inspection

For permitted editor work run this once before connecting. Use the map from the actual launch configuration. The default editor map may be different.

```powershell
.\Tools\OpenInspectionEditor.ps1 -ExpectedLevel /Game/Maps/FlintBend
```

The [helper](../Tools/OpenInspectionEditor.ps1) checks the local Unreal processes and port 8000. On a free machine it opens the project and map with UE 5.9's installed MCP server and ordinary approval prompts. It uses `UE59_ROOT` or the usual per-user Epic Games installation. It leaves the project startup map and plugin settings alone. It waits for initialization, checks the loopback listener and reports the PID and `StartedHere`. A pre-existing editor is a candidate only. Verify the actual level and idle state through MCP before object reads. Keep one owner and stop on competing sessions, mismatches, timeouts or refusal. Inspect the window and `Saved/Logs/MotoSimInspection.log` after a startup timeout. Do not launch again while an instance exists.

Plan reads outside compilation, rides and timing. Keep personal sessions untouched. If the editor needs to close for compilation, notify Tyler and let him close it. After inspection, only an editor started here exclusively for this task may receive a normal window close request. First recheck process identity, project, map and idle play, and ensure no one has taken over. Stop on uncertainty or a save prompt. Never dismiss prompts or terminate the editor. Storage housekeeping waits for all Unreal sessions to finish. Resume End under the original assignment ID. Keep missing reads open and continue independent work. No editor is needed for offline checks.

For MotorcycleSimulator without a registered client, these optional [read-only checks](../Tools/EditorContext.ps1) use the existing local UE server. Use the actual expected map. Do not use a different connection after a refusal.

```powershell
.\Tools\Preview.ps1 -InspectEditor
.\Tools\EditorContext.ps1 -ExpectedLevel /Game/Maps/FlintBend -Selection
.\Tools\EditorContext.ps1 -ExpectedLevel /Game/Maps/FlintBend -Scene -Mesh /Game/ArtLab/Batch01/Meshes/SM_Oak
.\Tools\EditorContext.ps1 -ExpectedLevel /Game/Maps/FlintBend -Material /Game/ArtLab/Materials01/M_FieldDistance
```

The probe checks that the local listener belongs to UnrealEditor launched with this checkout's absolute project path. It ignores game sessions, uses loopback only (default port 8000), reads the level and optionally the selection, then closes its own MCP session. No plugin or client setup, map changes, saves, captures or Unreal launches. A closed editor, a relative project path or inaccessible process metadata can give `Unavailable`. Respect approval prompts and stop that operation on denial, wrong identity or unexpected state. If safe startup is blocked, use existing evidence or a focused runtime check when the PC is free. Never close the user's apps.

The scene example reads the camera, loaded actor count and up to 12 sample paths plus the asset's LOD count, LOD0 triangles and first eight slot bindings. The material example queries GetStatistics for a material asset. These counts describe the editor shader, not measured frame cost. Selection, scene, material and mesh queries require the expected map and no play session. Omit either switch for a narrower question. Use the registered component tools to check actual overrides. The mesh's defaults alone cannot prove placement.

Keep GIS and generation code authoritative. A temporary viewport edit is a study. Apply accepted changes in the owning source, then verify regeneration where relevant. Start configuration questions with a direct read and isolated logic with focused tests. The runtime creates much of Flint County during play. Use the actual rider view for those placements, shadow motion, mirrors and cockpit visibility. Use warmed standalone measurements for performance. Preserve all contact, collision, controller, recording and packaged checks required by the change.

One person or agent owns live reads. Verify the checkout, running project, expected map from launch arguments and idle play state before inspecting an object. Prefer registered tools. Use the repository probe only when registered tools are absent. Stop on refusal, mismatch, active play or uncertainty. Never switch clients after a refusal. Make the read before deciding, then repeat for changed assets or bindings. Reconfirm identity after an editor, build, level, worktree or session change. Share evidence only for matching inputs. Group reads outside timed runs. When unavailable, continue independent work and retry at the next suitable authorized session.

## Editor evidence at handoff

Before handoff in every mode, check a private JSON array of records alongside the brief. Include all expected milestones from the brief, even when blocked. Run this separately from storage closure and performance tests.

```powershell
.\Tools\TestEditorHandoff.ps1 -Record Saved/Study/Editor.json -Revision (git rev-parse HEAD) -Context 'profile and input version' -Milestone Oak,Graph -LiveTarget @{Oak='/Game/ArtLab/Batch01/Meshes/SM_Oak'} -OfflineMilestone Graph
```

Before collecting results, declare each required milestone exactly once as a live object with its expected path or an offline/runtime check. Keep a missing or refused live read in LiveTarget with a blocked receipt. The checker compares the submitted record with this independent scope. Reviewers must still compare the scope with the assignment.

Every row has nonempty strings for Milestone, Revision, Context, Status, Client, Operation, Target, Result, Decision and Runtime (remaining check). Use a context identifying the actual build and inputs, including uncommitted changes. Use distinct milestones for different reads. Validate separate files for different revisions or contexts.

- **Runtime or offline only** for GIS, test logic or runtime-only claims. Set Client to none. Include Reason and Alternate (the appropriate source or test). No Editor needed.
- **Blocked or unavailable** requires Reason and Alternate too. Keep the item open until it can be verified. Report partial verification when Complete is false.
- **Verified via registered MCP** (Client registered) or **Verified via repository MCP probe** (Client probe). Include Project (absolute project file), Level, Session (PID string for probe), Operation (object getter), Target (full object path), Result (compact JSON string for the returned value), Evidence (relative JSON filename) and SHA256 from Get-FileHash. Save a private evidence object containing Revision, Context, Project, Level, Session, Client, Playing (boolean false), Operation, Target and Output. For the probe keep its full returned object as Output. Use GetLodCount, GetTriangleCount or GetMaterialSlots for Lods, TrianglesLOD0 or Slots. Use GetStatistics for Statistics on Material. Supply the package path to the probe and the returned full object path (including the dot and object name) to the checker. For registered reads preserve the successful returnValue in Output alongside the request identity. Keep original tool output for manual comparison. A level or handshake alone fails.

The checker never connects to an editor. It checks required rows, identity, content hash and reported values. The reviewer still checks original transcripts, time, coverage and relevance. A hash cannot prove provenance. Distinguish mesh defaults from component overrides and runtime placements. Summarize the finding, decision, remaining checks and any blocker in the local handoff. Only share non-sensitive summaries in reviews.

## Preview first

For visual work establish the intended rider-visible difference, actual assets, limitations and representative views. Keep the control unchanged. Share the first useful link immediately, flag substitutions and ask for direction on significant creative uncertainty before broad rollout. Keep working on independent tasks. Use [world direction](WORLD_DIRECTION.md#design-decision-check) whenever the work affects the world.

For the prepared Farm 3E experiment, run from the project root in PowerShell.

```powershell
.\Tools\Preview.ps1 -Area Farm -Compare
.\Tools\Preview.ps1 -Area Farm -Variant B
.\Tools\Preview.ps1 -Area Barn -Compare -Lighting GoldenHour
```

Each command is independent. One variant takes one Unreal game session. A pair takes two sequential sessions. Use A for the original or B (default) for Farm 3E. Choose Farm for the rider route including the barn, public turn and Canoe Approach, Barn for closer study, Branches for other roads, Gates for fittings or Junctions for connections. Lighting choices are Daylight (noon), Sunrise (06), GoldenHour (18) and Night (22). These are fixed-time stills using the existing camera presets and copied rider profile. Let personal sessions finish first. Do not interrupt Tyler.

Requires the installed UE 5.9 Development Editor module, staged Yard07 and Landing.bin, prepared ArtLab01 seed and local licensed content for B. Uses [the existing runner](../Tools/SaddleGap/verify.ps1). No builds, asset preparation, ride loops or packaging. Use the normal build process first if runtime code changed. Missing private inputs are a limitation to disclose. Never substitute another scene silently.

Open the printed `Saved/Previews/<run>/index.html`. Switch views, drag the divider or use A/Split/B. Open original PNGs at native size. Keep the referenced run folders in place. The viewer links local files. Keep run folders, profiles, captures and receipts private. The preview checks completion, view order, time, matched poses and seed/module identity, plus B oak, lane and field binding evidence across the run. Bindings alone cannot prove visibility or visual quality. Inspect for weak or regressed results. Motion, contact, performance and full coverage still require separate evidence.

At **Ready to Ride**, hand off the checked shortcut as a preliminary build with a short list of open checks. Leave Unreal available for the rider. Work on offline evidence, documentation or isolated tasks in the meantime.

### Reopen a previous result without Unreal

Open the existing HTML directly. If only the viewer needs rebuilding, use the exact saved pair from a successful Farm daylight receipt. This example creates a new file alongside it. Adapt the hour and labels to the original capture. This is historical evidence.

```powershell
$folder = Read-Host 'Path to the original Farm daylight preview directory'
$receipt = Get-Content -Raw -LiteralPath "$folder/preview.json" | ConvertFrom-Json
if ($receipt.Result -ne 'Passed' -or $receipt.Purpose -ne 'Visual preview Farm Daylight A/B') { throw 'Expected a successful daylight pair' }
. ./Tools/MapC/FarmPreview.ps1
$pair = @{}
foreach ($v in 'A','B') {
    $batch = Get-Content -Raw -LiteralPath $receipt.Batches.$v | ConvertFrom-Json
    $pair[$v] = Read-FarmPreview (Split-Path -Parent $batch.Runs[0].Log) $v 12
}
Write-FarmPreview $pair Farm Daylight "$folder/review-$([guid]::NewGuid()).html"
```

## Select checks by risk

Review the actual diff and the dependencies it reaches. Combine applicable rows. Use the [test plan](TEST_PLAN.md), [regression case names and build rules](REGRESSION.md) and relevant feature checks. Build changed targets. A scoped pass only supports its named cases.

| Change | First useful check | Add when affected |
| --- | --- | --- |
| Materials, texture or light | Matched still with source and binding check | Other light or shadow, movement for shimmer, targeted GPU cost for shader changes |
| Vegetation, instances, streaming | Near and distant rider views including a second location | Approach in motion for LOD and popping, residency and shadow checks for streaming or density |
| Buildings, fence or props | Check scale, grounding, entrances and silhouette | Collision, access, regeneration and fallback if footprint or placement changes |
| Road appearance | Compare transitions at turns, shoulders and private drives | Confirm traction boundaries if masks or shared generation changed |
| Geometry, terrain or contact | Generation checks, visual vs physical profiles, seams, normals, both wheel paths | Affected routes in both directions, boundaries, collision, recovery and neighboring surfaces before playtest |
| Engine, handling, crash or timing | Relevant numerical fixtures and Core cases including Manual, Wheel and Balance | Timing tier for step sensitivity, relevant Road and crash checks and required physical validation |
| Controller, UI, saves or audio | Input, affected actions and disconnect, isolation of personal settings | Experience and reload, physical controller, audio-enabled listening and transition checks as applicable |
| Shared systems or tools | Focused fixtures, failure paths and affected callers | Integration cases for impacted dependencies and compatibility |
| Release | Full Editor gates | Separately authorized [packaged verification](WINDOWS_DEMO.md) and existing release process |

## Keep evidence useful

Record the question, settled candidate, expected time and decision before long measurements. If redirected, reconsider pending tests and preserve previous results with their original scope. Reuse only evidence whose relevant source, built module, engine, assets and dependencies, material bindings, world inputs, settings, test scenario and hardware conditions remain comparable. Rebuild or rerun the affected subset when unknown. Never carry forward a result as release evidence against the release rules.

The preview receipt links verification batches and hashes selected local inputs. It does not enumerate every dependency. The existing `Saved/SaddleGap01/Checks` batch records HEAD, module hash where available, purpose (pass `-Purpose` for a specific question), UTC start/finish, elapsed seconds and overall result after rendering checks. A process exit alone cannot pass the batch. Interrupted batches may be incomplete. Keep failed records.

For interactive handoffs report elapsed time to first useful preview and first playable handoff, active test time and overall elapsed time when useful. Use the union of test intervals. Preview totals already include their child batches. Keep unmeasured time separate.

## Test storage

Use the [assignment command](../Tools/DevelopmentStorage.ps1) from the checkout root. Start with Status. Resume an open assignment by its ID, including after a context reset. End a prior assignment only after its writers stop and its retention review is complete. An automatic ID means a test ran before Begin. Continue with that ID. Begin and End invoke [recording housekeeping](RECORDING_LIFECYCLE.md). The agent supplies those boundaries. No background service or Codex hook is required.

~~~powershell
.\Tools\DevelopmentStorage.ps1 Status
.\Tools\DevelopmentStorage.ps1 Begin -Assignment OakStudy01 -Mode Interactive
.\Tools\Preview.ps1 -Area Farm -Variant B
# Review evidence, holds, linked reports and release conditions before End.
.\Tools\DevelopmentStorage.ps1 End -Assignment OakStudy01
~~~

Use the installed UE 5.9 Python 3.13, or pass `-Python` with a compatible interpreter. Housekeeping rechecks preview media links and new review pages. It consumes only separately verified closed recording reviews. Check additional viewers with the review tool. Inspect private receipts in `Saved/DevelopmentStorage`. Status reconciles abandoned reservations only after writers have exited and charges at least the estimate. Unknown measurements stay open. Report observed bytes and the missing scope.

Require `Closed=True` from End. `PendingReview` leaves the same assignment open and its budget charged. Read `LastReview.notes` and the exact files in `LastReview.pendingReport`. Follow the [recording review](RECORDING_LIFECYCLE.md) to classify media, repair new viewer failures and resolve incomplete measurements. Repeat End under the same ID. A pending review allows independent work within the same budget. A clean close archives the ledger. Use a fresh ID only for a new brief.

### Limits and custom producers

Interactive and Integration share a 5 GiB default per assignment. Overnight uses 15 GiB. Separate invocations and A/B variants in one checkout use the same locked ledger. New reservations and completed output before scratch cleanup count against the limit. Cleanup cannot reset it. Warn from 512 MiB, require written justification at 1 GiB. Increase only with Tyler's explicit approval using `Extend -Assignment <id> -LimitGiB <total> -Authorization "<owner approval reference>"`. The reference documents authority, it cannot grant it. Keep a single owner checkout per assignment. Other clones have separate ledgers.

Preflight leaves 30 GiB free plus 256 MiB polling headroom. When low, stop expensive work, use Status with producers idle to run verified housekeeping, reassess and report. Continue reading sources or existing evidence. No purge of protected files. The guard samples active isolated children, every second for managed Unreal, every 250 ms for Run. It can stop its own isolated writer. It is a forecast and polling guard, not a filesystem quota. Bursts can overshoot. Regular capture-free pacing skips recursive measurement while moving. Regression cases are checked between calls. Unmanaged caches, build products, packages, unrelated processes, other drives and arbitrary detached child trees need separate preflight.

For a synchronous custom test use `Run -FilePath <producer> -Arguments '<arguments with "{Output}">' -EstimateMiB 256 -Purpose "<question>"`. Write directly to the allocated folder. For private verification launchers that synchronously create new profile directories in a fixed project location, use `-ChecksRoot Saved/<study>/Ride/Support/Checks` instead of the placeholder and pass the launcher's verification arguments. Only new profiles count. Existing private scripts and personal shortcuts remain untouched. Route custom tests through Run or integrate the [reservation and monitoring functions](../Tools/StorageBudget.ps1) into the actual writer. Do not wrap personal rides, detached processes or tools writing elsewhere. Preview, Saddle Gap, regression and sound review have built-in accounting. Review custom outputs even when the producer exits successfully.

Use [verify.ps1](../Tools/SaddleGap/verify.ps1) for compatible runs. [Preview.ps1](../Tools/Preview.ps1) uses the same runner. Pass `-KeepArtifacts` to either for signed-off controls, full seed replay or shader diagnosis. A `.keep` file in a run root before finalization also pins that run. The launcher, its seed and existing runs are outside automatic cleanup.

- `-MaxNewMiB` is an additional batch ceiling. Even the first run must fit. Zero leaves the assignment rules active. Forecasts include a profile allowance, views, film, CSV frames, shadow replay pose list and the fixed P021 crop where applicable. Increase the forecast for unusual settings with `-EstimateMiB` and supply `-Justification` when required. A budget stop fails the batch and preserves evidence.
- Start with one view set. A 600-frame 960 by 360 BGRA crop alone costs about 791 MiB. Request raw captures only for frame analysis. Keep benchmarks capture-free unless specifically measuring capture cost. Reuse the accepted A control only when the relevant inputs still match.
- [TestArtifacts.ps1](../Tools/TestArtifacts.ps1) records fresh run ownership in memory. Register the copied audio before launching. Only after the whole batch passes the render checker does it remove WAV copies matching both their original SHA-256 and the preserved source, identical shader key dumps backed by `Saved/ShaderRepresentatives`, and empty scratch directories. `scratch.jsonl` lists each proposed removal and its restore source. Check for a surviving copy first. To restore a missing file, verify the source hash, copy it under the run's Saved folder at `Copy` and verify again. Never overwrite a changed file.
- Logs, images, recordings made during the run, raw comparisons, pose data, timings, settings and viewer links stay in place. Failed, timed-out, pinned and interrupted runs stay intact. No age-based cleanup. For new harnesses, reuse the runner or its fresh-run functions and evidence gate. Existing private launchers and custom scripts under Saved are unchanged and do not inherit this policy automatically.
- Batch JSON records each run's `Artifacts`, total `RetainedBytes` and `ScratchBytesSaved` after charging new shader representatives. Subtract recovery journal bytes for net savings. Incomplete measurements use null totals and observed bytes. These are logical file bytes excluding batch metadata. [VerifyRegression.ps1](../Tools/VerifyRegression.ps1) measures new or changed files before and after each case even when its log fails validation. It leaves shared files intact. Never add those references to another total for the same files.

Run `.\Tools\TestWorkflow.ps1`, `.\Tools\TestRegressionAccounting.ps1` and `python -B Tools/test_recording_lifecycle.py` offline. See the [live study](WORKFLOW_02.md) and [accountability update](WORKFLOW_021.md).
