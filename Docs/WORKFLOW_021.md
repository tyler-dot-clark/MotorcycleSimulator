# Workflow 02.1 | Recording accountability

28 December 2026 · Review for Tyler and project management · Base `27da1c3`

**The 49 historical Performance 02.1 raw captures and their obsolete playback data have been retired.** This closes the storage investigation. Motion quality remains a separate rider judgment. No simulator source, assets, settings or playable builds were changed.

## Closing inventory

| Metric | Result |
| --- | ---: |
| Free disk space before | 213.54 GiB |
| Free disk space after | 260.23 GiB |
| Initial checkout size | 154.99 GiB |
| Final checkout size | 108.16 GiB |
| Historical Performance 02.1 full recordings identified / removed | 49 / 49 |
| Raw recording storage recovered | 40,642,560,000 bytes (37.85 GiB) |
| Additional historical media recovered | 9,648,495,146 bytes (8.99 GiB) |
| Total verified media removed | 50,291,055,146 bytes (46.84 GiB) |
| Assignment-generated storage | 883,958 bytes observed in 29 new or rewritten Saved files |
| Final assignment-retained storage | 661,937 bytes in new receipts and numerical evidence, included above |
| Unreviewed / uncertain recordings in this assignment | 0 / 0 |
| Protected recordings in this assignment | 0 new, 14 previous comparison stills reverified separately |
| Net free space recovered | **46.69 GiB** |

Logical checkout measurements include hidden, ignored and Git files, before work and after housekeeping, before the final documentation commit. Free space measures the whole volume, including concurrent activity and allocation rounding. The observed output excludes transient fixtures, overwritten intermediate versions, repository edits and external caches. No new gameplay recordings or live test runs were charged to the real assignment. Destructive workflow fixtures used disposable checkouts and separate ledgers.

## Evidence and retirement

- Verified the 28 scored runs, 17 motion inputs and four historical controls against the earlier identity inventory, sampled digests, exact size, automated or live diagnostic flags, closed logs, continuous 600-frame indices, saved metrics and stills. Preserved poses, settings, checkpoints, event tables and code. Verified all 2,033 removed paths absent against the private itemized receipt in `Saved/Workflow021/Retired.jsonl`. Never use it as a deletion list.
- Migrated the 28 Raw links to pose CSVs and replaced 12 historical playback pages in place with static summaries. Removed their 1,800 generated data chunks (8,942,718,096 bytes) after checking wrapper, names, counts and aggregate sizes. Kept the generator sources, templates and separate synthetic decoder demo. Recorded 44 measurements from four diagnostic grayscale extracts in `DuskPulseResults.txt` before retiring those extracts (23,040,000 bytes). Preserved the small user-footage analysis input and original media.
- The local `Saved/Performance021/links.py` now checks the retained evidence. All 1,374 review references, 28 pose tables and 12 study summaries passed after removal. The old recordings cannot be replayed. For a new issue, use the [historical conditions](PERFORMANCE_021.md) and fresh run names. B through F have source references `2610b19`, `d43835d`, `9ac4cd6`, `21dec9f` and `15d81cf`. The 26.37 MiB synthetic fixture and three empty failure markers remain.
- Retired 180 superseded parked Performance 02 frames (682,737,050 bytes) from the two early A/B pilots. Kept frames 1, 25 and 48 cited by the experiment notes and both complete final runs. Performance 01 motion sets remain linked. The two unlinked Performance 02 road sequences document a deferred FC-0063 review. No other project was cleaned.
- Verified 42 seed hashes and 17 Performance ride shortcut targets. No shortcut was launched. Assignment closing checks resolved 1,612 media references with zero failures. These scopes overlap.

The separate, unscoped inventory found **33,690 legacy media files without registry decisions**, including stills, individual frames, generated audio and five Rider Experience movies. This is a file count, not a count of forgotten videos or a deletion recommendation. The 14 existing Farm preview holds were rebound to their test ID after verifying origin and media hashes. They expire when the comparison is retired and its binding evidence superseded. The historical scan flagged 3,288 relative references in two Check85 copies and seven other apparent generated path fragments. None matched a retired path. The older [Workflow 02 audit](WORKFLOW_02.md) already noted Check85 path issues. Preserve unrelated evidence pending separate review.

## Fixes and tests

1. At the base revision a valid Saddle Gap recording passed the provenance check while housekeeping reported zero unreviewed files and End closed the ledger. Discovery only scanned custom folders. The [recording lifecycle](RECORDING_LIFECYCLE.md) now inventories supported roots independently of deletion eligibility, freezes new private profile membership, deduplicates repeated paths and supports exact sequence lists. End returns `PendingReview` for unreviewed media, uncertainty, invalid metadata, viewer problems, failed cleanup or incomplete accounting. It writes no clean archive until resolved. The standing owner authorization and protection rules are in [AGENTS.md](../AGENTS.md#test-storage).
2. Missing and stale log fixtures each omitted 402 generated bytes at the base. Both now account for 402 bytes, including a nested partial recording. Partial logs charged 416 bytes. Crash and timeout simulations each charged 402 bytes. A 2,048-byte abandoned write against a 32-byte estimate was charged once. Missing measurement data preserved an unknown result and a charged reservation. Restoring the verified baseline allowed reconciliation. The [regression runner](REGRESSION.md) finalizes changed output independently of the verdict.

Passed [workflow](../Tools/TestWorkflow.ps1) and [regression accounting](../Tools/TestRegressionAccounting.ps1) fixtures on Windows PowerShell 5.1 and PowerShell 7, 27 [recording tests](../Tools/test_recording_lifecycle.py) and 13 Saddle Gap pacing tests on Python 3.14. This includes unreviewed and uncertain closure, viewer failure, reclassification, verified removal, repeated housekeeping, shared roots and cumulative budget refusal. The [5/15 GiB budgets, 30 GiB reserve, 512 MiB warning and 1 GiB justification](DEVELOPMENT_WORKFLOW.md#test-storage) remain in force.

Fixed regression cases use preflight and pre/post snapshots outside timed sections. No polling or extra competing workload was added to measured passes. Shared-folder deltas can include concurrent writes or miss transients and replacements with identical metadata. Suite summaries and compiler outputs are outside case totals. Custom producers must use the guarded adapter. External paths, dynamically constructed links and unsupported media need explicit review. The workflow cannot enforce a filesystem quota. No Unreal launch, build, gameplay regression or visual fix is claimed.
