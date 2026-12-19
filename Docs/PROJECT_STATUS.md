# MotorcycleSimulator · project status

**Current sprint** — Sprint 21 · The riding experience. This page assigns the sprint number. [Scope and acceptance](CURRENT_SPRINT.md) · [Evidence](DEVELOPMENT_LOG.md) · [Open issues](KNOWN_ISSUES.md)

**Baseline** — Engineering consolidation at 7bd32a3 and local audio and shortcuts at 9cc83cc. The recovery branch is `codex/pre-sprint21`.

**Playable** — v0.4 preview, manual 2019 US MT-07 on Flint County. Double-click **Flint County.lnk** after [local setup](WINDOWS_DEMO.md). At the title press A, release ride controls, hold Back then tap X. Pull LB, tap B for first, add gentle RT and release LB. [All controls](../README.md#xbox-free-ride).

**Verification** — Full passed 23/23 at c08fd74. Rebuilt and reran Input and Experience at d38496c. Final Editor and Game builds at 812a211 passed compilation. Standalone ride, 1080p player flow, restart and private sound checks passed. [Measurements and limitations](DEVELOPMENT_LOG.md).

**Hardware** — The director has used a wired aftermarket Xbox 360 pad. This sprint needs a [physical playtest](WINDOWS_DEMO.md#controller-playtest) of the revised mappings, vibration, focus and unplug behavior. BU0836X commissioning is pending. Never rely on a fresh poll alone to detect a stuck sensor.

**Risks and next objective** — Bound hitches without granting skipped time, check cold frame pacing on the demo PC and commission [H01](HARDWARE_COMMISSIONING.md) when the board is available. No further sprint has been authorized. The motorcycle model is provisional and lacks independent physical validation.

**Long term** — Build an immersive first-person simulator with measured rider controls, credible mechanics, structured exercises, performance feedback and road scenarios. It cannot replace real-world motorcycle training.
