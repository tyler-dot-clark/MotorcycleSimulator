# Architecture

## Observed baseline

`MotorcycleSimulator.uproject` declares one runtime module at the Default phase and enables ModelingToolsEditorMode for Editor targets only. The Game and Editor target rules use build settings V8 and Unreal5_9 include order. The module registers FDefaultGameModuleImpl and lists Core, CoreUObject, Engine, InputCore and EnhancedInput. DefaultInput.ini selects Enhanced Input classes. There are no project input assets, pawn classes, project maps or motorcycle systems.

## Proposed first implementation

Stay in the existing runtime module. Introduce types only when their behavior is needed. Keep the first vertical slice small enough to inspect in a single play session.

```text
keyboard / gamepad -> Enhanced Input -> device mapping -> rider commands
future physical controls -> calibration and mapping ----^
                                                        |
                                      C++ simulation and assistance
                                                        |
                                       Chaos contacts and rigid body
                                                        |
                                post-step state and timestamped events
                                  /             |                 \
                           helmet camera    HUD and traces    exercise scoring
```

| Owner | Responsibility and boundary |
| --- | --- |
| Game mode and lot | Choose the pawn and spawn transform. Own exercise start, reset and one active possession. Place gates, obstacles and stop box in the level. |
| Player controller / adapter | Apply the active mapping, inversion, calibration, dead zones and digital ramps. Publish plain input values. Handle loss of focus, disconnect and reactivation. |
| Motorcycle pawn | Own the collision body, visual mesh, camera attachment and one simulation component. Keep meshes and rider head motion independent of collision state. |
| C++ simulation component | Consume one command snapshot per step, clamp values and compute drive, brake and assistance requests from configurable parameters. Submit forces through one physics path. |
| Chaos | Own contact resolution, collision response, rigid-body pose and velocities. Read the completed state for telemetry. Avoid simultaneous transform integration in gameplay code. |
| Presentation and exercise logic | Use read-only snapshots. Update the camera, display and scoring outside the physics step. Keep Blueprint assets limited to layout, tuning and presentation. |

### Rider commands

| Field | Convention |
| --- | --- |
| Throttle, front brake, rear brake | Independent values from 0 released to 1 fully requested. Preserve simultaneous brake input. |
| Steer | -1 left, 0 centered, +1 right. Represents rider intent in assisted mode. |
| Look | Separate yaw and pitch intent. No steering effect. |
| Reset | Rising edge handled once by the session owner. |
| Later | Clutch lever pull from 0 released to 1 fully pulled. Shift up, shift down and starter are separate edges. |

Map devices before the simulation boundary. The solver must never poll a key, gamepad ID or hardware driver. On input loss clear continuous commands and pending edges, require a neutral sample before restoring drive and show the device state. Future pedals, bars and levers reuse the contract with calibrated ranges. Do not require a hardware SDK to build the keyboard path.

### Timing and reset

1. Capture a timestamped command snapshot on the game thread. Carry continuous values across physics steps and consume edges once. Use a supported thread-safe handoff if physics runs asynchronously.
2. Apply drive and stabilization in the physics step using elapsed simulation seconds. See [physics assumptions](PHYSICS_SPEC.md). Keep UObject access and UI updates out of asynchronous computation.
3. Publish completed speed, pose, roll, brake requests, assist status and contact events with step time. Interpolate presentation only. Measure before choosing a threading optimization.
4. On reset, suspend drive, clear buffered input and integrator state, restore the designated spawn pose, zero linear and angular velocity, reset exercise events and snap camera smoothing. Resume on neutral input. Reuse the possessed pawn.

Start with bounded editable properties and one tuning profile. Add a data asset once profiles need to be shared. Keep run-specific traces under `Saved/`. Preserve summarized evidence and settings in the [development log](DEVELOPMENT_LOG.md). Add scenario actors, traffic, crash reporting and physical adapters only against stable interfaces.
