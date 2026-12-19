# MotorcycleSimulator · project status

**Current sprint** — Sprint 20 · Engineering consolidation and reliability. This page assigns the sprint number. [Scope and acceptance](CURRENT_SPRINT.md) · [Evidence](DEVELOPMENT_LOG.md) · [Open issues](KNOWN_ISSUES.md)

**Last completed** — Sprint 19 · Gravity, pitch and traction, including the subsequent dry traction update at b3e0c15. Recovery branch `codex/pre-sprint20` is local.

**Playable** — v0.3 development build, manual 2019 US MT-07 on Flint County. From a built UE 5.9 Win64 checkout run `.\CountyRide.cmd`. Release controls and tap **I** in neutral, hold **C**, tap **Q** for first, hold **T** and release **C**. **K** kills the engine and **R** recovers. See the [controls](../README.md) and [standalone demo](WINDOWS_DEMO.md).

**Verification** — The shared fixed clock, digital controls, engine stop latch and practice scoring changes are implemented and compiled. [Core and Timing](REGRESSION.md) passed on 54fa705 with documentation changes. All 1,100 samples matched across five render rates and uneven delivery. Full regression and standalone visual acceptance are pending. [Engineering review](ENGINEERING_REVIEW.md) separates controlled replay from live input sampling.

**Hardware** — BU0836X, knob and switches ordered. No controller enumerated in the last synthetic test. Physical response, simultaneous operation, reconnect safety and latency remain unverified. Never rely on a fresh poll alone to detect a stuck sensor.

**Risks and next objective** — Bound hitches without granting skipped time, check cold frame pacing on the demo PC and commission [H01](HARDWARE_COMMISSIONING.md) when the board is available. No further sprint has been authorized. The motorcycle model is provisional and lacks independent physical validation.

**Long term** — Build an immersive first-person simulator with measured rider controls, credible mechanics, structured exercises, performance feedback and road scenarios. It cannot replace real-world motorcycle training.
