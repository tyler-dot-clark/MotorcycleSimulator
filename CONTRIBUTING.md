# Contributing to Flint County

Pick one change that another rider can reproduce. Ride the baseline, test your commit and include the full commit ID in your draft pull request.

[Agree on the work](#agree-on-the-work) · [Set up Windows](#get-riding-on-windows) · [Make a change](#propose-a-change) · [Test](#test-the-commit) · [Send for review](#send-a-draft-for-review) · [Review a PR](#review-an-exact-revision)

## Agree on the work

Tyler leads Ultimate Flint County, hardware, integration and releases. The second developer leads new motorcycles and bike creation tools. Tyler decides what merges, what ships and when the roadmap advances.

Start with [world direction](Docs/WORLD_DIRECTION.md). Use one issue or short brief per change.

| Include | What to record |
| --- | --- |
| Goal | Target ride and revision, current behavior, proposed change and a concrete pass condition |
| Scope | Files, asset ownership and one human responsible for reviewing every AI diff |
| [Prior work](Docs/ARCHITECTURE.md#prior-work-and-reuse) | Before design, cite the closest implementation and test or the search scope. Explain reuse, gaps and any replacement. |
| Evidence | Checks to run, rider steps and anything you cannot verify |

**World changes** include tools and engineering that affect the world. Before planning or editing, complete the [design decision check](Docs/WORLD_DIRECTION.md#design-decision-check). A short note is enough for maintenance. Record one concrete decision each from the Design philosophy, Flint County World Bible and [Flint County roadmap](Docs/FLINT_COUNTY_ROADMAP.md). Keep the first two private. If unavailable, name each missing draft, cite the [shared guidance](Docs/WORLD_DIRECTION.md#three-references) and continue compatible work. Keep new ideas as [proposed follow-ups](Docs/WORLD_DIRECTION.md#keeping-priorities-stable).

- Agree on shared physics, pawn, controls, camera, audio, UI and save contracts before editing. Check the [architecture](Docs/ARCHITECTURE.md) and [physics model](Docs/PHYSICS_SPEC.md).
- Reserve each `.uasset` or `.umap` for one editor across branches. Run one Unreal build, test or ride at a time per PC. Wait for other sessions. Never stash, reset or clean someone else's work.
- Give each agent [AGENTS.md](AGENTS.md), the same brief, decisions, reuse findings and checks, separate files or a worktree and a local stopping point.
- Follow [test storage](Docs/DEVELOPMENT_WORKFLOW.md#test-storage) and [recording retention](Docs/RECORDING_LIFECYCLE.md). On interruption keep the assignment ID and update the brief with the revision, changes, last verified result, remaining checks and next step.

## Get riding on Windows

Fork [MotorcycleSimulator](https://github.com/tyler-dot-clark/MotorcycleSimulator) to your own account. On your fork's `main` choose **Sync fork → Update branch** if behind. Stop on conflicts or unexpected changes.

Install Git for Windows. Open PowerShell in a short writable path without an existing `MotorcycleSimulator` directory. Use the same window for each contributor step. Stop on any error or mismatch.

```powershell
$me = Read-Host 'Your GitHub username'
$fork = "https://github.com/$me/MotorcycleSimulator.git"
$projectUrl = 'https://github.com/tyler-dot-clark/MotorcycleSimulator.git'
if ($fork -eq $projectUrl) { throw 'Use your own fork' }
git clone $fork
if ($LASTEXITCODE) { throw 'Clone failed' }
Set-Location MotorcycleSimulator -ErrorAction Stop
git remote add upstream $projectUrl
git remote -v
git fetch upstream main
if ($LASTEXITCODE -or (git rev-parse HEAD) -ne (git rev-parse upstream/main)) {
    throw 'Check fork sync before continuing'
}
```

Confirm that `origin` points to your fork and `upstream` to Tyler's project for both fetch and push. [Build the Editor and launch CountyRide.cmd](README.md#build-the-editor-target-on-windows-x64). Take a short [baseline ride](Docs/RIDE_GUIDE.md#xbox-free-ride), then close Unreal. Synthesized engine audio is expected.

**Working on Garage 05?** Follow the [private setup](Docs/GARAGE05_INTEGRATION.md) only if you have the private inputs. Use the dedicated launcher for that ride. If you can only test the public build, state that in your PR.

## Propose a change

Start from current upstream in a clean checkout. These examples update the [bike reference](Docs/MT07_REFERENCE.md). Substitute your branch, files and message.

```powershell
git status --short
git fetch upstream main
if ($LASTEXITCODE -or (git status --porcelain)) { throw 'Check fetch and local work' }
$branch = 'codex/bike-reference'
git switch --no-track -c $branch upstream/main
```

Update the affected feature docs with the rationale, alternatives and when to revisit them. Only update index entries where behavior, evidence or a decision changed. Leave shared status, sprint and release records to Tyler.

Review all files, including untracked ones. Keep profiles, recordings, credentials, private paths and drafts, generated files, logs, builds and unapproved assets out of Git. If any entered history, stop before sharing and tell Tyler privately.

```powershell
git status --short
git diff
git add -- Docs/MT07_REFERENCE.md
git diff --cached
```

Check your author name and email. Use your GitHub no-reply address for privacy. After reviewing the staged diff, commit and inspect the outgoing history.

```powershell
git commit -m "Clarify the MT-07 reference notes"
if ($LASTEXITCODE) { throw 'Check the commit' }
$tested = git rev-parse HEAD
$tested
git log -p upstream/main..HEAD
```

### Test the commit

| Change | Evidence to collect |
| --- | --- |
| Documentation only | Verify links and commands. Skip Unreal. |
| Code | Run Smoke with a build and [relevant regression cases](Docs/REGRESSION.md#selection). Repeat your baseline ride. |
| Private Garage 05 integration | In an authorized checkout, follow the [managed Menu and Road checks](Docs/GARAGE05_INTEGRATION.md) relevant to the change. Record any skipped checks. |

Close Unreal before testing code. Run this from the project root.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyRegression.ps1 -Tier Smoke -Build
if ($LASTEXITCODE) { throw 'Inspect the regression report' } else { .\CountyRide.cmd }
```

Inspect [the report](Docs/REGRESSION.md#reading-the-result), ride the change and close the game. If you make edits, commit again, review the outgoing history and retest.

### Send a draft for review

Verify both remote destinations and the tested commit before pushing only your branch to your fork.

```powershell
git remote -v
if (!$me -or !$tested -or $fork -eq $projectUrl -or (git rev-parse HEAD) -ne $tested -or
    (git remote get-url origin) -ne $fork -or
    (git remote get-url --push --all origin) -join ',' -ne $fork -or
    (git remote get-url upstream) -ne $projectUrl -or
    (git remote get-url --push --all upstream) -join ',' -ne $projectUrl -or
    (git branch --show-current) -ne $branch -or $branch -eq 'main' -or
    (git status --porcelain)) {
    throw 'Stop and check remotes, branch and tested commit'
} else {
    git push --no-follow-tags -u origin $branch
}
```

On GitHub, compare your branch against `tyler-dot-clark/MotorcycleSimulator:main`. Check **Files changed** and choose **Create draft pull request**. Use the [PR template](.github/pull_request_template.md).

Include the full tested SHA, rider steps, results, gaps, reuse findings and any world decisions in the PR or local handoff. Update the evidence after each revision. Ask Tyler to review when ready.

## Review an exact revision

**Tyler only** · Match the contributor's tested SHA to the latest full SHA on the PR's **Commits** tab. Open a fresh PowerShell window. Keep Fire Tower, personal files and shortcuts in place. Keep `Saved` and credentials out of the review clone.

<details>
<summary>1. Fetch the exact PR and inspect the diff</summary>

```powershell
$number = Read-Host 'PR number'
$expected = Read-Host 'Full tested PR head SHA'
if ($number -notmatch '^[1-9][0-9]*$' -or $expected -notmatch '^[0-9a-f]{40}$') { throw 'Check PR and SHA' }
$url = 'https://github.com/tyler-dot-clark/MotorcycleSimulator.git'
$review = Join-Path $HOME "MS-PR-$number-$($expected.Substring(0,8))"
if (Test-Path -LiteralPath $review) { throw 'Choose a fresh review folder' }
git clone --no-checkout --single-branch --branch main $url $review
if ($LASTEXITCODE) { throw 'Clone failed' }
Set-Location -LiteralPath $review -ErrorAction Stop
$ref = "refs/pull/$number/head"
git fetch --no-tags origin $ref
if ($LASTEXITCODE -or (git rev-parse FETCH_HEAD) -ne $expected) { throw 'PR changed or unavailable' }
git diff --stat "origin/main...$expected"
git diff "origin/main...$expected"
```

Inspect every change before checkout or execution, especially build and target rules, plugins, project settings, scripts, launchers and binary asset origins. Stop if unsure. A fresh clone still runs code with your account's permissions.

</details>

<details>
<summary>2. Check out and reproduce the contributor's results</summary>

```powershell
git switch --detach $expected
if ($LASTEXITCODE -or (git rev-parse HEAD) -ne $expected -or (git status --porcelain)) {
    throw 'Unexpected review checkout'
}
$env:UE59_ROOT = 'C:\Program Files\Epic Games\UE_5.9'
```

Adjust the engine path. When the PC is free, follow [the checks for this change](#test-the-commit) in the review clone. For code, verify the report SHA and results, ride with the baseline MT-07 controls and repeat the contributor's steps. Record findings against that SHA.

Check all three world decisions where applicable, including substitutions, exclusions and untested conditions. Preserve the accepted ride while Tyler resolves conflicts.

</details>

<details>
<summary>3. Recheck the PR head immediately before merging</summary>

Use the same review window.

```powershell
$live = git ls-remote --exit-code origin $ref
if ($LASTEXITCODE -or ($live -split '\s+')[0] -ne $expected -or
    (git rev-parse HEAD) -ne $expected -or (git status --porcelain)) {
    throw 'Stop. Verify the latest PR and repeat review and testing.'
}
```

If the head changed or is unavailable, stop and repeat the review with fresh evidence in a new clone. Confirm GitHub still shows the reviewed SHA before deciding to merge. Release approval is separate.

</details>
