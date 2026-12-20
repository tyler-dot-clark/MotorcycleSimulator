# MotorcycleSimulator · project status

**Current sprint** — Sprint 23 · Keep the ride alive. This page assigns the sprint number. [Scope and acceptance](CURRENT_SPRINT.md) · [Evidence](DEVELOPMENT_LOG.md) · [Open issues](KNOWN_ISSUES.md)

**Baseline** — Local recovery branch `codex/pre-sprint23` holds the completed Sprint 22.1 at b835631. The director authorized the Sprint 23 source milestone `v0.4-live-crashes` for public release.

**Playable** — v0.4 preview, manual 2019 US MT-07 on Flint County. Double-click **Flint County.lnk** after [local setup](WINDOWS_DEMO.md). Personal setup remembers the selected Audio V2 bank outside the package. Use Pause → Audio for [the County mix](FLINT_AUDIO.md). Press F3 for left-side instruments and telemetry. At the title press A, release ride controls, hold Back then tap X. Pull LB, tap B for first, add gentle RT and release LB. [All controls](../README.md#xbox-free-ride).

**Verification** — The local environment mixer at a97fb68 passed Full 25/25. Windows Development 20261219-182620-027 passed archive and County replay checks, both mixer layouts, restart, atlas and travel. [Listening evidence](DEVELOPMENT_LOG.md) covers V2 playback, nine paused previews, score and world transitions, maximum levels and fallback. The subsequent local pavement scrape fix in 20261219-185848-559 passed targeted audio, crash and recorded-engine checks. Physical controller and rider listening acceptance remain open. No publication of this revision.

**Hardware** — The director has used a wired aftermarket Xbox 360 pad. This sprint needs a [physical playtest](WINDOWS_DEMO.md#controller-playtest) of recovery, orbit, vibration, focus and unplug behavior. BU0836X commissioning is pending. Never rely on a fresh poll alone to detect a stuck sensor.

**Risks and next objective** — Bound hitches without granting skipped time, check cold frame pacing on the demo PC and commission [H01](HARDWARE_COMMISSIONING.md) when the board is available. Compare controller feel and recovery on grass, along barriers and on steep banks. The motorcycle model is provisional and lacks independent physical validation.

**Long term** — Build an immersive first-person simulator with measured rider controls, credible mechanics, structured exercises, performance feedback and road scenarios. It cannot replace real-world motorcycle training.
