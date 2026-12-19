# MotorcycleSimulator · project status

**Current sprint** — Sprint 22.1 · Overnight reliability and atlas quality. This page assigns the sprint number. [Scope and acceptance](CURRENT_SPRINT.md) · [Evidence](DEVELOPMENT_LOG.md) · [Open issues](KNOWN_ISSUES.md)

**Baseline** — Recovery branch `codex/pre-sprint22-1` holds the last Sprint 22 build at 755a526. The Sprint 22.1 publication scope includes the revised atlas artwork and excludes private recordings, profiles, test captures and local builds.

**Playable** — v0.4 preview, manual 2019 US MT-07 on Flint County. Double-click **Flint County.lnk** after [local setup](WINDOWS_DEMO.md). At the title press A, release ride controls, hold Back then tap X. Pull LB, tap B for first, add gentle RT and release LB. [All controls](../README.md#xbox-free-ride).

**Verification** — Full passed 25/25 on 5993512. The 31-minute soak verified 121 trips. Windows Development 20261219-032218-663 passed both atlas and travel resolutions, controller replay, beam checks, recorded audio load and title startup. [Measurements and remaining checks](DEVELOPMENT_LOG.md). The project-root launchers are ready.

**Hardware** — The director has used a wired aftermarket Xbox 360 pad. This sprint needs a [physical playtest](WINDOWS_DEMO.md#controller-playtest) of the revised mappings, vibration, focus and unplug behavior. BU0836X commissioning is pending. Never rely on a fresh poll alone to detect a stuck sensor.

**Risks and next objective** — Bound hitches without granting skipped time, check cold frame pacing on the demo PC and commission [H01](HARDWARE_COMMISSIONING.md) when the board is available. No further sprint has been authorized. The motorcycle model is provisional and lacks independent physical validation.

**Long term** — Build an immersive first-person simulator with measured rider controls, credible mechanics, structured exercises, performance feedback and road scenarios. It cannot replace real-world motorcycle training.
