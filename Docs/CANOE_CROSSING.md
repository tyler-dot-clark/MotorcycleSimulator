# Canoe Landing · drainage 11 correction

## Design decision check

Phase 3 defect review for Tyler Clark. Control is Living Landscape 03 B at 9eb57af. Both private drafts were available.

- Design Philosophy, Let riders feel what the bike is doing. The timber and both approaches should read the same under the tires as they do from the saddle in either direction. Preserve handling.
- World Bible, Canoe Landing. Keep the seasonal outfitter’s pedestrian carry open to the water, separate from the public road and its turning apron.
- [Roadmap](FLINT_COUNTY_ROADMAP.md), Where we are and Living Landscape. Depend on the accepted Boathouse terrain, drainage and access reservation. Limit work to this crossing and its ties. Preserve Farm Lane, workshop routes, planting, rendering, sightlines and IDs. No road, county bridge program, Phase 4 or sprint change.
- Compare daylight views and profiles at center and both edges to B, check physical support, clearance, both approaches, return travel and unchanged public access. A pass enables local rider review only.

## Local ride

Open `Saved/Land09/Canoe Landing - Corrected.lnk`. The tested shortcut uses a separate copy of the B profile set to fixed daylight. Starts on FC-0063 with `-SaddleStart=2609.22659` facing the landing. Ride 33 m to the turning area and follow the existing carry west about 100 m to the timber. Verified manual MT-07, spawn E −6837.36, N −7418.82, local recording enabled, Audio V2 with 20 loops, stereo ambience and clean exit. B and the original profile remain available.

## Diagnosis and correction

The reported dive is on the east-bank carry at E −6976.5, N −7425. Groundwork gives 193.99390 m east, 193.99710 m west and 191.91510 m at the channel center. In [pilot.py](../Tools/MapC/pilot.py) the old fit set both banks to the middle sample and blended back in 5 m. [places.py](../Tools/MapC/places.py) then sampled that cut for both bearings. In the B control the physical surface is at 191.91510 m across the whole span. The old beams had a nominal top 0.1585 m above contact and no independent supporting surface.

The default pilot bake now sets a level 194.1571 m walking surface 160 mm above the higher bank. Eight-metre eased approaches meet it across the full width. Trim high shelves under the beams, retain the channel below them. Four independent corners and two indexed triangles span 11 × 3.7 m. The deck uses MapC02 material 6 on unaddressed apron faces, firm tire response and no edge, navigation, spawn or recovery rights. XY surveys see the top. Physical queries more than 0.25 m below it skip the elevated layer and sample the bed. Wheel reach remains unchanged.

[BoathousePlaces](../Source/MotorcycleSimulator/BoathousePlaces.inl) seats 44 contiguous planks on four stringers and two stepped abutments. Only the visible rail members get obstacle boxes. [SaddleScene](../Source/MotorcycleSimulator/SaddleScene.inl) cooks the same continuous support used by the tires without drawing a duplicate surface. Center clearance to the stringer soffit is 1.712 m. The first inspection showed little of the seats. Widened the backwalls to the first interior metre grid line so the beam ends bear on the steps clear of soil. Both directions now show a flush threshold and an open drainage section below from the side.

## Evidence

Local Win64 Development Editor, UE 5.9, manual MT-07. Implementation 24a6327 and checks 221772b. The final build completed seven actions. The compiler version preference warning remains. A shadowed variable in the first implementation build was renamed. Both powered passes initially succeeded but left the bike in the cell the release test needed to unload. Restored the workshop pose between fixtures and repeated the complete check.

| Profile over 30 m, 5 cm spacing | B peak absolute grade | Corrected | Corrected min to max, m |
| --- | ---: | ---: | ---: |
| North edge | 62.565% | 2.574% | 194.0283–194.1571 |
| Center | 62.592% | 2.624% | 194.0231–194.1571 |
| South edge | 62.647% | 2.725% | 194.0180–194.1571 |

- B control CCReference passed 23,598 checks including reproduction of the steep cut. CCFinal passed 28,843, including 1,803 profile points, 3,606 two-wheel samples, a below-deck probe, 135 visibility rays just inside the deck, three page releases and four recoveries. Worst error over all 594 survey rays was 0.0095 mm. The manual drivetrain crossed under power west and east at peaks of 3.36 and 3.37 m/s. Both tires were on timber for 173 and 172 respective 60 Hz samples. Neither pass lost contact or gained a road identity.
- Offline, 16,575 paired deck and terrain samples checked coverage, soil, seats and clearance. The negative control rejected the original. Only 278 old vertex heights changed. Road axes, original face indices and tags, existing vertex cover, planting, access and other sites matched. Shuffled generation reproduced corrected base and review byte for byte. Legacy mode reproduced R7. Living Landscape verification passed equipment access, gaps, attachments and retained planting.
- FC-0063 has a maximum 6.36% combined lane slope and 3.81% on the 13 m radius turning pad. The steepest outer apron triangle is 18.07% across the slope, about 2.8 m from the road center and approximately 2.93% along it. This is off the travel lane, far from the crossing. No second plunge found. These faces stayed fixed.
- Accelerated powered routes CCTrip3, 4 and 5 passed 57,857, 48,263 and 73,521 checks respectively. They covered 3.253 km to Canoe Landing and back, 3.005 km via Farm Lane and 4.333 km on the longer return, all from Motor Works.
- Inspected 14 matched daylight pairs at 1920 × 1080 including both approaches, channel, overhead and FC-0063 helmet poses. CCBefore and CCDay each sampled 400 parked frames across four approaches. Median / p95 were 7.15 / 10.35 ms and 6.76 / 9.52 ms respectively. No shadow overflow reported. This is a short local comparison, insufficient to claim a speedup.

## Reproduction

Use the [pilot inputs](BOATHOUSE_PILOT.md) with QGIS Python and fresh output names. Use `--legacy-carry` only to recreate the original base. Existing A and B bakes are unchanged.

```powershell
$p = 'Saved/Land01/Flint-County-Codex'
$d = 'Saved/SaddleGap01/Flint County'
$o = 'Saved/Land09'
python -B Tools/MapC/pilot.py $p $d Saved/Land01/Control "$o/ReviewBase" revision
python -B Tools/MapC/river_land.py $p $d "$o/ReviewBase" "$o/Review"
python -B Tools/MapC/test_carry.py Saved/Land08/Review "$o/Review" --csv "$o/Profiles.csv"
./Tools/VerifyFireTowerM5.ps1 -Stage Build
./Tools/SaddleGap/verify.ps1 -Personal -Data "$o/Review" -Runs Check4-12-Down -Extra '-MapCCheck -CarryCheck'
```

For B switch data to `Saved/Land08/Review` and add `-CarryBaseline`. Use `Views4-12-Down` with `-CarryViews -LandPace` for either bake and `Check4-12-Down` with `-MapCDrive -MapCRoute=N` for routes 3–5. Raw evidence stays in `Saved/SaddleGap01/Runs`. Open `Saved/Land09/Daylight.html` for full-resolution comparisons.

## Review limits

Local editor experiment only. The deck uses existing firm contact. No custom wet timber model, engineered load rating, underpass travel, high-speed rail impact suite, night survey, packaged build or human controller review. Keep the current phase and working roads. Tyler can assess the approach and return in daylight before deciding whether to adopt the correction.
