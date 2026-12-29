# Flint County • World direction

**Project reference for contributors | December 2026**

## Three references

Start here for every world assignment under the [agent instructions](../AGENTS.md). Before planning or implementation, consult the latest approved sections of all three references. Use the table to make one concrete decision from each.

| Reference | Decision | If unavailable |
| --- | --- | --- |
| Design philosophy · `DESIGN_PHILOSOPHY.md` | What should the rider notice or choose on the way out and back? | Use [Rider experience](#rider-experience). |
| Flint County World Bible · `Docs/Flint-County-World-Bible.md` | Which local use, history or constraint determines what belongs here? | Use [County continuity](#county-continuity) and [Land and access](#land-and-access) as applicable. |
| [Flint County roadmap](FLINT_COUNTY_ROADMAP.md) | Which phase does this serve, why now and what must wait? | This shared file is required. Check the assigned revision before assuming a priority. |

The first two are private owner drafts. For **each** missing draft, name the unavailable file and the substitute section in the brief and handoff. Continue compatible work with that guidance. Never stage or publish the drafts, private reference images or unreleased discoveries. Keep them out of agent handoffs, public captures, menus and navigation data. Share the approved constraint with agents who lack access.

The roadmap is authoritative for world sequencing and priorities. Check [Where we are](FLINT_COUNTY_ROADMAP.md#where-we-are), the [owner decision and dependencies](FLINT_COUNTY_ROADMAP.md#owner-decision--december-24-2026) and the relevant phase. The active brief limits what is authorized. The [product roadmap](ROADMAP.md), [active sprint in project status](PROJECT_STATUS.md) and [release process](../AGENTS.md#github-milestones) retain their separate roles.

## Rider experience

A rider should want to go somewhere, practice because the route asks something of them, and recognize the way back. The landscape itself can be the reward. An ordinary trip to park by the water is a complete ride. Leave space for silence, mistakes, unhurried exploration and a second try. Keep the bike’s behavior consistent between the practice yard and the county. Use sound, light and vehicle response to make changes in speed and grip intelligible. Keep optional guidance out of the way. Simulation results do not establish real-world riding readiness.

## Land and access

Tyler rejected the uniform, inaccessible agricultural pattern on December 23. A patch of color on a preview carries no authority over property ownership, roads or hedges. Start from terrain, water, the previous use of the land, actual households and work. Draw holdings and access together, then divide them into working areas. A property can contain multiple uses. A farm may operate across several parcels. Many edges have no visible fence.

- Give each occupied home, active building, working yard and cultivated or grazed area a traceable route to a usable road for its intended user. Shared lanes, equipment tracks and deliberate gaps along a field edge are valid. A nearby line, a painted entrance or an unexplained crossing of the river earns no credit. Preserve intentionally roadless woodland.
- Keep agricultural access separate from public travel. Let ownership, gates and visible turnarounds make the distinction clear. Avoid turning every work trip into a map marker or every track into a shortcut.
- Large rectangular fields and orderly orchard rows can be appropriate. A repeating matrix with superficial jitter, one hedge per cell or evenly spaced houses throughout the valley needs redesign. Explain variation through history, topography, water, access and land management.
- Keep working openings clear. At the river allow woods, low channels, cultivated flats and occasional homes on favorable ground. Protect the route to the water at Canoe Landing. Let a field below a mountain end in turning space, younger growth and older woods. Check transitions from the saddle, from a ridge and on the navigation map.
- Keep permanent identities independent of array order, segment numbers, mesh indices and streaming cells. Preserve place anchors and authored exceptions. A moved driveway should not replant a distant tree belt.

## World-building techniques

Use these precedents where the terrain, local history and intended trip support them. The active brief defines the work. Check the target ride before borrowing dimensions or enabling an experimental feature.

### Use tree lines to frame open land

- **Tree lines.** From the saddle, find where you can see straight through empty ground to another road. Put a broken belt of trees along a plausible rear field boundary, drainage course or remnant woodlot beyond the equipment turning area. Vary depth, age and gaps with slope and existing canopy. Check the pattern from above, then ride both ways. Keep gates, junction views, the church steeple and selected long views across 155 open. See [Living County 01](LIVING_COUNTY_01.md) and [`windbreaks()`](../Tools/MapC/living_county.py).
- **Depth and upkeep.** Let a cut verge drop into a grassy ditch and rise toward the field. Carry a driveway over the drainage and leave room for water to pass. Change the height and density of grass, weeds, saplings and canopy as maintenance falls away. Keep glimpses between trunks. Carry ground color and texture beyond the last visible grass, and check the transition in motion. See [Living Landscape 02](LIVING_LANDSCAPE_02.md).

### Let road class and access shape the edges

| Situation | Treatment to carry forward |
| --- | --- |
| Through road | Read the GIS class, parent alignment, speed, lane count and shoulder surface together. On the [01.1 stretch of Highway 155](LIVING_COUNTY_011.md), four lanes and sealed shoulders continue across W04. Keep paint, crossfall and usable width continuous through segment and bridge joins. |
| County road | Use the approved center and edge markings. Carry dash spacing along the parent road across segment joins. Vary the transition from pavement through gravel and exposed soil to grass with wear and drainage. |
| Local lane or gravel | Keep quiet lanes unstriped where appropriate. A gravel shoulder alone does not create a rideable branch. A gravel road needs its own alignment, grade, entry and continuous tire support. |
| Public junction | Flare the approach for the actual turns. Round inside corners with arcs tangent to both edges and grade the verge to the turn so grass cannot jut into the rider’s path. At Workshop Drive, check the stop bar against the incoming lane and the view right from the stop. |
| Private drive or sealed entrance | Follow the existing edge through the opening. Keep private gravel off the through lane and its paint. Taper wheel wear. Where pavement continues into a lot, share the edge blend across the opening so a dirt stripe cannot cut across it. Compare the field gate with the [First Baptist entrance](LIVING_COUNTY_011.md). |

Set priority before placing signs. On 155, side traffic stops. At the slow Canoe Yard exit, clear views both ways support a yield. Match the face, orientation and pavement markings to the controlled approach. Keep private drives and closed stubs out of public turn guidance. Check arrows against legal public turns and read the signs from the moving bike and under headlights. Reuse [Roads 01](ROADS_01.md), [corner geometry](../Tools/MapC/living_returns.py) and [driveway joins](../Tools/MapC/living_drives.py).

### Connect the things people use

- **Properties.** Trace the whole trip from the road to the door, equipment aisle, parking space or water. Size a church lot for a gathering. Keep the workshop apron usable. At [Canoe Landing](MATERIALS_01.md), the walks meet the gravel turnaround directly and the visible change of surface matches the change in grip.
- **Power.** Start with occupied sites and trace every service through a transformer and connected spans to a feed. Favor one verge, branch at junctions and cross deliberately. Leave an empty stretch open when nothing needs service. Check the full sag against traffic, roofs, other wires and mature crowns, including generated tree lines. Keep poles out of ditches, entrances and sightlines. Reroute before pruning. Follow the Mill Creek mailbox example in [Living County 01.2](LIVING_COUNTY_012.md) and its [network checks](../Tools/MapC/test_living_power.py).
- **Regeneration.** Anchor features to the GIS road, property or building by stable identity. Keep [visual asset roles](WATERFRONT_ASSETS.md) separate from placement and functional collision. When changing generation rules, move one relevant input in a disposable copy. Verify that dependent details follow, unrelated placements stay put and the route still works. For surface changes, check [both wheel paths](HYMNAL_RIDE_QUALITY.md) against the rendered surface through the join.

## County continuity

Keep established facts, local lore, proposals and open decisions distinct. Treat example gameplay ideas as proposals until Tyler assigns them. Never make an accidental placename, generator artifact or numeric ID into a story decision.

Hidden Basin is a fictional 24 × 24 km corner of northern Alabama. Swainworth is eleven miles south of the southern boundary. The county seat is off-map. Miltown and Edenfork predate automobile travel. Keep the historic Flint crossings at Miltown and near Ida Grove meaningful, and the trip to Edenfork long. The Stokes family's 180-acre holding includes buildings and lanes as well as crops. The acreage is specific to that farm.

For Map C use **Flint County Motor Works**. Rowan Tapper acquired the former agricultural business in 2002. Its loading apron helps explain the training space. **Canoe Landing** is a separate seasonal river business on the east bank. Preserve prototype names and technical identifiers until an intentional migration. Follow the distinct regional histories as the map grows. Leave the heights quiet and protect the view from Fire Tower.

## Design decision check

Write this in the existing brief **before planning or editing**. Cite the section used for each decision. A short maintenance note can cover all five points, including any unchanged rider experience.

1. **Scope.** State the current phase, phase served, specific objective and rider outcome. Name dependencies and explicit exclusions.
2. **Ride and place.** Give the Design philosophy principle and the choice it changes. Give the World Bible constraint and how it changes the design. Name any missing draft and its substitute.
3. **Sequence and change.** Give the roadmap section and the decision it drives. Identify what may move and what must survive, including IDs, access and sightlines.
4. **Acceptance.** State observable pass conditions, the control for comparison, how to check the return trip where relevant and what success enables next.
5. **[Prior work and reuse](ARCHITECTURE.md#prior-work-and-reuse).** Check the [world-building techniques](#world-building-techniques). Where one fits, say where to apply it, what to leave open or unchanged and how to check the result on the return trip. Cite the closest code and test, identify what runs on the target ride, what to reuse, any gaps and why a replacement is needed. If no match, give the search scope.

For a shared improvement, recheck earlier districts as well as new work. Apply the rule wherever it fits, preserve intentional local exceptions by stable identity and report coverage and gaps against a prior control.

Give each delegated agent this brief, including the reuse findings, the reference paths, any substitutions and its checks before it plans. Have it report how its work applies the decisions. The integration owner checks the combined result against the same brief.

Carry the check into the [local handoff or pull request](../CONTRIBUTING.md) for the tested revision. Compare expected and observed results for each decision. Separate automated evidence from human rides. Record gaps, conflicts and proposed follow-ups.

## Keeping priorities stable

Tyler controls major creative direction and phase advancement. Completing work or passing a test never advances a phase automatically. Engineering recommendations describe dependencies. They do not change priorities.

Record new ideas as proposed follow-ups. A proposed priority change must name its benefit, dependencies and the planned work it would displace. Every roadmap change requires explicit Tyler approval. Once approved, record the date, reason, evidence and displaced work in the roadmap.

If the references, brief, map data or simulator disagree, preserve the accepted state. Identify the exact decision Tyler needs to resolve, explain its effects and continue independent work.
