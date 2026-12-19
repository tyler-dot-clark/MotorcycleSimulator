# Engineering consolidation and reliability

The [project status](PROJECT_STATUS.md) owns the current sprint number and delivery state. The [sprint archive](SPRINT_HISTORY.md) preserves the previous plans. See the [engineering review](ENGINEERING_REVIEW.md) for the hypotheses and frozen acceptance criteria.

## Delivery gates

1. Preserve the last playable revision, active model, comparison modes and profile compatibility. Record baseline and follow-up measurements in the [development log](DEVELOPMENT_LOG.md).
2. Unify the 120 Hz clock, account for lost steps and compare full trace samples with the same timestamped commands across five constant rates and variable delivery.
3. Keep kill dominant across invalid samples and pauses, recover safely, preserve fresh brakes and test simulated controls. Evaluate existing gates and stops only on completed steps.
4. Build and run the regression tiers and inspect an independent Win64 Development package. Keep binary artifacts and local reports out of Git.
5. Document hardware commissioning and unverified claims. No new gameplay, environment, hardware purchases or automatic transition to the next sprint.

## Evidence

Use [regression instructions](REGRESSION.md), the [Windows demo](WINDOWS_DEMO.md) and the [commissioning checklist](HARDWARE_COMMISSIONING.md). The active milestone stays here until the director schedules new work.
