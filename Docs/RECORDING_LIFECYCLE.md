# Test recording lifecycle

Use [the development workflow](DEVELOPMENT_WORKFLOW.md) for the assignment budget and the cheapest reliable check. The assigned developer owns the evidence review. Tyler's standing authorization covers verified obsolete MotoSim test recordings. Keep uncertain material. Never use this workflow on user recordings, audio, licensed assets, personal profiles or project sources.

## Before recording

Record the question, assignment, and why a prior result, a number or a still cannot answer it. Benchmarks normally run without capture. Choose the shortest useful duration, crop, frame rate and resolution. Use efficient video for judging motion. Preserve lossless pixels when measuring temporal effects. Estimate raw bytes as width × height × bytes per pixel × frames, plus audio, conversion output, test profile and safety margin. Reserve space with the assignment workflow before starting a capture. This tool does not launch a recorder or grant more budget.

Use Python 3.13 or newer on Windows from the checkout root. Use the same interpreter as the assignment tools. For a custom test, allocate a unique local output folder. Have the guarded producer write each generated media file directly in that folder. Keep source recordings elsewhere.

~~~powershell
$session = python -B Tools/RecordingLifecycle.py new --assignment MirrorStudy --purpose "Which frame first shows the mirror delay?" | ConvertFrom-Json
$clip = "$($session.directory)/mirror-delay.bgra"
~~~

The other supported input is existing generated imagery directly under a recognized Saddle Gap run's Saved directory or its Screenshots/WindowsEditor subfolder. The closed log must identify that same automated test root. Inputs are checkout-relative. Other legacy paths require separate case-by-case engineering review. Never copy old media to a managed folder to make it eligible.

## At analysis close

For each substantial capture record its assignment, purpose, classification, reason and concrete review endpoint. The review command takes exact file names and never expands a directory. It can take several files from one study.

| Classification | Decision |
| --- | --- |
| active, defect | Keep until the investigation closes or the defect is fixed and retested |
| baseline, comparison, pinned | Keep until replaced and explicitly released by the responsible reviewer |
| uncertain, original | Retain. An original cannot be released |
| analyzed, superseded | Remove exploratory or intermediate media after the measurements or successor are documented |
| resolved | Remove failed experiment media after resolution and preservation of the finding |
| converted | Remove raw frames only after verifying the conversion and recording frame count, duration, decoding and suitability for the analysis |
| duplicate | Remove the redundant copy after byte comparison against an independent survivor |
| selected | Remove intermediate stills after selecting final evidence and verifying viewer bindings |

Example for a test clip still needed by an investigation

~~~powershell
python -B Tools/RecordingLifecycle.py review $clip --assignment MirrorStudy --purpose "Measure frame delay" --status defect --reason "Timing remains unexplained" --until "Fix passes the same frame test"
~~~

Use a .keep marker at run or folder level, or append .keep to a filename, for a hard hold. A .active marker protects an open writer. Protected classifications require a fresh review with the matching --release classification before retirement. Never remove a marker or change a classification just to make space.

### Editor thumbnail refreshes

Unreal may refresh `Saved/AutoScreenshot.png` when the editor exits. If an earlier version is already classified as an original, inspect the new file and confirm the producing session. Use `review Saved/AutoScreenshot.png --editor-thumbnail --status original` with the assignment, test, purpose, reason, permanent retention endpoint and separate session evidence. This records the new identity and digest alongside the unchanged original review. Inventory shows the additional records under `editorThumbnails`. A later change requires another review. No thumbnail version can be released for removal.

### What --verified certifies

1. Confirm the exact file came from a MotoSim test. Exclude original media, third-party assets and source data.
2. Confirm closure with the current investigation and defect records. Preserve unresolved failures, pins, accepted controls, performance baselines and required visual comparisons.
3. Preserve useful findings or a superior replacement and the ability to verify the accepted build. Record the details in a durable, separate local text, JSON, CSV, Markdown or log file.
4. Verify no viewer, report, launcher, manifest, test utility or workflow depends on the candidate. Include dynamically constructed names, external worktrees and private scripts. Verify any conversion yourself. Check that no capture or writer is active.

Only after these checks, an example retirement review would be

~~~powershell
python -B Tools/RecordingLifecycle.py review $clip --assignment MirrorStudy --purpose "Measure frame delay" --release defect --status resolved --reason "Retest passed and timing is preserved" --until "Retest documented" --evidence Saved/MirrorStudy/retest.md --verified
~~~

For converted or duplicate data also supply --preserve with the independently retained media path. The tool binds the producer record, media, findings and any survivor to file identities and SHA-256 hashes. Duplicate status requires matching bytes. Never mark active evidence as a duplicate merely because another copy exists.

## Assignment housekeeping

Begin and End use the locked assignment scope. The independent inventory covers managed run folders, private profiles created by Run, regression output deltas, direct captures under Saved, Saddle Gap runs, automation, screenshots, movie and video outputs, performance studies, sound reviews, previews and conventional private Ride/Support/Checks folders. It also finds partial files, empty markers and paired viewer chunks. Copied audio banks are excluded. Arbitrary producers must use Run or an integrated reservation. Historical files outside reserved roots are separated using creation or modification time for reporting only. Never use a timestamp to authorize deletion.

The same path counts once, including in shared directories. A review binds the assignment, test, exact path, size, identity, purpose, reason and release condition. Unreviewed or uncertain items, changed holds, unresolved cleanup, incomplete accounting and viewer errors prevent clean closure. Check the returned state in automation. Resolve the reason under the same assignment ID. Do not reset the ledger.

For a group, inspect the pending report, then put exact checkout-relative paths for **one** sequence into a UTF-8 text file, one per line, without globs. Use a private `.lst` file. Supply `--test` for a retention-only decision, including incomplete or private media without confirmed cleanup provenance. This never expands the automatic deletion allowlist.

~~~powershell
python -B Tools/RecordingLifecycle.py review --files-from Saved/sequence.lst --assignment MirrorStudy --test SlowApproachB --purpose "Check mirror cadence" --status comparison --reason "Matched control for rider review" --until "Rider accepts the replacement"
~~~

For verified retirement use the same list mechanism with the earlier verification procedure and a suitable closed classification. Omit `--test` so the tool derives the run from the proof. Private, partial, audio and otherwise unsupported inputs remain protected from automatic deletion. Review those separately. Preserve conclusions and reproducibility when replacing obsolete playback with static results. Never allow old references alone to turn temporary recordings into permanent storage.

~~~powershell
python -B Tools/RecordingLifecycle.py housekeeping
python -B Tools/RecordingLifecycle.py housekeeping --apply
python -B Tools/RecordingLifecycle.py inventory
~~~

Without an assignment snapshot, housekeeping audits all supported locations including older studies. Expect legacy media without ledger decisions and possible false positives from generated paths. Use DevelopmentStorage End for assignment closeout. The first command is a dry run. The second consumes eligible closed reviews and turns blocked retirements into holds. The inventory command exposes active reviews and the separate audit table in the private Saved/RecordingLifecycle/registry.sqlite file. Recovery totals are logical bytes. Interrupted operations have unknown recovery and require a fresh review if the file survived.

Housekeeping checks literal local media links in the preview and custom recording HTML pages. Pass --viewer with each additional review page. The command never loads scripts or contacts a server. When a closed review exists it also screens checkout text for the file name and test directory identifier. It avoids binary, generated build, linked, Git and IDE trees. A literal match can be conservative. A missing viewer target, changed source, dependent file, pin or failed check retains the candidate for investigation. A blocked review becomes uncertain on apply. Repair the dependency and verify again. Scripts, external references, encoded payloads and generated browser paths still need the explicit review above.

The cleanup audit records intent before each removal. Subsequent runs report interrupted operations once and never use the audit as a work queue. Do not replay or edit an audit to request removal. Run only one housekeeping operation at a time with producers stopped. Validate the safeguards using python -B Tools/test_recording_lifecycle.py in disposable fixtures.
