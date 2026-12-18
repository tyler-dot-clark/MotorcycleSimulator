# Flint County · the roads beyond the Valley

**Proposal for Sprints 08–11.** The director completed the 5.71-mile Valley circuit and singled out the hill climb and mountain roads. Build outward from that experience. Keep [Valley.cmd](../Valley.cmd) as the demo and engineering comparison. No new road in this plan is playable yet.

## The ride we want

Leave the trading post, cross the red bridge and see a fire tower on a distant ridge. Just past the bridge, a county sign offers Copper Gap. Take the narrow climb or stay on the familiar sweep up Hickory Rise. Both reach the ridge. The direct climb folds back above the bridge, giving a brief view of the road you just rode. Lose the tower behind the trees, then find it again at the crest. From the saddle, a long descent leads to water, a second climb leads to the tower, and the familiar Valley road gives you a way back.

That is the test for each expansion. A rider can follow curiosity for twenty minutes and then find the store by signs and landmarks. A missed turn becomes a different ride. Keep the best series of bends uninterrupted. Put decisions on visible approaches, shelves and valley floors. Avoid making the rider stop every thirty seconds.

## Layout and road budget

**Design target** — about 24 unique paved miles, 14 route choices with three or four arms, four river crossings and 11 independent loops. Count each physical road once, irrespective of direction. These are planning allowances. Fit them to terrain, turn clearance and sightlines before committing geometry. The graph is the design reference. No real addresses, surveyed gradients or map tiles.

The existing aligned circuit is A Valley Store → B East Fork, beyond Flint Crossing → C Hickory Rise → D High Bluff → E Mill Descent → F Lower Bridge west → G Cotton Bottom → H Old County → A. Reserve A–H for future connections in the free ride. Keep the original 11 jump stations in the legacy profile. Two new letters in the same region need not be equally far apart.

| Stage | New links and target miles | What the rider finds |
| --- | --- | --- |
| 08 · Copper Gap | B–N 1.25, N–C 1.55 | A climbing fork and a shaded descent back to the original ascent. N is a saddle until the tower road opens. Two junctions, one new loop, about 8.5 miles total. |
| 09 · Fire Tower Ridge | N–J 2.10, C–J 1.80, J–D 1.50 | A high ridge traverse, a quieter back way up and a long downhill run. J is Fire Tower. Two approaches to the same skyline should feel different. About 13.9 miles total. |
| 10 · River bottom | B–K 0.80, K–E 0.80, K–L 0.85, L–A 0.60, L–G 0.65 | K Canoe Landing follows the river. Cross the narrow mill bridge to L Old Mill or stay on the bank. The water route bypasses the entire mountain. About 17.6 miles total. |
| 10 · Milltown | A–W 0.80, W–H 0.50, W–G 1.00 | W Milltown links a short commercial main street, a quiet residential lane, and an open farm road. About 19.9 miles total. |
| 11 · South reservoir | E–S 0.90, S–F 1.25, S–J 1.95 | S Lookout Dam connects a fourth crossing, a lakeside run and a southern mountain pass. About 24 miles total. |

**Network check.** The final proposal has 24 two-way links and 14 nodes. A connected graph gives 24 − 14 + 1 = 11 independent cycles. Every link should have a second way around. The count excludes driveways, pull-offs, parking aisles, separate directions and cosmetic roads. First expansion links B–N and N–C must sit outside the current loop. Keep the river connectors inside it, Milltown to the west, and the dam south of the existing crossing. Treat any crossing of two road surfaces as a junction unless there is physical grade separation.

## Give each road a reason to exist

- **Copper Gap.** Make the first quarter mile approachable, tighten into linked climbing bends, then open the canopy on the outside of a broad switchback. Put the hard braking before the corner, with clear road edges and room to recover. Leave a downhill sightline when riding in reverse. Keep the first pass near the Valley's tested grade range. Explore a 600–800 ft total high point above the river only after hill starts, descending stops and camera pitch pass. Test geometry in both directions on the manual bike before placing final rocks or trees.
- **Fire Tower Ridge.** The tower is visible across several districts and has an actual paved turnout at its base. A limestone cut, a sunlit gap and a wooded false summit break up the skyline. Use a different rhythm on each approach. One sustained flowing line, one technical climb and one open descent. Look down on the farm grid and identify both original bridges from the ridge.
- **The river.** Follow the water long enough to hear it at idle. Include a shaded fishing access, a mill race, a shorter bridge with a different silhouette and an old mill yard with space to turn. Make the original truss visible from below. Use guardrails and banks to explain where the pavement ends.
- **Milltown.** Give the trading post a usable forecourt. Make a right turn lead to somewhere plausible, such as a garage, diner, feed store or water tower. Use a short stretch of turn lanes, stop lines and crossroads. Ease out of town past mailboxes and pasture. Reuse buildings selectively and make the profile of the town recognizable from above.
- **Lookout Dam.** Show a flash of water through the trees on the descent. Open into a long lake view, narrow to the crest crossing and finish at a spillway turnout. Use the dam, bridge and tower as orientation cues even with H hiding the panels.

Give each district one discovery that is easy to miss and worth stopping for. Start with three usable places to park or turn around at the store, tower and landing. Avoid fake public roads. Close private drives with gates or a visible end. Leave at least one uninterrupted mile of bends between major choices. Preserve isolation on the ridge and put most intersections closer to town.

## Three rides through the same county

| Ride | Via | Approximate distance |
| --- | --- | --- |
| First climb | Store → East Fork → Copper Gap → Hickory Rise → East Fork → Store | 5.5 mi |
| Mountain morning | Store → East Fork → Copper Gap → Fire Tower → High Bluff → Mill Descent → Lower Bridge → Cotton Bottom → Old County → Store | 8.9 mi |
| Three bridges | Store → East Fork → Canoe Landing → Mill Descent → Lower Bridge → Cotton Bottom → Old Mill → Canoe Landing → East Fork → Store | 7.3 mi |

In free ride, road signs give destinations and mileage in both directions. The normal HUD shows the current road and nearest signed destinations. H keeps the existing clean view. A proposed M map opens while stopped, pauses the ride, shows visited roads and an optional route home, and reuses neutral rearming on close. Keep discovery local. No mandatory GPS line, forced direction, lap invalidation warning or collectible checklist. A later guided route can follow a named sequence over the same roads.

## Engineering sequence and release gates

### Sprint 08 · The first turn

**First playable goal.** From the trading post, ride over the truss, turn onto Copper Gap by steering, climb to the saddle, reconnect at Hickory Rise and return by the familiar road in either direction. Ship a separate free-ride entry point. Leave the comparison launchers, tuning and controls intact.

1. **Record the baseline.** Recheck the 5.71-mile route and its station transforms, previous full lap, shots and frame times. Use the legacy launcher for regression. Keep low-speed and hardware work independent.
2. **Extract roads from lap scoring.** Give each road a stable ID, two ends, sampled centerline and elevation, width, surface, shoulder and sign data. Represent junctions with approach boundaries and permitted movements. Retain the existing C++ movement owner and 120 Hz simulation. Use the original loop as the first graph fixture. Preserve profile, camera and reset behavior on the legacy course.
3. **Build the two joins in simple geometry.** Trim incoming ribbons and blend them into one continuous, graded intersection patch. Match position and slope at each seam. Generate the visible surface, collision probes and rideable boundary from the same geometry. Terminate stripes, rails, ditches and foliage before the mouth. Test one Y and one T, with the main road flowing through. Give the side road a visible stop line and destination sign.
4. **Let the rider choose.** Track the connected road, direction and distance, with explicit junction occupancy. Determine exits from actual wheel travel across an exit boundary. Use nearby surface triangles, vertical separation and continuity to resolve ambiguity. Avoid global nearest-centerline switching at stacked roads, hairpins or a stop between branches. Neither the graph nor the map applies steering. Let a rider stop, change their mind and turn around.
5. **Recover without guessing.** Keep a recent valid lane pose on the road and in the direction actually ridden. Inside a junction, R returns to the last safe approach outside the conflict area. After exit, recover on the chosen road. Home returns to the store. Preserve engine and control rearm rules. Keep N as a deliberate location jump separate from exploration credit.
6. **Finish one memorable ride.** Fit Copper Gap around the road the director likes. Add directional signs, limestone, a framed bridge view and a pull-off. Review both helmet directions before building the rest of the county.

**Gate.** Check all six non-U-turn movements per three-arm junction at 30, 60 and 120 Hz. Drive the actual pawn through both routes, both ways, with stop/start, clutch stall, braking on the descent, reset before/inside/after each join and a U-turn in a pull-off. No unexpected support loss, false off-road stop, road swap, automatic steering, conflicting collision or teleport. Verify surface joins within 1 cm and 1° of tangent mismatch, and test the tallest overlapping road pair with a separate grade-separated fixture. Require legible signs before the decision from both approaches. Record actual inputs, road transitions, grade, height, contact, frame time and recovery pose. Verify the original Valley lap, Flint Bend and parking lot. Seek a human check of whether both routes are worth riding again.

### Sprint 09 · More mountain, with a performance gate

Build the tower first as a distant silhouette. Align all roads against one shared terrain model so two close switchbacks can occupy different elevations without hillsides intruding on each other. Add a spatial index for road queries and profile the longest vista, forest and junction. Partition scenery and collision into bounded sections where measurements demand it. Load all plausible exits before the rider commits. Retain the active deck and recovery area until replacements are ready. Keep foliage and distant detail independent of support. Defer further mileage if frame pacing regresses.

**Gate.** Ride every ridge link both ways and every permitted turn, including the first four-arm junction. Check hill start, downhill recovery, stopped turnarounds, fast approach, wrong-way return and a 20-minute continuous ride. No missing deck, duplicate rail, branch pop-in or leak over three repeats. Record CPU, GPU, memory and frame percentiles. Run [PL-09](TEST_PLAN.md) at 1080p on the actual demo configuration. Require each of three warmed 120-second samples to average at least 60 FPS with p95 at most 20 ms before expanding density. The Sprint 07 short 1600 × 900 bridge sample had a 23.51 ms p95. It cannot establish this gate.

### Sprint 10 · Cross the river and explore town

Build the two bank routes, third crossing, linked town streets and usable lots. Test low-speed manual turns from a stop, stall and restart inside a junction, and every signed destination. Add the optional map only after road identity is stable. Settle on colors, local sign style, surface aging and vegetation for each district. Compare any free assets against the same camera positions and performance runs under E04.

**Gate.** Use signs alone to find the store from the tower, mill and landing. Complete the three-bridge ride in both directions. Check loop connectivity after closing any one link. Verify map pause, neutral rearm, visit persistence and landmark jumps independently. Repeat the rendering budget at the busiest crossroads.

### Sprint 11 · Complete the southern pass and rehearse

Add the reservoir, dam and long scenic route home. Check both faces of the dam, boat access, water boundaries, sightlines over crests, and the approach to the return crossing. Walk the graph to confirm 14 meaningful junctions, alternate paths and the actual measured mileage. Run a one-hour soak including repeated stops, reversals and recovery. Repeat PL-09 and original-map regressions.

**Director review.** Go out for twenty minutes with no destination, hide the HUD, then find the trading post without Home. Identify the turn you almost missed, the place you stopped just to look, and the road you immediately wanted to ride backwards. If all three answers are the same stretch, refine the others before adding mileage.

## What waits

Track this work under R01. Keep the broader v0.4 art work active alongside it. Traffic, hazards and crash consequences remain R02/R03 and depend on stable lane connections, events and reliable recovery. Save weather, gravel grip and a larger city for later. Focus the first release on the turn after the bridge and a climb worth repeating. H01 can proceed when the hardware arrives.
