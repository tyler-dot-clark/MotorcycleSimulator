# Flint River Motor Works

Local Sprint 23 follow-up. Use the yard for repeatable simulator comparisons. The friction, balance, clutch, braking and crash responses remain provisional. This facility does not establish real-world stopping distances or replace riding instruction.

## Find the yard

Take Mill Bridge Road to Canoe Landing. Turn north at the Motor Works panel, then take the narrow service drive on the right of Paddles & Bait. Follow the trailered skiff past the open gate and around the left bend. Bay 02 on your left has room for a slow turn. The pad lies on your right. Return along the same drive to rejoin the public network.

From riding, tap Back or press M. Cycle through destinations with LB/RB or Page Up/Page Down, select Flint River Motor Works and confirm. The seventh stop faces north on the level apron. The public Canoe Landing stop remains available.

## Repeat a test

Inside the yard, open Start or Esc → Restart test. Choose the workshop apron, clutch lane, river straight, incline or gravel approach. Return here to repeat the last selection without searching for the line again. Release the controls after moving. Repositioning preserves a stopped engine. The ordinary Recover command still works after a crash. Return to Start goes to the County start. New riding sessions begin with the workshop apron as the preferred test position.

- The two open bays face a **25 × 20 m** apron. The former marine service building is **25 × 16 m** with 6.14 m eaves and an 8.12 m ridge. Door clearances are approximately 7.89 m and 10.87 m wide by 4.54 m high. Use the wider Bay 02 to turn around.
- The **120 × 80 m** pad has a **40 m diameter** reference circle, a **60 m** clutch lane with **5 m** ticks and a **4 m** stop box. Cones stand beyond the east edge.
- The northbound river straight has **10 m** of width, a start **10 m** before zero, **300 m** measured, **10 m** ticks, **50 m** boards and **160 m** beyond the finish before the bend. The **8 m** return runs south. The end turns have **10.5 m** centerline radii. Use the southern connector for a paved return to the pad.
- Take the western leg of the incline north and the eastern leg south. The two **8 m** legs rise **4 m** with **20 m** parabolic transitions at both ends of **60 m** of constant **5%** grade. Short paint marks identify the steady section. The crest turnaround has **13 m** centerline radius.
- The **40 × 15 m** loose strip has asphalt at both ends. Choose the pad connectors to avoid it.

## Construction and survey

[MotorWorks.h](../Source/MotorcycleSimulator/MotorWorks.h) defines the site in county metres, X east and Y south. KL station 64 anchors (256,720). The original 3 m atlas survey found pad terrain from −0.041 to 3.32 m, workshop terrain from 1.14 to 2.07 m and straight terrain from −0.14 to −0.10 m. The easternmost sampled water near the straight reached X 46, leaving about 59 m to its west edge. Sycamore Bank curves east of its nominal control point. Its westernmost sampled pavement and shoulder reached X 208.807 at Y 337.085. The bridge, public network and existing lot extent stay unchanged.

The drive enters at X 280 on the rear lip of the public lot. Its 7 m width leaves about 42 cm between the pavement edge and the end of the bench. A 28 m bend brings riders west behind the boat yard. Grading, clipped pavement, surface lookup, ride-out path, vegetation exclusions, paint and atlas share the same local datum. The measured straight and pad are level. Keep deck and body support distinct from wall and post collision. Do not add solid colliders underneath the tires.

The gate posts leave 9.8 m of room. The 144.89 m departure check follows the curved driveway from the workshop to KL. The shoulder blends down 8 cm over 2 m. A wider graded strip on the eastern side of the pad keeps the natural hillside away from the test area. This is local grading only. A shared cut-and-fill field still joins the ground to nearby roads and the surveyed river.

| Restart test | X east, m | Y south, m | Heading |
| --- | ---: | ---: | --- |
| Workshop apron | 230 | 621 | North |
| Clutch lane | 247 | 598 | North |
| River straight | 110 | 590 | North |
| Incline | 158 | 518 | North |
| Gravel approach | 196 | 625 | West |

## Verification

Build the Development Editor, then run the following from the repository root, one at a time. Each Works replay uses an isolated profile. Add `-Windows <package Windows folder>` for a standalone check.

```powershell
.\Tools\VerifyWorks.ps1
.\Tools\VerifyWorks.ps1 -Views
.\Tools\VerifyWorks.ps1 -Views -GoldenHour
.\Tools\VerifyAtlas.ps1 -HD
.\Tools\VerifyAtlas.ps1 -Travel
```

Use [the atlas procedure](COUNTY_ATLAS.md) after geometry changes. Check the shop card, close pins and inset. Capture the arrival, both Mill Bridge approaches, driveway, gate, apron, workshop interior, pad, straight, incline, gravel and aerial views. Check in sunlight and low sun. See [the development log](DEVELOPMENT_LOG.md) for evidence and limits.
