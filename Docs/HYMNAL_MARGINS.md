# Hymnal Lane · Woodland continuity and sealed margins

## Design decision check

Tyler reviews this local Phase 3 experiment against [D](HYMNAL_DOGWOOD.md) at 8895851. Both private drafts were available.

- Design Philosophy, Give every road a reason to exist. Check the public turn from the mailbox through the return. Keep the gate distinct from the public way.
- World Bible, Mill Creek First Baptist. Keep the maintained lawn, farm access, return hay opening and cottage oak. Carry the wooded interior through the approach without filling genuine gaps.
- [Roadmap](FLINT_COUNTY_ROADMAP.md), Where we are and Phase 3 Living Landscape. TR-07 only. Preserve the held access proposals, [accepted deck](HYMNAL_RIDE_QUALITY.md), [woodland](LIVING_LANDSCAPE_02.md), graphics and ride. No expansion, asset acquisition, global settings, changed tire tags or phase advancement.
- Acceptance requires a stable lower storey in motion, clean flare and turnaround edges from low views, repeatable contact, unchanged terrain data and comparable frame pacing. Provide matched personal D and opt-in E launches for a rider decision.

## Why the trunks showed through

The first Golden Hour repro used D, the original -HymnalDogwood on Saved/Land05/Woodland. On a 20 Hz fixed-step capture the fraction of green-looking pixels in a tracked 8 × 2.2 m window rose **44.82 percentage points** in one second at 445.30 m. The warm repeat rose 43.85 points. Gate visibility, grass and shadows can affect this proxy. Check the crops and movie as well.

The 34 stand 65 plants in the brief survived placement. There are 21 WoodThorn, 12 OakWoodCore and one SumacGapWoodCore. A temporary instrumented build logged each transformed root, half-extents (0.870–2.327, 0.874–2.303, 0.308–1.311 m), shadow flag (off), 125 m page (−20,92), and the expected 96–147 or 112–150 m band at tree preset 2. In MDGold that page entered at frame 252, well before the mailbox at 588.

| Outbound m | Beyond / fading / full from the logged eye | Difference from the planning estimate |
| --- | --- | --- |
| 430.19 | 30 / 4 / 0 | Same |
| 445.745 | 2 / 32 / 0 | Two further out, sampled distances reach 150.14 m |
| 486.21 | 0 / 15 / 19 | Same |
| 526.03 | 0 / 0 / 34 | Same |

These are horizontal root estimates. UE bounds, occlusion and pixel coverage matter. In CreateCountyArt.py the atlas mask uses one screen-space threshold per pixel. Overlapping leaves at the same fade do not independently fill holes. For example, two opaque atlas samples at 25% fade pass the same 25% of pixels, versus 43.75% for two independent thresholds. Mean estimated root weight at the mailbox was 0.191. Preserving a few complete leaf clusters allows solid foreground and holes to coexist without changing the shader.
