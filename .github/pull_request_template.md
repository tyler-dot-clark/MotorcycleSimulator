## Change
- **Purpose and brief or issue**
- **[Prior work and reuse](../Docs/ARCHITECTURE.md#prior-work-and-reuse)** · Target ride, closest code and test or search scope, reuse, gaps and reason for any replacement
- **Shared files or contracts** · Who coordinated and reviewed the AI changes?
- **New assets** · Source and redistribution permission, or none

## World changes only
Carry over the pre-planning check from `Docs/WORLD_DIRECTION.md`. A brief note is fine for maintenance. Omit this section for unrelated work.

- **Scope** · Current phase, phase served, rider objective, dependencies and exclusions
- **Ride** · Design philosophy section, principle and concrete choice
- **Place** · World Bible section, constraint and concrete choice
- **Sequence** · `Docs/FLINT_COUNTY_ROADMAP.md` section and decision on what changes or stays fixed
- **Acceptance** · Pass conditions, evidence for each decision below and what success enables next

Name each unavailable private draft and the shared section used instead. Keep private material out of the PR. Flag conflicts for Tyler and list proposed follow-ups separately.

## Reproduce
- **Tested commit** · Full SHA and configuration
- **Exact launch steps** · Command, controls and what to try
- **Expected and observed behavior**
- **Visible changes** · Link a screenshot or short clip without private data or audio

## Evidence
Use “not run” where applicable.

- **[Editor evidence](../Docs/DEVELOPMENT_WORKFLOW.md#editor-evidence-at-handoff)** · Client, finding and decision or reason unavailable or offline, open runtime checks. Keep raw evidence private.
- **Build** · Target and result, including zero compile actions
- **Runtime and regression** · Scenarios, commands and results. Separate automated checks from human rides.
- **Physical validation** · Independent reference, conditions, tolerance and measurement
- **Gaps** · Untested areas, failures and limitations
