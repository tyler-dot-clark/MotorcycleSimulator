# Sprint 23 · Keep the ride alive

### E06 · After Dark overnight follow-up

The director approved the [overnight update](AFTER_DARK.md) with a correction to both Valley Store parking lamps. Check the lenses and parking stripes from both sides of the forecourt at night, then verify daytime shutoff. See [project status](PROJECT_STATUS.md).

### E06 · After Dark, approved for publication

The director approved the [atmosphere preview](AFTER_DARK.md) for publication. Keep recordings and listening captures private. E08 optical calibration and dawn frame times remain open.

### Crash weight and impact sound · listening follow-up

The director playtested the [impact audio](IMPACT_AUDITION.md) rebound correction and approved publishing the code. The recordings, profiles and comparison media stay local. The separate audition launcher remains available.

### R03b · approved for public source release

The director approved `v0.4-crash-physics` after riding the standalone. Preserve the 120 Hz contact handoff, progressive water entry, propulsion isolation, delayed turnover shutdown, independent manual kill and deliberate restart. See the [evidence and five-minute test](CRASH_R03B.md).

### Rider Experience 2.0 · approved for public source release

The director approved the [posture, wind, touchdown and optional edge pass](RIDER_EXPERIENCE_2.md) after riding the standalone. Full passed 25/25 on the local implementation recorded in ef0256a. The [development log](DEVELOPMENT_LOG.md) covers the comparisons with 697a2e6. Continue tracking long-session comfort separately.

### The rider experience · approved for public source release

Compare the [new helmet response and two-motor feedback](RIDER_MOTION.md) with the fullscreen baseline on identical simulation inputs. Require quiet idle, precise low speed, a distinct loaded response at 30 mph, progressive high-speed cues, camera continuity through pause, clean recovery and matching bike traces. See the [comparison results](RIDER_EXPERIENCE_REVIEW.md) for the films, Full regression and personal Windows launch. Keep the [crash investigation](CRASH_PHYSICS_REVIEW.md) separate from behavior changes. The director owns comfort, physical feedback and creative approval.

### Flint River Motor Works · approved for public source release

Integrate the [former marine service yard](MOTOR_WORKS.md) with the current County. Require connected pavement, five validated reference positions for automation, the standard County pause menu, two helmet approaches, an open-bay U-turn, seven distinct travel targets, refreshed aerial imagery, recovery and exit checks, Full regression, a comparable frame pacing run and Windows playtest. Keep hardware commissioning separate.

### Controller and cockpit review

The director approved [player polish](PLAYER_POLISH.md) for public source release as `v0.4-county-player-polish`. Pause now exposes all 49 active motorcycle settings and 19 graphics settings through the same definitions as F2 and F5. See the [verification log](DEVELOPMENT_LOG.md) for input, travel, cockpit, menu and audio checks. Physical controller verification remains open.

### Previous sound work

The director authorized the environment mixer and pavement sound source for public release under `v0.4-environment-mix`. Private media and personal settings stay local. Check softer wind, tire scrub and grass against the recorded engine. Require nine saved levels in 5% steps from 0% to 200%, reset confined to this mix, a 30% music default that respects saved values, and live paused previews with score fades and a frozen simulation clock. Cover keyboard, controller and mouse. Verify the Editor and Windows package with audible captures and leave the personal ride at the title for listening.

[Flint County audio](FLINT_AUDIO.md) follows the approved V2 and HUD revision. Require dry engine recovery, a continuous private score across menus, world silence without extra ride steps, feedback tied to accepted gestures, distinct water and roadside ambience, independent saved levels and usable fallback without private files. [Verification](TEST_PLAN.md) includes a non-muted standalone comparison. The director authorized public source publication under `v0.4-flint-county-audio`. Recordings, music and listening files stay private.

[Project status](PROJECT_STATUS.md) assigns this sprint. [Prior work](SPRINT_HISTORY.md) and local recovery branch `codex/pre-sprint23` preserve b835631.

## Acceptance

1. Ride from Winchester Pike onto grass for more than three seconds and deliberately return. Preserve existing paved response. Sample each tire independently and rejoin other roads only by physical contact. Apply across Flint County.
2. Carry motion through low-sides, tips, impacts, banks and jumps with oriented fixed-step contact. Distinguish scrapes, hard strikes, airborne landings, sleeping and stranded states. No stop on a route boundary or elapsed fall timer.
3. Keep view controls, lighting, kill, neutral gating, map, pause and approved recovery working. Reject off-road, airborne or crash credit. Show recovery only when needed.
4. Compare deterministic runs at 30/60/120, capture actual gameplay, exercise menus and six recovery cases, cross all bridges, run Full on final source and check 1080p High pacing. Verify packaged Windows gameplay, launchers and private audio. Keep the Windows package and personal files local.

**Verification** — Windows Development 20261219-170241-567 passed the distribution audit and County replay. Full passed 25/25 on local sound checkpoint 5b0507d. [Listening evidence](DEVELOPMENT_LOG.md) covers the recorded MT-07, stereo score, river, UI, muted output and fallback. Physical controller and rider listening acceptance remain open. The preceding HUD and camera checks are recorded in the same log.

**Standalone follow-up** — Keep personal V2 recordings external to distribution. Require live mixer activity in a packaged ride, persistence of the selected bank after setup, a separate settings reload and a visual comparison of normal and F3 views. The public code must run without recordings.

## Two rides to try

1. **Grass and return.** Travel to Valley Store. Join Winchester Pike east toward East Fork and the red truss bridge. About 0.13 mi past the trading post, while the road is still straight, take the left grass verge by the utility poles. In the simulator try about 18–20 mph, a shallow angle and small corrections. Stay roughly one lane beyond the white line for three seconds and ease right. Repeat with sustained hard left steer on the grass to compare the low-side. The automated run starts 270 m from the junction, heading 9° left of east.
2. **Bridge and recovery.** Continue east on that same road to the red truss over Flint River, about 0.7 mi from the store. The test uses the right rail roughly 22 m onto the deck at 31 mph. Compare a shallow brush with a sharper impact in the sim. Look around with the right stick or arrow keys and cycle views. Press **Y** or **R** during a slide or after rest. Release the controls and start the engine again. A crash leaves it off.
