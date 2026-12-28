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

~~~powershell
python -B Tools/RecordingLifecycle.py housekeeping
python -B Tools/RecordingLifecycle.py housekeeping --apply
python -B Tools/RecordingLifecycle.py inventory
~~~

The first command is a dry run. The second consumes only eligible closed reviews. At start and finish inspect warnings, unreviewed custom media and protected decisions. Resolve open classifications before handoff. The inventory exposes active reviews and the separate audit table in the local Saved/RecordingLifecycle/registry.sqlite file. Keep this data private. Recovery totals are logical bytes. Interrupted operations have unknown recovery and require a fresh review if the file survived.

Housekeeping checks literal local media links in the preview and custom recording HTML pages. Pass --viewer with each additional review page. The command never loads scripts or contacts a server. When a closed review exists it also screens checkout text for the file name and test directory identifier. It avoids binary, generated build, linked, Git and IDE trees. A literal match can be conservative. A missing viewer target, changed source, dependent file, pin or failed check retains the candidate for investigation. A blocked review becomes uncertain on apply. Repair the dependency and verify again. Scripts, external references, encoded payloads and generated browser paths still need the explicit review above.

The cleanup audit records intent before each removal. Subsequent runs report interrupted operations once and never use the audit as a work queue. Do not replay or edit an audit to request removal. Run only one housekeeping operation at a time with producers stopped. Validate the safeguards using python -B Tools/test_recording_lifecycle.py in disposable fixtures.
