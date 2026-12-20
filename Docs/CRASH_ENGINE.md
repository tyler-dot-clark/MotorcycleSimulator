# Sprint 23 · R03b crash ignition

## What happens in a crash

The committed crash latches a drive disconnect. The rider loses throttle, starter and shift authority immediately. The crank can still run. An upright bike can coast back to idle, a bike left on its side cuts ignition after a delay, and a deeply immersed intake causes progressive missed combustion followed by shutdown. Manual kill retains priority. A glancing strike, recoverable jump or controlled wheelie does not arm the crash-only sensor.

Recovering or travelling after a committed crash always parks the motorcycle in neutral with the engine off, even if the rider acts before shutdown. Release the controls and deliberately start it. The ordinary practice retry for an unrelated stall is unchanged.

## Model and boundaries

These are provisional simulation choices. They do not establish Yamaha calibration, mechanical failure thresholds, safe operating limits or real motorcycle behavior.

* `FManualDrive::CommitCrash` disconnects the clutch, clears powered torque and cancels the starter. It preserves an already running crank and the independent wheel states. Repeated calls do not reset the timer.
* `FManualDrive::StepCrash` runs on the same 120 Hz clock as the active rigid body, including rest and settled water. Each interval has one shaft owner. A final rolling interval already solved by the coupled model must not advance the crank a second time. Menus pause the simulation.
* The crank uses the existing inertia, closed-throttle drag and irregular idle governor. A disengaged drive path has no rear torque or wheel backdrive. When a shaft was coupled at commitment a small dissipative load proportional to positive shaft slip remains, limited to 1.5 N·m at 130 rad/s. This approximates residual transmission loss. The disconnected energy field represents the crank alone. Independent wheel and chassis terms must be accounted separately.
* `FCrashEngine::Sample` observes the solved chassis up vector against world up, including pitch and inversion. A 40 ms first-order filter on that dot product drives a 67.5° trip and 61° release threshold. The filtered latch needs 0.5 seconds of continuous assertion to stop ignition. The first committed sample initializes the filter without importing any pre-crash dwell.
* Intake depth comes from the rigid body's transformed intake point. A depth below 2 cm contributes no new dose. The dose rate rises smoothly from 35% at 2 cm to 100% at 14 cm. The threshold is 0.24 seconds of equivalent full immersion. Clearing water drains 1.5 equivalent seconds per second. Increasing dose produces deterministic weak strokes, less idle torque, and up to 13 N·m of added pumping resistance. This simplified mechanism does not model hydrolock.
* The first automatic cause wins. Ignition switches once to the existing killed voice. The physical crank continues winding down with an estimated extra 18 N·m compression loss. The existing manual kill immediately zeros the shaft. Neither a second trigger nor a reconnect restores the running phase. Explicit recovery resets the observer.
* The mixer samples the same weak-stroke fraction as an eight-bit value in the existing atomic engine snapshot. A smoothed reduction of up to 76% affects only the motor during intake distress. It releases into the ordinary recorded shutdown tail. The procedural fallback remains available. A reset clears the effect with the rest of the source. No new media, profile keys or menu controls are required.

**Mechanical damage shutdown remains disabled.** R03b collision impulses can distinguish location and severity, but there is no failure envelope relating those values to a damaged ignition or fuel system. Revisit under R03 when part-specific thresholds have independent support. A future isolated fixture must discriminate direct case contact from tire, bar and glancing contact at identical travel speed and preserve manual kill priority.

## Verification

Run `Tools/VerifyRider.ps1 -Crash` on a Development build. `CrashEngineChecks.h` checks activation, dwell, hysteresis, inverted and interrupted poses, residual load, starter cancellation, manual priority, brief and sustained water exposure, recovery before cutoff and deliberate restart. Its direct voice check renders paired streams from identical crank samples, requires reduced energy during distress, a nonzero shutdown tail and silence after it, and checks that the menu snapshot preserves both reset generation and intake loss. The numerical voice fixture works without a device. The separate sound-enabled County replay and listening evidence are necessary for the integrated audio judgment. See [the development log](DEVELOPMENT_LOG.md) for run results and limitations.
