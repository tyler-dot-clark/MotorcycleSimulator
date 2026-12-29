# Living County 01.2 | Power lines

## Design decision check

Tyler reviews the local Integration branch from c47e890. Under Where we are and Phase 4 of the county roadmap, complete overhead service only on the approved Ridge3 network. Keep access, holds, four lanes, lighting, private profiles, working rides and the current sprint. No expansion, new assets, electrical gameplay or Blender.

Apply Reward familiarity from the design philosophy by giving riders a recognizable branching line to follow on the return. The World Bible's Southwest river flats and Mill Creek First Baptist call for open views and a visible steeple. Prefer one verge and leave unserved stretches open. Respect established omissions.

Prior work and reuse (Architecture). Keep living_county.py service, LivingCounty.inl Service, LivingData.inl and test_living_county.py as control. Extend the verified 01.1 B bake with a separate connected graph. Accept with traceable taps, measured sag clearance, protected openings, a rejected broken link and mismatched bake, rider and return inspection, a short Ultra pacing check and separate mirrors. This enables review only.

## Local comparison

From the project root, use Saved/LivingCounty012/Play. A is a copy of the original B shortcut pointing at its original launcher and profile. B uses a separate LC012-C profile, the same approved seed, matching Player, Graphics and Graphics01 hashes at first launch and the same fixed-daylight manual MT-07 command plus -LivingCounty012 and -LivingPower="<absolute path to Network/Power.txt>". Do not launch both simultaneously. Roll back by choosing A or the untouched 01.1 B. There is no save conversion. The new generated graph, profiles and shortcuts are local.

Turn right from Workshop onto Landing Road and right onto 155. Cross W04, then turn left at N009 onto Mill Creek Road. About 750 m from the highway, look left for the mailbox and weathered roof on FC-0066 at 426 m. The service runs to T6341550. Follow the paired wires past the lateral at 818 m toward the Church Lane turn. Look back on the return trip. In Saved/LivingCounty012/Network/Map.html search 5042.5388 to trace that service. Review.html one level up switches between nine matching noon pairs and includes four evening views.

## Reproduction and boundaries

Use the same Ridge3 ArcRoads and ArcLiving sibling directories from 01.1. Run the following from the project root using QGIS Python with NumPy, SciPy and Shapely. Generate into a fresh folder for revisions. Promote only a tested pair while idle.

```powershell
$roads = 'Saved/LivingCounty011/ArcRoads/Ridge3'
$county = 'Saved/LivingCounty011/ArcLiving/Ridge3'
$out = 'Saved/LivingCounty012/Rebuild'
python -B Tools/MapC/living_power.py $roads $county $out
python -B Tools/MapC/test_living_power.py $roads $county $out
python -B Tools/MapC/power_map.py $county $out
```

The approved seven checksums and 32-byte parts stay intact. POWER01 checks both the County.txt bytes and graph payload. Header fields are county CRC32, payload CRC32, node and edge counts. Nodes contain ID, kind, original seed, east/south/ground metres, attachment height and crossarm unit direction. Spans name two nodes, primary or drop and positive sag in metres. Rerun after any changed roads, cover, Woods.bin, property, destination or bridge inputs. Ancillary layers outside County.txt are checked at generation or in the paired audit, not all by the runtime CRC. The private atlas and runtime are separate consumers.

The original live ride and Parts.bin agreed on 35 individual service placements (33 houses and two Farm Lane services). Legacy shop service code describes a receiving bay. No independent connected distribution graph was available. The opt-in reader validates the original seeds and both horizontal attachments before superseding kind 10 rendering. Older rides keep Service(). Stable road supports use parent ID, station, verge and setback. Transformer and building pairs use the property key. One off-district feed continues three spans beyond FC-0004. Road end IDs constrain the candidate graph. A least-cost path continues along 155 toward FC-0006, then branches reuse that backbone. Side swaps, excessive lengths, roof and tree conflicts cost extra. The validation pass rejects unsafe outputs. The feed and sites use the approved addressing scheme. New districts will need their own source designation, road and destination mapping and protected envelopes.

Risers extend where drives pass below. Insulators follow the principal through direction. The lower wire joins the tap and a separate lead connects the can. The standard wood pole crash proxy stays active. Conductors are nonblocking, shadow-free quads in existing 160 m landscape batches. Hardware uses shared instancing. No actor tick, new material, new GIS placement, traffic, electrical state or handling change. The network remains resident while surrounding streaming cells turn over. Tree clearance uses a construction-time 32 m lookup. After routing around woods, only nearby overlapping visual envelopes are narrowed. No tree records or collision stems were removed. The artist variation code can pick a different crown when a narrower envelope crosses a size threshold.

## Evidence

- Bake and repeat matched byte for byte for Power.txt and Audit.json. County CRC 2139925869 and payload CRC 1697090976. 37 roads examined, 28 with directly addressed supports. The remaining addresses are FC-0062, 0064, 0065, 0068, 0070, 0079, 0164, 0170 and held 0171. Those stretches have no separate required tap or use a nearby branch. No blanket coverage of empty side roads.
- 445 supports including 49 transformers, 444 primary spans (19,162.0 m of horizontal route), 18 branches and 49 service spans (1,246.2 m). 35/35 originals connected. Added 11 homes plus Motor Works, Paddles & Bait and First Baptist. The 61-site inventory lists eight deliberate omissions, the open canoe racks, hay storage and two unserved candidates without a safe tap, r2:CH6-2 and parish:-2590.0000:10988.0000. All emitted services reach the feed. The atlas trace from the example house includes 107 anchors.
- test_living_power.py rejects stale county, corrupt payload, removed primary, duplicate link and missing anchor fixtures. Surveyed 86,209 positions along both conductors and the drops, at most 0.5 m apart on the same 12/8 chords as the game. Minimum centre heights were 7.92 m on primaries, 4.79 m on services and 5.89 m over buffered road and driveway areas. Six initial drive conflicts required higher risers. An intersecting branch in an intermediate route and a tight tree pass on Canoe Approach were rerouted. No flagged supports, unrelated crossings within 1 m vertically, roof or residual canopy envelope failures. The 122,870 woody candidates include all 16,515 windbreak records. The offline broad test marked 259 potential trims before runtime selection. The game adjusted 240 crowns. These are geometric proxies, not a leaf-by-leaf or real electrical safety assessment.
- Win64 Development MotorcycleSimulatorEditor built with UE 5.9. Final build completed eight actions. Shared library passes 01 through 04 contained 74 records with six catalog warnings. The existing procedural service assembly and county wood and metal materials were used. No Fab imports or license changes. Static M_Wood and M_Metal checks used the repository MCP probe on the idle project at /Game/Maps/FlintBend. No asset packages changed. Handoff checker completed 8 checks including 6 explicitly offline categories. The runtime logged both material paths, 494 nodes, 493 edges, 11,048 conductor segments and zero bad placements. The control log retained 35 services with no new network. In-memory negative fixtures were tested offline, without deliberately launching a broken game.
- Daylight stops covered the home, both directions, junction, open highway, church, Farm Lane, Workshop exit and return to the same camera after distant loads and releases. Low sun included the house, reverse highway, wooded Canoe Approach and church. The map script traced all 49 service paths and the comparison script resolved all 22 stills in a local script test. Thin wires can resolve as intermittent pixels against bright sky and in low-resolution mirrors. No global AA, mirror or vegetation quality change.

## Focused testing and limits

Use the existing ExpansionStops and ExpansionPace test paths with the flags from the private profiles. The two launchers verified their targets and seeding, with standalone -game checks on disposable profiles and audio suppressed. Initial reference captured on build 1. Build 2 changed B clearance, meter anchoring and test switches. The later 01.1 control also ran on build 2. No hardware ride, exhaustive sightline survey, crash or audio revalidation. Review the sign on the Workshop exit and the view back toward the church personally. The live probe was used for package inspection, not to assert the runtime population.

One fixed-noon, capture-free run per variant on FC-0073 from 400 m for 82 m (five supports, two transformers). Existing timing window after the first five seconds. Native 1920 × 1080 Ultra preset 2, RTX 3070, 60 cap, both mirrors. B used payload 3915316550 and binary 601b7e6. A was measured to investigate the miss. Discard the earlier clock-advancing A run for comparison.

| Run | FPS | p99 ms | Worst ms | Frames over 33.3 ms | Median GPU ms | 120 Hz steps lost |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 01.1 | 47.28 | 30.40 | 30.76 | 0 | 12.27 | 0 / 1,721 |
| 01.2 | 47.12 | 30.26 | 30.73 | 0 | 13.25 | 0 / 1,723 |

This is a target miss in both. Blender was open for other work according to Tyler. The difference is inconclusive, with no attribution to either the lines or Blender. Recheck this stretch on a quiet machine before claiming sustained 60 FPS. The separate FC-0066 385 m mirror readback measured 291 distinct deliveries per side at 29.92 Hz and zero request mismatches. A 77.42 ms frame occurred around two seconds into that diagnostic run and the lap lost one step. The parked runs also logged an initial deferred-command stall and catch-up cap during loading.

PowerWitness takes sparse rider frames on a separate test pass. At 18:00, sampled the house, N009 approach, reverse highway and Farm Lane. In the first run the junction pass ended inside the intersection area at about station 3572 and failed the final road/recovery assertion despite reaching distance. Preserved that evidence. The repeat ended farther back at about 3544 and passed, including reverse and gravel. The original terminal condition remains unverified. Synchronous screenshots stalled these passes and dropped steps. Do not use them for timing. Both mirrors show the passing poles. Their resolution does not establish continuous visibility of every distant wire. No long recording or shimmer-free claim.

The final terrain cross-section check distinguishes the unsealed apron from travel faces. A seven-point probe across 3 m found 40 supports more than 10 cm below both sides. Shifted 154 intermediate supports out of dips exceeding 4.5 cm, then verified the largest remaining reading was 4.38 cm. No changed edges, transformers or taps. All five supports in the timed section kept their coordinates. The full geometric validation, deterministic repeat bake, game load, stopped daylight, evening and return views use the final corrected layout. Timing, mirror delivery and moving witnesses preceded these last lateral adjustments. The graph is scenery, with no electrical simulation.


Managed Integration assignment LivingCounty012 closed after ten runs including the failed diagnostic. Charged and retained 303,624,162 bytes, recovered zero, free 325,136,502,784 bytes. All 65 captures classified for review with release conditions. No incomplete outputs or viewer failures.
