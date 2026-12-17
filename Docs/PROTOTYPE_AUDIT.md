# v0.1 prototype audit

**16 December 2026 · local revision 0f31990 · Win64 Development Editor**

The director has ridden the motorcycle and saved a tune. The assisted loop is usable as a reference for future development. Keep it accessible while building **v0.2 mechanical simulation**. The next useful question is whether throttle, inertia and load produce a repeatable engine response before the wheel is connected. Raising the assisted speed cap cannot answer that question.

## What survives the prototype

Source paths below are relative to [the runtime module](../Source/MotorcycleSimulator/). These decisions describe boundaries worth keeping. Implementations can change with evidence.

| System and evidence | Decision | Engineering consequence |
| --- | --- | --- |
| UE 5.9 targets, game mode, pawn possession, launcher and VerifyRide.ps1 | Retain | One module, one local bike and a repeatable standalone start are enough. Keep Editor and packaged verification separate. |
| RiderController.cpp and RiderCommands.h | Extend | Keep device mapping outside physics, independent brake levels, look and neutral recovery. Add input validity, timed edges and explicit clutch semantics before coupling. Frame-based ramps currently change the input seen by a fixed step. |
| MotorcyclePawn.cpp and AssistedRide.cpp | Split responsibilities incrementally | Keep the pawn as coordinator and the bounded 120 Hz loop as a starting point. Extract mechanical state into testable C++ before adding gearbox logic. Keep a single owner of motion. |
| Acceleration, speed cap, taper, coast and brakes in UAssistedRide::Advance | Replace for manual riding in v0.2 | Direct speed changes and brake priority cannot model wheel torque, engine braking, friction-zone slip or a stall. Preserve these settings for assisted profiles. |
| Direct heading, visual lean, upright swept box and center trace | Retain temporarily, replace for dynamics in v0.3 | Chaos detects obstructions. It does not solve the bike's mass, wheel contact, balance or steering. The immediate stop is a collision response placeholder. |
| Helmet, BikeVisuals.cpp, PracticeGameMode.cpp | Retain view controls and data flow, replace assets and pose approximations | Keep adjustable viewpoint, US units and visible controls. Wheel angle comes from travel and bars from steering intent. Eventually drive instruments, animation and audio from measured simulation state. |
| RideTuning.cpp, SRideTuning.cpp and TuningStore.cpp | Retain rider workflow, revise binding and schema | Preserve F2, F3, notes, named presets and last session. Direct writes to actor fields and a strict 21-key format need a compatibility boundary before mechanics parameters are exposed. |
| PracticeLot.cpp and AMotorcyclePawn::UpdateCourse | Retain the lot as a test fixture, replace fixed scoring | Paint and checks encode the same layout separately. Frame-end gate tests and a box result cannot support general exercises. Share layout data and score timed events when exercises expand. |
| RideVerification.cpp and TuningVerification.cpp | Retain and supplement | Keep end-to-end injected-input and isolated preset checks. Add fixed-step command traces and model tests. Existing course steering responds to position each frame, so successive runs need not receive identical inputs. |

There is no implemented engine, clutch, gearbox, tire model, rider mass simulation, calibrated motorcycle hardware, engine audio, general exercise evaluator, traffic system or injury model. The current assist behavior is intentional. No subsystem has independent physical validation.

## Acceptance evidence

The [test plan](TEST_PLAN.md) defines the protocols. The [development log](DEVELOPMENT_LOG.md) separates prior evidence from this audit. The rows below report coverage of the factory bike. A partial result leaves the requirement open.

| Criterion | Evidence available | Still required |
| --- | --- | --- |
| PL-01 | One lot and one possessed bike in each audit run. Earlier three-start rendered check covered center and yaw. | Repeat the full view matrix on the candidate build, including pitch and combined limits. |
| PL-02 | Injected keyboard controls, simultaneous brakes, explicit flush and look yaw exercised. | Measure real keyboard and gamepad travel, release, focus, held controls and reconnect. |
| PL-03/04 | Zero rest drift and roll. Straight peak 50.398 km/h and zero lateral offset. | One trial of each per rate. Complete the three-repeat protocol at the declared setup. |
| PL-05 | Three stops per low-speed combination per rate, correct channels, plus high-speed combined stops within limits. | Preserve as a passing assisted software check. Reassess with wheel torques. |
| PL-06 | Two hits and a deliberate miss through both turns per rate. Full lock 6.000 m and peak yaw 48°/s. | Capture separate arc ranges and contact histories for the full protocol. Upright lock prevents falls by construction. |
| PL-07 | Correct hit and miss, working displays and 20 resets per rate. | Measure score latency and alternate five rolling with five stationary resets. |
| PL-08/09 | Short interactive launch and automated routes exist. | Two consecutive manual passes per device, 10-minute mixed session and three warmed 1080p timing runs. |

**Decision.** Keep v0.1 marked playable with open criteria. Begin independent engine work while collecting remaining evidence. [Known issues](KNOWN_ISSUES.md) tracks risks and test gaps. The [next sprint](CURRENT_SPRINT.md) limits the first change to an uncoupled engine and its verification.
