# MotoSim storage and MCP-first workflow review

28 December 2026 · Project manager review · Owner reviewer Tyler

Review branch `codex/mcp-first-artifacts` · Base `15d81cf` · Workflow implementation `c476114`

## Decision summary

The emergency cleanup recovered **189.24 GiB across five approved passes**. Free space rose from **4.83 to 192.61 GiB** over the entire cleanup period. The new workflow targets two recurring costs. It uses the open Unreal Editor for questions the editor can answer and removes verified scratch copies from successful automated checks. The simulator, its content and the accepted performance builds are unchanged.

**Recommendation for review** — Keep the workflow on the review branch for one live visual assignment. Measure time to the first useful rider view and retained bytes before adopting it more broadly. No merge, release or additional deletion is requested.

## What filled the drive

Isolated test profiles copied the same audio bank on every run. Shader diagnostics repeated across profiles. Image sequences, profiling tables, raw flicker recordings and older standalone builds accumulated alongside final reviews. Several HTML viewers load images directly from test folders. A folder being ignored by Git says nothing about whether it can be removed safely.

The two audio passes alone found **39,480 identical WAV copies in 1,128 test profiles**, totaling **49.79 GiB** of file data. A single 600-frame, 960 × 360 BGRA sequence takes **791 MiB**. Repeating that capture for every exploratory change can exhaust a drive even when audio cleanup works perfectly.

### Reconciled cleanup receipts

| Approved pass | Files removed | Free space gained | Scope |
| --- | ---: | ---: | --- |
| Initial regenerable files | 1,295 | 11.99 GiB | 1,292 duplicate shader diagnostics and three precompiled headers |
| Historical outputs | 54,528 | 102.30 GiB | Prior visual runs, film frames, 15 experimental raw captures and 15 retired package payloads |
| Historical audio copies | 21,315 | 26.92 GiB | 609 profiles with 35 verified copies each |
| Remaining regenerable files | 20,109 | 27.60 GiB | 18,165 audio copies, 504 duplicate diagnostics and 1,440 staged or cooked files |
| Remaining historical outputs | 3,726 | 20.43 GiB | 13 superseded flicker trials, 1,620 film frames, 2,066 screenshots and 27 profiling CSVs |
| **Total** | **100,973** | **189.24 GiB** | **16,020 empty directories also removed** |

The table sums free-space changes measured within each pass, including the empty-folder work in the fourth pass. Other drive activity between passes accounts for the difference from the **187.77 GiB net gain** measured from the first reading to the last. The removed files had a combined logical size of **189.01 GiB**. These measures describe the same cleanup and must never be added together. All GiB values use 2³⁰ bytes.

The final project scan recorded **157.82 GiB, 122,410 files and 58,217 folders**. This is a historical checkpoint. Future builds can regenerate the headers and cooked output. Folders with operational or uncertain dependencies were left in place.

### Preservation and irreversible trade-offs

- SHA-256 checks covered 105 preserved source entries across three audio trees. Each removed WAV matched a retained source. Fresh rides copy the seed again. Replaying an old test profile in place can require restoring its audio first.
- All 109 checked shortcut targets resolved. Nineteen package launchers remain, including five builds with their own launch script but no identified external shortcut. No launcher was exercised by starting a game during this review.
- Performance 02 and 02.1 retained their current comparisons, including E and F. The final check covered 51 full raw sequences, including the 28 required by the shadow comparison, both viewer payloads and 1,364 review links. File metadata was compared across the last cleanup pass. Audio sources and the three final Rider Experience videos also received content hash checks.
- All three final Rider Experience videos decoded through 810 frames each. Their 24 additional stills remain. The retired source frames and superseded trials were removed permanently. Those exact frames cannot be reconstructed from the compressed movies. Historical references to retired packages or source frames may no longer resolve.
- Detailed deletion lists, machine paths, launch targets, audio hashes and private captures remain local. The old receipts document completed work and must never be replayed.

## How the new workflow works

### Inspect the open editor first

[AGENTS.md](../AGENTS.md#mcp-first-for-editor-work) now directs visual work to start with the registered Unreal Model Context Protocol (MCP) connection when appropriate. Confirm the project and level, inspect a representative selection and its mesh or material bindings, and reuse the same camera for authorized iterations. A developer investigating bright foliage can identify which leaf material is actually bound before paying for another full ride.

The optional [editor probe](../Tools/EditorContext.ps1) checks that the local listener belongs to an editor opened with this checkout's project path. It can read the current level and, after an expected-level match, the selection. It does not start Unreal, change plugins, edit content or save a level. Stop on denial or mismatched identity. Never interrupt a personal ride.

If the editor cannot answer the question, use matching saved evidence or a focused [runtime preview](../Tools/Preview.ps1). GIS and generation code remain authoritative. Runtime-generated scenery, motion, mirrors, tire contact, controls and frame pacing still require their appropriate runtime checks. Use warmed measurements without capture overhead for performance comparisons.

### Manage new test output automatically

| Situation | Behavior |
| --- | --- |
| New managed run passes the entire render gate | [TestArtifacts.ps1](../Tools/TestArtifacts.ps1) verifies the copied WAV against its pre-launch digest and the preserved source. It keeps one independently verified shader diagnostic per hash and removes only verified duplicates and empty scratch folders. |
| Changed audio, unknown ownership, failure, timeout or interruption | Preserve the affected material. Cleanup never adopts an older run. Use `-KeepArtifacts` for complete baselines or place `.keep` in a run root before finalization. |
| Repeated checks | [The runner](../Tools/SaddleGap/verify.ps1) accepts `-MaxNewMiB`. It measures completed runs before cleanup and stops before the next run if the limit has been reached. Zero disables this optional limit. A single run can exceed it. |
| Large or shared evidence | Runs or regression cases above 512 MiB raise a warning. Screenshots, raw recordings, comparisons, timings and logs remain available. [Regression checks](../Tools/VerifyRegression.ps1) count referenced bytes without deleting shared outputs. |

The batch receipt reports retained bytes and scratch savings after accounting for newly stored shader representatives. A local journal records restore paths and hashes. Private launchers and independent scripts do not automatically inherit the managed runner. No scheduled cleanup, age-based purge or retrospective scan was installed. See the [operator guide](DEVELOPMENT_WORKFLOW.md#test-storage) for controls and recovery.

## Verification and open decisions

| Evidence | Result |
| --- | --- |
| [Offline workflow suite](../Tools/TestWorkflow.ps1) on Windows PowerShell 5.1 and PowerShell 7 | Passed with synthetic profiles, simulated MCP responses, paired previews, changed source and copy checks, pinning, failed runs, budget stopping and regression accounting |
| Saddle Gap pacing fixtures | 13 passed |
| Historical preview compatibility | All 140 image links resolved. Six runs covering 84 frames passed the current binding checks. Four earlier Roadside runs lack the required material or vegetation evidence. Their images remain available. |
| Live Unreal MCP and ride validation | Pending. The probe found no verified editor and sent no request. Server startup appeared in 505 of 506 earlier performance logs, with no explicit tool invocation found. Startup alone cannot establish tool usage. |

For the next visual assignment, record the editor project and level, the tool result that informed a decision, the number of game launches, time to first useful preview, and retained bytes. Compare with a similar previous task. Confirm one successful and one pinned run on the real runner and reopen their views. Report any missed evidence or performance regression before expanding adoption.

The Interactive target remains **10–15 minutes to first useful feedback where practical**. No measured percentage improvement in development speed or future storage growth is claimed. Use the [workflow guide](DEVELOPMENT_WORKFLOW.md) for mode selection and testing scope.
