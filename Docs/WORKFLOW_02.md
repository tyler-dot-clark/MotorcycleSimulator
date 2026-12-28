# MotoSim development workflow 02

**Historical snapshot.** [Workflow 02.1](WORKFLOW_021.md) supersedes the Performance 02.1 raw retention decision and adds mandatory recording review and regression accounting.

28 December 2026 · Review for Tyler and project management · Base `2bd0da8`

**Use the editor to answer asset questions, then run only the simulation check needed to verify the ride.** Charge repeated tests to the same assignment. Keep their conclusions, current controls and necessary comparisons. Close temporary media after analysis. See the [operator guide](DEVELOPMENT_WORKFLOW.md#test-storage) and [recording review](RECORDING_LIFECYCLE.md).

## Storage result

| Measurement | Result |
| --- | ---: |
| Free on C at start and closing inventory | 210.86 → 213.60 GiB |
| Main checkout, logical | 157.825 → 154.992 GiB |
| Main checkout, allocated | 158.031 → 155.184 GiB |
| Historical review | 51 complete raw clips, one short fixture, three empty markers, 39 MP4s across projects and multiple frame sets |
| Permanently removed | 2 raw clips, 6 MP4s, 1,428 intermediate frames and 8 decode samples |
| Historical media removed | 3,111,728,765 bytes or 2.898 GiB |
| Other recovery on the live preview | 51.04 MiB net, including journal cost |
| Managed test output charged / retained at finalization | 115.99 / 64.95 MiB |
| Wider local development output observed / remaining | approximately 136.9 / 74.5 MiB |

The five previous cleanup passes are excluded. Initial logical size was measured before launching the editor. Windows file allocation was sampled separately shortly afterward and again after verification. Allocation includes filesystem rounding and can count hard-linked paths more than once. Counts include ignored and hidden files, skip reparse points and include the nested worktree once. The wider estimate counts recently written Saved and Intermediate files, retired preview scratch and an 11.32 MiB temporary audit index. It includes rewritten files, excludes transient test fixtures and external caches, and cannot measure every write. The ledger counts the viewer, its child run and two Input runs separately. The wider and managed measurements overlap. Concurrent drive activity makes the 2.74 GiB net free-space change different from logical removals.

### What was retired and what still matters

- Two superseded Performance 02.1 parked pilots used the old station and earlier build. The corrected station, moving E/F trials and live controls remain. Retained all 600 poses per pilot, metrics, event tables, stills, logs and run pointers. These two raw clips accounted for 1.545 GiB.
- Four obsolete 357-frame vegetation sweeps matched the corrected comparison's frame keys, stations, eyes, speed and settings. The accelerated harness had left up to 1,297 requests pending. The final sweep reached zero. Keep FinalMove A and B and all 714 viewer frames.
- Removed short encoder probes, the editor crash first cut and redundant mountain decode extracts after checking the final movies. The preserved crash comparison decodes to 2,130 frames, the mountain review to 528, the approach to 232 and each of the three Rider Experience movies to 810. No exact duplicate MP4 was found. The 21 original MOV files and supplied source media were excluded.
- The private manifests under `Saved/Workflow02` record exact paths, sizes, hashes, origins, checks, disposition and recovery. Group reasons apply to every listed member. The manifests are historical receipts. Never replay them. The removed pixel streams are no longer recoverable from their summaries.
- After retirement, all 28 required raw sequences, both large viewer payloads and 1,364 performance review links passed. A separate media check resolved 6,626 references across previews and selected performance and vegetation pages, including dynamically composed motion paths. Those scopes overlap. All 105 protected source entries, 42 seed entries and 109 shortcut paths and targets checked out. No shortcut was launched as part of this audit.
- The broader inspection covered 142 pages and templates. Some older Check85 copies expect parent-relative paths. Helmet views at 06:40, Farm 3E Draft and MapProbe had unresolved references before cleanup. Retain their remaining inputs. Reconcile or explicitly retire these copies with their owners before further consolidation. Static extraction cannot prove all generated browser paths or playback.

### Largest remaining consumers

Figures are approximate logical GiB. Nested rows and extension totals must not be added to their parents.

| Location or type | GiB | Value and release condition |
| --- | ---: | --- |
| Main Saved | ~129.2 | Mixed evidence, profiles, launches and source material. Never sweep as a unit. |
| Performance 02.1 | ~48.2 | 49 full raw inputs consume 37.85 GiB. 28 back the score review, 17 feed motion generators and four preserve unique D/E/F and held-sun controls. Keep until consumers migrate, the flicker investigation closes and controls are released. Keep the short synthetic decoder fixture. |
| SaddleGap01 | 21.75 | Runtime profiles, captures, road tests, editor previews and motion viewers. Release a sequence only after verifying every consuming viewer and generator. |
| Packaged | 20.27 | Launchable builds and comparison payloads. Keep until explicit build retirement. |
| Performance 02 and 01 | 9.65 and 6.41 | Render studies, mirror and timing comparisons. Preserve accepted baselines and unresolved defects. |
| Automation and Screenshots | 5.64 and 4.43 | Historical case evidence and loose captures with mixed ownership. Revisit by case, including active UI and handling references. |
| Fire Tower M6 and M2 | 4.34 and 3.56 | Seams and streaming comparisons tied to reports. Preserve until their comparison workflows are replaced. |
| AudioReview | 3.04 | Engine and crash listening references. No audio retirement in this pass. |
| Main Git, Binaries, Intermediate and IDE data | 0.94, 0.92, 0.64 and 0.16 | History and current development products. Cooked, staged and individual shader dumps are currently minor. |
| Fab, separate playtest worktree, ArtLab and vegetation sandbox | 11.40, 7.63, 2.96 and 1.73 | Source and licensed downloads, release verification, studies and comparison media. Leave originals and linked experiments intact. |
| Local Unreal data | 4.80 | Mostly shared Zen cache. Retain for warm starts. |

The initial sweep also covered GIS, collaboration and temporary Unreal build folders. Across the main checkout, CSVs totaled 6.30 GiB, traces 1.36 GiB and viewer JavaScript 8.33 GiB. The latter contains image payloads. Nine groups of equal-name, equal-size asset and package candidates of at least 32 MiB had identical SHA-256 content, about 3.15 GiB beyond the first copies. Separate packages, source archives and working copies have independent consumers. No cross-project deduplication was performed. A future opportunity is migrating the 13 motion viewers to a shared verified frame store. Keep lossless data for exact flicker measurements and use encoded clips for presentation only.

## Live study

The question was whether the oak actually used the expected bark and leaf materials. The registered client tool namespace was unavailable in this session. The repository's verified loopback probe spoke to the real Unreal MCP server on UE 5.9. The project path, owning process, expected FlintBend level and non-play state matched. No plugin, project, setting or asset changes were requested. An editor source import prompt was left untouched.

| Path | Feedback | Launches and artifacts |
| --- | --- | --- |
| MCP inspection | Editor initialized in ~31 s. After discovery the combined scene and mesh read took 2.55 s warm. First viewport at ~111 s from launch, oak thumbnail at ~132 s including discovery. | One editor, one application screenshot and one thumbnail totaling 412,319 bytes. No recording. Explicit editor log 437,453 bytes. |
| Farm 3E B daylight | First image at 73.66 s, viewer at 88.40 s. All 45 checks passed. | One game launch, 14 linked stills, zero recordings. Run footprint 115.51 → 64.47 MiB plus the small viewer. |
| Additional Input regression | Stale-module preflight stopped one request. First actual test failed. Isolated rerun passed in 14.08 s. | Two headless launches. Both results and warnings retained. |

No builds, packages, installs or user interventions. The two visual methods answer different questions and give no controlled speedup percentage. The warm read can avoid a game launch when only an asset binding matters.

- Actual MCP calls included GetCurrentLevel, IsPIERunning, GetCameraTransform, FindActors, GetLabel, GetComponents, GetUsedMaterials, GetLodCount, GetTriangleCount, GetMaterialSlots, GetMaterial, CaptureEditorImage and CaptureAssetImage. The camera was at the origin. Nine loaded actors included editor infrastructure. The practice actor had six components, with no materials returned for its billboard. The editor image showed sky and horizon. Scenery is generated during play.
- The oak had five LODs and 338,849 LOD0 triangles. Bark and Leaf resolved to M_Bark and M_OakLeaf. The first runtime view reported 471 submitted instances on each binding. These are the same trees. Submission alone does not establish visible pixels. The first helmet image was inspected and the 14 ordered views remain local until this review is retired.
- The regression runner previously compared a private CountyShade implementation to the game DLL. The shade DLL was newer than that source, so comparing each to its owning module avoided a redundant build. Shared inputs remain guarded. The first Input test observed zero instead of −0.500 on the inverted synthetic axis. With physical Windows gamepad polling disabled for headless synthetic Input only, the unchanged assertion passed. 25 engine warnings remained, including editor UI registration and TextureGraph messages. This single rerun does not isolate every possible cause or validate a physical controller.

## Operating decision and verification

Keep incremental builds and the shared shader cache. Avoid recooking, packaging or repeating a control unless the affected inputs or verification boundary requires it. Reopen linked viewers when poses, modules, profile hashes and bindings still agree. Compare numbers automatically before selecting frames. Keep manual judgment for appearance. Run offline checks independently of editor work and serialize Unreal sessions. Never benchmark with competing work. Use fresh test profiles for isolation and retire verified scratch after success. At this run's cache state 100 similar previews would avoid about 4.98 GiB of scratch, while their retained images would still consume space.

- Windows PowerShell 5.1 and PowerShell 7 passed [workflow fixtures](../Tools/TestWorkflow.ps1) including synthetic budgets, multi-run previews, first-run refusal, low disk, failure, interruption, private output, pinning, changed and missing sources, module timestamp guards and repeated housekeeping.
- Python 3.14 passed 20 [recording lifecycle tests](../Tools/test_recording_lifecycle.py) and 13 Saddle Gap pacing fixtures. Destructive fixtures were isolated. Automatic retirement requires a verified engineering decision and fresh identity and dependency checks. Unknowns remain protected.
- Runtime checks used the installed Development Editor products on the working changes above `2bd0da8`. No simulator source, content, physics, input mapping or launcher edits. No full release, rendering benchmark, packaging or physical controller claim. Private adapters and the sound guard were not exercised against a real personal launcher or audio capture. No live disk exhaustion was induced.
- The assignment ledger is per checkout. Use explicit Begin and End at agent boundaries. Private producers must opt in. Bursts can outpace polling, so keep estimates conservative. Independent engine caches and unmanaged output are outside the ledger. Recheck ledger versus disk growth after the first overnight assignment before considering a broader guard.
