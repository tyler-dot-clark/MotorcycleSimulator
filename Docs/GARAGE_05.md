# Garage 05

Private local title and Survey entry over Hemingway Town 03. Opt in with `-Garage05` in place of `-SkipTitle` on the existing Town 03 launch command. Do not change earlier launchers or import browser defaults. The existing rider profile, saved finish, audio loop and mixer remain the sources. Interface preferences use a separate County/Garage05.txt written only on deliberate changes.

## Native flow

The loading screen uses the matching approved photo and FC mask. Finish names stay on the title and in Motorcycle. Garage menus use the same backdrop for all list depths, Finish, confirmations and text entry. The model name appears on the title. Pause, Settings and Motorcycle use rounded paper panels, a shared row pitch, focus color and text scaling. Pointer hit areas use the same geometry as the visible controls. Long lists scroll after ten rows. The Unreal movie ends on actual load completion. The viewport cover remains while the pawn starts, the spawn pages settle and the first frames render. The moving strip indicates activity only. The native title uses AMotorcyclePawn::Dolly at 41 degrees. The title and centered pause menu use the existing ride controls, settings, save and confirmation paths. The advanced settings retain the simulator's controls and the engine's bundled typefaces. Recovery stays on its gameplay binding.

Settings and Motorcycle use one centered list. Keep values on their rows and reserve the footer for relevant state such as pending edits or muted channels. Button Layout and the wheel indicator guide have separate reference content. During reassignment, only the active button value switches to the capture prompt. Keep Survey shortcuts on the map.

Tap Back (View) or I to start the engine. Back resolves on release to distinguish the stop chord. Hold Back and tap B or press K to stop. Start in neutral or pull the clutch in gear. X remains available for the assigned riding action. Recover with the assigned recovery button (Y by default) or R. See Settings / Controls / Button Layout.

With desktop keyboard or gamepad input, leaving the window suspends the active ride. Discard pending button presses and stale axes, preserve clutch travel and resume on the first fresh sample. Do not clear pending stops, connection faults or hardware interlocks. USB rig loss, real disconnection and invalid input still require their own checks. Earlier launchers retain the former controls.

Open Survey from Pause / Map or with M. The paper folds are independent of the world projection and stop above the prompt bar. Contours are at 50 ft intervals. Bridge and highway symbols reserve space before labeling nearby roads. Return with Escape or B. Survey returns to the same pause row if opened from pause. Pan with left stick, arrows, WASD or pointer drag. Zoom with triggers, wheel or minus and plus. Home or Y centers on the bike. L or LB toggles the legend. F or X opens the index. Browse with left stick or up and down, change groups with D-pad or left and right. Type a name or use X on the controller for the letter grid. A enters a letter and Done returns to results. Select a result with Enter or A. Road names fit all matching sections. Results are camera targets. The Town 03 network rejects legacy destination travel. Its existing Return to start and recovery actions are unchanged.

## Replaceable private data

Use the checked Town 03 binary from the Survey-Town03 GIS handoff. Store it in the runtime project's Saved/Garage05 with the verified Graphite.jpg, IceFluo.jpg and FC.png. Refresh the private launcher hashes when changing a data release. Source maps, owner art and audio stay outside version control. No browser runtime is used.

Survey.bin is little endian, magic 0x3505abcd followed by 32-bit record and index counts. Each record has a 32-bit kind, 32-bit point count, length-prefixed UTF-8 name and pairs of doubles in metres east and south. Each anchor has four such strings then one pair. The supplied encoder handles the sign change once and triangulates polygons with holes. Reuse FCountyProjection::ToMetres for the live rider. Do not apply old Access 01 site adjustments to a reconciled export. The export groups crossing bars with pavement and omits vegetation.

## Survey and running lights

Survey builds transient 1024 and 2048 pixel contour sheets on a worker from the actual Town 03 paths. Both cover 24,100 m using the existing origin. Roads, symbols, paper folds and text remain live. Contours transition to original vectors from 0.105 to 0.137 pixels per metre. The raw paths also draw if either sheet is unavailable.

Garage uses the guide material on 162 optical ribs in the hash-checked r09 steering insert. Both projector circuits, the covers, reflectors and beam projection remain independent. Check the triangle range again if upgrading the kit.

## Checks

Use only the guarded test runner with a scratch UserDir and its own copies of profile data for `-GarageCheck -unattended`. This exercises simulated InputKey events, both finishes, menu music initialization, procedural cue rendering and the native Survey. The camera samples near the school, shops, Valley Run and bridges set the map viewport only. Add `-GaragePolish` to the unattended check for matched Pause, Motorcycle, Finish and Drive & Brakes views, three title angles, and short comparison pans at two Survey scales. Physical input, perceived mix and sustained performance require separate evidence.
