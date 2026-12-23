# Boathouse Lane access study

Tyler reviews this local Map C experiment. The world direction in [AGENTS.md](../AGENTS.md) treats an unmarked ride home as a useful design test. The Design philosophy section on roads calls for a choice with room to turn back, so the shared lane ends at the fork with a turning reserve before private work tracks. The World Bible entries for Motor Works and Canoe Landing give the workshop and the east-bank river business different purposes. The two dead ends retain separate pad identities and a route in both directions through Boathouse Lane. The new households and farm are layout proposals.

## Repeat from the project root

Use the same QGIS Python environment as the [regional bake](../Tools/MapC/REGION.md). The local package contains the two study layouts and elevation crops. The verified [Groundwork network](MAP_C_INDEX.md) supplies full roads, directions, nodes, water and the actual grade at the tie. The access script opens those inputs read-only. The first command tests both alternatives. The second shows single-selection use before baking.

~~~powershell
$q = (Get-Command python-qgis-ltr.bat).Source
$p = 'Saved/Land01/Flint-County-Codex'
$world = 'Saved/SaddleGap01/Flint County'
& $q -B Tools/MapC/test_access.py $p $world Saved/Land01/Access
& $q -B Tools/MapC/access.py $p $world revision Saved/Land01/Access/review.json
~~~

Read proposal.json and revision.json separately. Each has an object register, lineage, two-way access to both old sites, fitted side and station references, raw terrain measurements per link, proposed turn reserves and six ordered trips from T. changes.json lists affected bounds, unchanged hashes and expected rejections. These reports stay local.

| Destination | Ordered approach | Proposal m | Revision m |
|---|---|---:|---:|
| Older home | A1, IN_W, DRIVE_W | 170.62 | 144.86 |
| Later home | A1, A2, IN_E, DRIVE_E | 251.43 | 269.33 |
| Barn | A1, A2, A3, IN_Y, DRIVE_Y | 455.31 | 462.84 |
| Hay | Barn approach, YARD_EXIT, HAY_GATE | 536.40 | 543.93 |
| Cotton | A1 through A4, D, ENTER_D | 1,027.96 | 1,035.49 |
| Corn | A1 through A4, C, ENTER_C | 792.12 | 799.65 |

Only A1 through A4 are public. Each home has a private drive and each farm link carries equipment rights for the shared holding. The yard has an explicit continuation beside the barn. A stop inside a field or on a lawn confers no through route. The retained woodland needs no road. Occupied sites are derived from building footprints, working uses from the patches. The importer reconciles them with unique service points and checks intended boundaries, approach orientation and the proposed rights separately from surface type.

## Moving one junction

Both versions passed independently, including reloads and shuffled table order. A source vertex on FC-0062 moves from station 164.819678 m to 124.863393 m, a 39.87 m straight-line displacement. The west gate moves 27.14 m. The new 14 m planning corridor intersects 1,951.737 m² of the original west lot, which fails validation. Reshaping HH01 and H1Y clears the conflict. The other lots and uses remain unchanged.

Source positions follow the uniform sample stations used by region.py. The shorter summed chord distance is reported separately. Each split child records its parent, forward orientation and station range. Local slots 62, 201 and 202 represent source keys 62, 256 and 257. Never treat those slots as county identities. The original supported pad roads retain their legacy 19 and 63 attachment. The authored landing pin is about 18 m from its pad, so the pin never substitutes for physical support.

The diff has 71 durable keys throughout, including 53 unchanged digests. The 18 changed records comprise the western parcel and lawn, T, W, E, HOME_W, A1–A3, IN_W, IN_E, DRIVE_W, the T and western entrances, both Boathouse child intervals, the fork route and its segment. The eastern drive beyond its gate stays fixed. Both home junctions and the projected gate locations are recomputed. The fork, field gates, barn, houses, grove, all six destinations, the old pad roads, workshop spawn and both outbound and return paths survive.

## Evidence boundaries

The 30 rejection checks include a removed A4 that strands only the two crops, a one-centimetre miss at the corn gate, deleted destinations, bad direction or rights, disconnected return, water, ditch, vegetation, building and fence conflicts, grade break, narrow track, ambiguous site, split yard and non-pilot records. A blocked corridor contributes no path. Neither a nearby road nor a proposed crossing earns access. Actual water tests use channel banks. The existing grove and oak shapes and proposed building envelopes are tested as blockers. Fence and ditch obstructions are injected negative controls. Any additional as-built barriers need their own survey before approval.

Pixel-centre bilinear base heights plus one centimetre correction sample give the raw profiles at intervals up to one metre. Across both layouts the worst absolute raw grade is 8.11%, crossfall 6.82% and adjacent grade change 5.48 percentage points or less. Review limits are 12%, 8% and 10 points respectively. The graded asphalt is 0.145 m and 0.144 m above that terrain at T. The junction must match actual road geometry. These are pre-fit screens. Use the separate regional mesh and ride checks for final support.

Planning assumptions are a 5 m shared lane, 3.4 m drives for 2 m cars and 4 m work access for 3 m equipment. A 4 m radius circle fits at each residential stop and 8 m at each farm stop. The closest building clearance to the reserved circles is 0.5 m beside the barn. These checks establish plan clearance only. Test swept paths with an agreed tractor and implement envelope before signing off physical access or applying the method to another district.
