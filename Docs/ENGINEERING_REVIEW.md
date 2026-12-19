# Engineering review · Sprint 20

## Scope and pre-change decision record

Audited 7ffb2978 plus the dry traction, torso lag and spin update b3e0c155. Clean working tree at intake. Local recovery branch `codex/pre-sprint20`. Preserve the updated tire ellipse, the existing launcher family, profile keys and mechanical rates. UE 5.9 Win64 game and editor targets use one runtime module. Enhanced Input, DirectInput on Windows, Slate, procedural meshes and Unreal scene queries are the major boundaries.

| Severity | Finding and evidence on entry | Resolution and acceptance |
| --- | --- | --- |
| High | RiderCommands.cpp Clear, Accept and Consume can erase Kill. Compiled the original buffer in a local MSVC harness. A queued shift then kill followed by clear, invalid snapshot or 500 ms delay inhibited drive but delivered zero kills in all three. ManualDrive.cpp Recover already preserves a *delivered* kill. | Separate stop latch, priority over all drive edges, test interruption, brake availability, rearming and reset including blocked motion. |
| High | AssistedRide.cpp Advance removes all whole time and runs eight at most. Fraction already survives normal hitches. Early pavement exit can stop the loop sooner. EngineBench.h duplicates the clock. Pawn UpdateCourse gives an entire frame's stop credit even on dropped work. | Share bounded accounting, attribute initialization separately, cancel abandoned steps and assert the time identity to 1e-8 steps in deterministic tests. |
| High | MotorcyclePawn.cpp UpdateCourse and PracticeLot.cpp duplicate markers. Frame-end transverse coordinates can credit an outside crossing and reject an inside one. | Shared layout, interpolated gates in forward order, 60 completed stopped steps and no partial credit across interruption or movement discontinuity. |
| Medium | RiderController.cpp SampleCommands advances pressure, clutch, throttle and legacy steering per frame. A 500 ms frame advances throttle farther than eight steps. ManualDrive.cpp and RiderBalance.cpp already use fixed mechanical time. USB and gamepad front trigger already bypass keyboard brake ramps. | Sample once, validate and advance digital actuators per executed step. Preserve direct axes and use the same actuator in deterministic tests. |
| Medium | AssistedRide constructor derives nested capabilities from flags. The neutral shaft bench is guarded by WITH_DEV_AUTOMATION_TESTS. Verification code and dynamic asset paths require a real cook and Game launch. | Validate launch selections without deleting fallback modes, test the Development package separately and retain the comparison launchers. |
| Medium | Different verification scripts have separate success markers. No shared run manifest. DirectInput polling cannot prove physical travel or latency. | Tiered evidence with missing markers treated as failures. Commission real hardware separately. |

## Frozen playback acceptance

Compare every completed sample in the same binary at 30, 60, 90, 120 and 144 Hz and a variable cadence. Require exact equality for the same ordered 120 Hz input sequence, including numeric traces, event steps, landing and stall. There is no floating point reordering inside a step. An external key transition can first be observed up to one sampling interval later, so live road replays are separate behavior checks. Retain existing road thresholds. Do not use a visual match or a relabeled HUD to establish physics.

Pre-change isolated probe using the stock centered 30 mph second-gear case after one second settling, full throttle, rapid release, remove drive above 150 mm. Applied the former frame lever formula before each batch. Times describe sampled release, gaps are peak separations.

| Hz | Release ms | First fully released step | Gap mm |
| ---: | ---: | ---: | ---: |
| 30 | 100.000 | 9 | 163.109 |
| 60 | 83.333 | 9 | 164.542 |
| 90 | 88.889 | 10 | 163.902 |
| 120 | 83.333 | 10 | 163.775 |
| 144 | 83.333 | 10 | 163.461 |

Verification scripts at intake cover Ride, Engine, Manual, Flint, Valley and County. Baseline Development Editor was up to date (zero actions). County Performance 60 passed 12,864 direct steps, 120 turns, 24 roads, six parking turns and the 149.6 mm live lift with recontact. The live input case starts at different RPM and removes power at a different threshold. No independent instrumented validation of the motorcycle or connected controller.
