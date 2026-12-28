# Choosing the next useful check

Use plain language in the brief. “Adjust the gate finish” uses **Interactive** by default. “Integration — verify the new surface against both approach roads” selects combined checks. “Overnight — measure warmed runs and review coverage” selects broad work. See [the standing instructions](../AGENTS.md#development-modes) for targets and authority. A mode never changes ownership or grants release permission.

## Live editor first

For an editor-visible change, answer one concrete question in the existing Unreal session before spending time on a ride. For example, identify the selected oak and its actual leaf material, adjust an authorized test copy, then compare the same camera and light. Use the registered Unreal MCP tools when present. Confirm the editor's project and level first. Discover the available tools, then use narrow reads such as `GetCurrentLevel`, `GetSelectedActors`, `GetCanonicalActorState` and `GetUsedMaterials` when offered. Check one representative object before requesting an inventory. A loaded actor count cannot establish visible instance counts. Record the tool, object and finding in the handoff.

For MotorcycleSimulator without a registered client, these optional [read-only checks](../Tools/EditorContext.ps1) use the existing local UE server. Use the actual expected map. Do not use a different connection after a refusal.

```powershell
.\Tools\Preview.ps1 -InspectEditor
.\Tools\EditorContext.ps1 -ExpectedLevel /Game/Maps/FlintBend -Selection
```

The probe checks that the local listener belongs to UnrealEditor launched with this checkout's absolute project path. It ignores game sessions, uses loopback only (default port 8000), reads the level and optionally the selection, then closes its own MCP session. No plugin or client setup, map changes, saves, captures or Unreal launches. A closed editor, a relative project path or inaccessible process metadata can give `Unavailable`. Respect approval prompts and stop that operation on denial, wrong identity or unexpected state. If the editor is absent, use existing evidence or a focused runtime check when the PC is free. Never close the user's apps.

Keep GIS and generation code authoritative. A temporary viewport edit is a study. Apply accepted changes in the owning source, then verify regeneration where relevant. The runtime creates much of Flint County during play. Use the actual rider view for those placements, shadow motion, mirrors and cockpit visibility. Use warmed game measurements for performance. Preserve all contact, collision, controller, recording and packaged checks required by the change.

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

Use [verify.ps1](../Tools/SaddleGap/verify.ps1) for compatible runs. [Preview.ps1](../Tools/Preview.ps1) uses the same runner. Pass `-KeepArtifacts` to either for signed-off controls, full seed replay or shader diagnosis. A `.keep` file in a run root before finalization also pins that run. The launcher, its seed and existing runs are outside automatic cleanup.

- Check free space with `Get-PSDrive C` on the project drive. Set `-MaxNewMiB` on the runner for repeated work. For example, `-Runs Check,Views -MaxNewMiB 512` stops before Views if Check already wrote at least 512 MiB. The limit checks completed runs before cleanup. It cannot interrupt a run. A budget stop marks the batch unsuccessful and preserves the evidence. Zero disables the limit for compatibility.
- Start with one view set. A 600-frame 960 by 360 BGRA crop alone costs about 791 MiB. Request raw captures only for frame analysis. Keep benchmarks capture-free unless specifically measuring capture cost. Reuse the accepted A control only when the relevant inputs still match.
- [TestArtifacts.ps1](../Tools/TestArtifacts.ps1) records fresh run ownership in memory. Register the copied audio before launching. Only after the whole batch passes the render checker does it remove WAV copies matching both their original SHA-256 and the preserved source, identical shader key dumps backed by `Saved/ShaderRepresentatives`, and empty scratch directories. `scratch.jsonl` lists each proposed removal and its restore source. Check for a surviving copy first. To restore a missing file, verify the source hash, copy it under the run's Saved folder at `Copy` and verify again. Never overwrite a changed file.
- Logs, images, recordings made during the run, raw comparisons, pose data, timings, settings and viewer links stay in place. Failed, timed-out, pinned and interrupted runs stay intact. No age-based cleanup. For new harnesses, reuse the runner or its fresh-run functions and evidence gate. Existing private launchers and custom scripts under Saved are unchanged and do not inherit this policy automatically.
- The batch JSON includes each run's `Artifacts`, total `RetainedBytes` and `ScratchBytesSaved` after charging new shader representatives. These are logical file bytes, excluding batch metadata and unaccounted incomplete runs. Review warnings for runs over 512 MiB. [VerifyRegression.ps1](../Tools/VerifyRegression.ps1) records each case's `outputBytes` and leaves shared files intact. Never add those references to another total for the same files.

For offline validation run `.\Tools\TestWorkflow.ps1`. It uses synthetic profiles and simulated editor and game responses in a disposable directory. A live editor connection and actual ride still need their own evidence.
