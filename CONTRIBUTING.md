# Contributing to Flint County

First, ride the unchanged manual MT-07. Then propose one change that Tyler can ride at the exact commit you tested. [Jump to Tyler's review steps](#review-an-exact-revision).

Read [World direction](Docs/WORLD_DIRECTION.md) before choosing work. For world changes, including tools and engineering that affect the world, complete the [design decision check](Docs/WORLD_DIRECTION.md#design-decision-check) in your brief **before planning or editing**. A short note is enough for maintenance.

Use one concrete decision each from the Design philosophy, Flint County World Bible and shared [Flint County roadmap](Docs/FLINT_COUNTY_ROADMAP.md). The first two are private. Never stage or share them. For each draft you lack, name it, cite the [corresponding shared guidance](Docs/WORLD_DIRECTION.md#three-references) and continue compatible work. Pass the same context and checks to every delegated agent.

Carry the decisions and results into your local handoff or PR. Keep new ideas as [proposed follow-ups](Docs/WORLD_DIRECTION.md#keeping-priorities-stable). Only Tyler can approve roadmap changes or advance a phase.

**[Prior work and reuse](Docs/ARCHITECTURE.md#prior-work-and-reuse)** belongs in every brief before design, then in the local handoff or PR. Identify the target revision and ride, cite the nearest implementation and test or name the search scope, and state reuse, gaps and reasons for replacement. Share this with delegates. At handoff update only index entries whose behavior, evidence or decision changed. Keep the rationale, rejected alternatives and conditions for revisiting them in the linked feature docs.

On interruption keep the same [assignment ID](Docs/DEVELOPMENT_WORKFLOW.md#test-storage). Record the working revision, changes, last verified result, unverified work and next step in the existing brief. Keep private paths and drafts local and follow [recording retention](Docs/RECORDING_LIFECYCLE.md).

## Agree on the work

- Tyler leads Ultimate Flint County, hardware, integration and releases. The second developer leads additional motorcycles and bike creation tools. Tyler decides what merges and ships.
- Use one issue or short written brief per change. Name the goal, files, pass condition and **one human responsible for reviewing every AI diff**. Give each agent [AGENTS.md](AGENTS.md), its own files or worktree and a local stopping point.
- Agree together before touching shared physics, pawn, controls, camera, audio, UI or save contracts. See [architecture](Docs/ARCHITECTURE.md) and the [physics model](Docs/PHYSICS_SPEC.md). Reserve each binary Unreal asset (`.uasset`, `.umap`) for one editor at a time, even across branches.
- Only one Unreal build, test or ride at a time per PC. Wait for other sessions to finish. Never stash, reset or clean another person's work.

## Get riding on Windows

A **fork** is your GitHub copy. A **clone** is its folder on your PC. With Git for Windows installed, fork [Tyler's project](https://github.com/tyler-dot-clark/MotorcycleSimulator) under your username. On your fork's `main` use **Sync fork → Update branch** if behind. Stop on conflicts or unexpected changes.

Open PowerShell in a short, writable parent folder without an existing `MotorcycleSimulator` directory. Keep the same window and run one block at a time. **Stop on any error or mismatch.**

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

Confirm `origin` (your fork) and `upstream` (Tyler's project) for both fetch and push. Follow the [UE 5.9 Windows setup and build](README.md#build-the-editor-target-on-windows-x64). Its last command launches `CountyRide.cmd`. Use the [start and shift controls](README.md#playtest) and take a short ride. Synthesized engine sound is expected on a clean clone. No personal files are needed.

## Propose a change

A **branch** keeps your work separate from `main`. Close Unreal. Start each change from current upstream in a clean checkout. Here is an example for a small [bike reference](Docs/MT07_REFERENCE.md) edit. Substitute the agreed branch name, files and commit message.

```powershell
git status --short
git fetch upstream main
if ($LASTEXITCODE -or (git status --porcelain)) { throw 'Check fetch and local work' }
$branch = 'codex/bike-reference'
git switch --no-track -c $branch upstream/main
```

Make the change and update its feature docs. Leave shared status, sprint and release records to Tyler. Review every changed file, including new ones. A fork is public. Keep recordings, profiles, credentials, generated files, logs, builds and unapproved assets out of every commit. If any slipped into history, stop before sharing and tell Tyler privately.

```powershell
git status --short
git diff
git add -- Docs/MT07_REFERENCE.md
git diff --cached
```

Check your Git author name and email before your first commit. Use your GitHub no-reply address for privacy. Once the staged diff is right, commit and review the entire branch.

```powershell
git commit -m "Clarify the MT-07 reference notes"
if ($LASTEXITCODE) { throw 'Check the commit' }
$tested = git rev-parse HEAD
$tested
git log -p upstream/main..HEAD
```

### Test the commit

For docs alone, check links and commands and skip Unreal. For code, close Unreal first. Smoke builds the Editor target and checks input with `-Build`. Also run [cases relevant to your change](Docs/REGRESSION.md#selection).

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\VerifyRegression.ps1 -Tier Smoke -Build
if ($LASTEXITCODE) { throw 'Inspect the regression report' } else { .\CountyRide.cmd }
```

Check [the report](Docs/REGRESSION.md#reading-the-result), ride the change and close the game. After any edits, commit, review the outgoing history and retest.

### Send a draft for review

**Push** (upload) only the tested branch to your fork. The guard checks both destinations and the tested commit.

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

A **pull request (PR)** asks Tyler to review your branch. On GitHub choose **Compare & pull request**, set base to `tyler-dot-clark/MotorcycleSimulator:main` and compare to your fork's named branch. Check **Files changed**, choose **Create draft pull request** and fill in the [template](.github/pull_request_template.md). Include the full tested commit ID (SHA), results and gaps. Update these after each revision. Ask Tyler for review when ready.

## Review an exact revision

**Tyler only.** Copy the PR number and full latest commit SHA from GitHub's **Commits** tab. Require the contributor's tested SHA to match. Use a new PowerShell window and fresh review clone. Leave Fire Tower, local shortcuts and personal data in place. Never copy Saved or credentials into the review.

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

Before checking out or executing anything from the PR, inspect all changes, especially build and target rules, plugins, project settings, launchers, scripts and binary asset origins. Stop if unsure. A clone separates files but still runs code with your account's permissions.

```powershell
git switch --detach $expected
if ($LASTEXITCODE -or (git rev-parse HEAD) -ne $expected -or (git status --porcelain)) {
    throw 'Unexpected review checkout'
}
$env:UE59_ROOT = 'C:\Program Files\Epic Games\UE_5.9'
```

Adjust the engine path. Wait until the PC is free, then run the [build, smoke test and ride block](#test-the-commit) in the review folder. Check the report SHA and results, ride the unchanged MT-07 controls and repeat the contributor's exact steps. Record findings against that SHA.

For world changes, check the three decisions against the tested revision, including any substitutions, exclusions and untested conditions. Preserve the accepted ride while Tyler resolves any specific conflict.

Immediately before merging, check again in that same review window.

```powershell
$live = git ls-remote --exit-code origin $ref
if ($LASTEXITCODE -or ($live -split '\s+')[0] -ne $expected -or
    (git rev-parse HEAD) -ne $expected -or (git status --porcelain)) {
    throw 'Stop. Verify the latest PR and repeat review and testing.'
}
```

If anything changed or the head is unavailable, do not merge. Get fresh evidence and repeat in a new clone. Confirm GitHub still shows the reviewed SHA before Tyler chooses to merge. Release approval is separate.
