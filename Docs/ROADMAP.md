# Roadmap

The first 50 hours target a repeatable parking lot loop. Afterward budget 5 to 10 hours per week. Estimates describe available effort. Advance when the exit evidence exists, carrying unfinished tests forward.

| Stage | Work | Exit evidence |
| --- | --- | --- |
| 0. Baseline | Assignment 001 inspection, local Git, documentation and compile | [Build record](DEVELOPMENT_LOG.md) with warnings and explicit gaps |
| 1. Assisted lot | [Sprint 01](SPRINT_01.md), helmet view, two input paths, drive, braking, turning and box feedback | [PL-01 through PL-09](PROJECT_SPEC.md) measured, with all open criteria resolved before acceptance |
| 2. Manual operation | Engine speed and torque, clutch friction zone, neutral, six gears, stall and restart | Repeatable traces for launch, disengagement, ratio transitions, stall and restart. Assisted mode remains usable. |
| 3. Chassis dynamics | Wheel contacts, suspension, traction, steering torque, countersteering, lean, balance assists and falls | Matched maneuver traces across frame rates and assist settings. Document physical reference gaps and regressions. |
| 4. Rider interfaces and exercises | Calibrated handlebars, throttle, levers and foot controls. Start, stop, slalom and avoidance drills. | Identical command ranges across devices, disconnection recovery and replayable scoring fixtures for success and failure |
| 5. Road environment | Free roam, traffic AI, intersections, occlusion, cut-ins and collision avoidance | Scripted seeds reproduce hazards. Log head checks, response timing, clearances, contacts and completion. |
| 6. Consequences and review | Crash and fall states, recovery, realistic consequences where supported, debrief and performance evaluation | Correlate collision and recovery events with the replay. Separate assisted outcomes and unsupported severity estimates. |

## Weekly rhythm after Sprint 01

Reserve one hour for reproducing the current issue and choosing a single measurable outcome, three hours for a narrow change and one hour for regression testing and the log. With up to five extra hours, spend three on implementation or calibration and two on profiling, device checks or reference comparisons. Close the week with a build result and one named next check.

Start the first week by resolving incomplete parking lot criteria. Once accepted, add a recorded throttle sweep and engine-speed display before introducing clutch coupling. Keep hardware procurement and asset purchases outside the critical path. Revisit the budget after four weekly logs using actual hours and rework.
