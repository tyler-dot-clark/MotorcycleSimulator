# Fire Tower road generation review

## Reproduce the comparisons

Use the [isolated Development Editor ride](FIRE_TOWER.md) in UE 5.9. Keep both
inputs in the ignored `Saved/FireTowerRide` directory. Retain the original
`FireTower.ftm` and stage a separate `FireTower-TerrainBlend.ftm` from the
ride and terrain kit. Verify SHA-256 against its manifest before staging.
The editor checks the identity and layout of each file it reads. A blended
ride requires both files. A load error ends the ride instead of selecting
another landscape. The original setup guard remains in place.

| Switches added to the original Fire Tower arguments | Pitch | Terrain |
| --- | --- | --- |
| `-FireTowerFacePitch` | Original center face | Original |
| None | Tire span | Original |
| `-FireTowerBlend` | Tire span | Blended |
| `-FireTowerBlend -FireTowerFacePitch` | Original center face | Blended |

Tire-span runs now use refined pavement by default. Add `-FireTowerCoarseDeck`
to either tire-span run to reproduce the previous pavement. Face pitch
always uses the original triangles. The first study used the original
pavement for both pitch modes.

Add `-FireTowerDown` for the summit start. All combinations keep the same
road. These switches require `-FireTowerRide`. The combined uphill shortcut
is local under `LocalBuilds/Shortcuts/Fire Tower - Blended Uphill.lnk`.

For automation use a fresh `-UserDir` per run. Run `-CountyTest -FireTowerViews`
both ways on each terrain. For the moving comparison run
`-CountyTest -FireTowerMotion` first with face pitch and then without it.
Keep normal game time for measurements. The optional `-FireTowerSequence`
captures frames separately for synchronized comparison at `-benchmark -fps=30`.
Do not infer frame pacing from screenshot runs. Check the selected file,
planting checksum, errors and final `FireTowerTest PASSED` message.

## Why the pavement felt rough

At the inside of a bend, offset vertices travel a different distance from the
centerline. The two triangles of a sloping quad can have very different normals.
The supplied C++17 scan reproduced the effect on a constant 5% grade and it
vanished on level ground. With the actual profile, a 1 cm station increment
at 1,937.13 m uphill changed face pitch by 3.712° and tire-span pitch by
0.022°. Near 5,028.07 m downhill the changes were 1.730° and 0.010°.
Both tiles gave the same paved results.

`UAssistedRide::Advance` calls `StepLive` at 120 Hz in the coupled County
ride. The suspension already used the two reachable patch heights. The actor
instead inherited one triangle's grade at the next center point. Both the
visual chassis and helmet inherit that transform. Each triangle boundary
could rotate the entire bike even when the two tire heights barely changed.

`RideSupport` queries the proposed ground point and new yaw **before** the
body sweep. Its signed angle is atan2 of front minus rear height and the
horizontal projection of the 1.40 m wheelbase. Up to three spatial iterations
account for the change in projected span. This has no time constant. It uses
the existing reach gate, preserves center height and leaves load, wheel lift,
relative chassis pitch and head movement to their existing owners.

One reachable patch cannot determine pitch, so the incoming angle is retained.
Both absent means free motion. Real steps, drops, crest separation and falls
still enter the existing sweep and rigid-body path. Recheck a shortened scrape,
touchdown and the spawn or recovery pose at their actual locations. During a
wheelie, a reachable surface below the lifted tire describes the deck only.
It creates no tire force. Normal Flint County retains its previous logic.

### Original terrain at normal playback speed

Eight short rolling starts used real engine frame deltas at 1280 × 720, with
the same entry speeds and steering strategy in both runs. The test drives
the live coupled model and updates the actual helmet once per frame. It
replaces player input with measured bars on the two tight turns and ordinary
steering intent on faster bends. The CSV in each test profile's Saved folder
records step and frame rows keyed by run, frame and step. Step rows pair the
new pose's geometric probes with the loads just integrated. Frame rows record
the world-space chassis and camera. Skip the first 0.2 s of each launch for
the following peak absolute adjacent changes. Eye height is relative to the
road directly beneath the actor, removing elevation gain from the comparison.

| Station and entry speed | Actor at face crossing, °/step | Helmet, °/frame | Eye height, mm/frame |
| --- | ---: | ---: | ---: |
| Notch uphill, 5.2 m/s | 3.741 → 0.107 | 3.746 → 0.206 | 24.00 → 4.13 |
| Summit bend downhill, 4.5 m/s | 1.743 → 0.049 | 1.744 → 0.095 | 9.23 → 1.71 |
| 3,611 m uphill, 9 m/s | 0.090 → 0.005 | 0.088 → 0.011 | 1.09 → 0.80 |
| 3,611 m downhill, 14 m/s | 0.094 → 0.012 | 0.094 → 0.034 | 1.12 → 1.19 |

Neither run lost a loaded tire or changed the asphalt grip scale from 1.
Across eight windows the p95 wall interval was 17.40 → 17.41 ms with
23.12 → 22.39 ms maxima. The large helmet jump coincided with face changes,
not a slow frame. Ordinary movement remains, including a small increase in
peak relative eye movement in the downhill control. Real-time input updates
and frame boundaries are not bit-identical. The scripted runs do not measure
rider comfort.

## Remaining jitter on sloping bends

Even after the pitch correction, the two patches were running over a series
of shallow artificial ramps. On a climbing turn the inside of the lane has
a shorter run for the same rise. A single diagonal across a 3.21 m strip
forces the inside and outside grades onto two large flat triangles. The
height error repeats between stations, changing the contact loads.

The editor subdivides each asphalt band across its width at startup. It
estimates the error from the difference in horizontal run and the rise,
targets 0.12 mm per strip and caps the count at 192. Each row takes the
larger count required by its neighbors. Adjacent rows connect in order of
lateral offset with shared vertices. The same triangles drive the render
mesh, support traces, tire samples and crash queries. Ground face indices
remain stable for planting. This calculation assumes an unbanked survey.
Future banked roads need a reference surface including the intended crossfall.

The regression samples 12 offsets midway through all 5,062 spans. It checks
height against the interpolated survey with a maximum tolerance of 0.25 mm
and a separate 0.01° limit per centimeter on the signed pitch sweeps.
The largest sampled error fell from 8.733 to 0.118 mm on both landscapes.

### Blended terrain with tire-span pitch in both runs

Normal playback at 1280 × 720, same eight rolling entries as above. These
are peaks between rendered frames after the first 0.2 s. The load column
gives RMS changes between consecutive front wheel loads over steps 24–198
at 120 Hz. Smaller changes indicate less repeated suspension excitation.

| Section | Helmet pitch, °/frame | Relative eye height, mm/frame | Load change, N |
| --- | ---: | ---: | ---: |
| Notch uphill | 0.2055 → 0.0253 | 4.129 → 0.382 | 106.47 → 4.43 |
| Summit downhill | 0.0924 → 0.0105 | 1.682 → 0.169 | 55.82 → 1.84 |
| 3,611 m downhill | 0.0294 → 0.0143 | 1.140 → 0.970 | 9.84 → 3.18 |
| 4,444.5 m uphill | 0.0236 → 0.0260 | 1.119 → 1.101 | 5.37 → 5.62 |

Peak pitch rose slightly at 4,444.5 m. Across the eight windows, frame
interval p95 was 17.39 → 17.10 ms and the maximum was 20.79 → 24.20 ms.
The deck grew from 101,240 to 162,778 triangles. These short runs cannot
establish sustained performance or personal comfort.

## Why the roadsides looked excavated

The original terrain forced much of the elevation difference into the first
1.10 m beyond the gravel. The supplied candidate keeps the shoulder edge
and continues its shallow outward fall briefly, with a smooth return to
native ground over a variable 5.6–9 m width. The authoring process protects
barriers, terminals, tight curvature and adjacent passes, then reclassifies
affected ground triangles. It operates offline. No road smoothing runs in game.

The independent mesh comparison found 12,310 changed ground vertices, at most
13.225 m from center, and 7,631 rock faces reclassified as grass. All 5,063
stations, 55,693 paved and gravel vertices, XY coordinates, triangle indices,
33 structural runs and 588 outer boundary edges matched. Of 6,964 unprotected
side samples, the median absolute rise fell from 0.916 to 0.264 m. The count
over 1.10 m fell from 2,446 to 224.

| Station facing uphill | Relief 1.10 m beyond gravel, original → blend |
| --- | --- |
| 1,754.80 m right | +2.807 → +0.675 m |
| 4,444.50 m left | +2.873 → +0.691 m |
| 4,506.49 m left and right | +1.013 → +0.243 m and −2.294 → −0.611 m |
| 1,951 m left and 2,639 m right | +5.252 m and +4.814 m, unchanged |

Rendering, tire contact, rigid-body ground queries and structures share the
selected mesh. Rescattering directly from its new material mask would shift
the random stream. The editor reads the old face eligibility once and uses
the selected surface for root height and tuft orientation. Both landscapes
produced ordered XY/size checksum `D21DA2DD` for 36,447 trees and 28,569
understory placements, with zero mismatched roots. This depends on identical
ground face ordering. It is specific to this pair of files.

## Smallest reusable approach

1. Freeze surveyed station, grade, crossfall and lane edges. Generate the
   rendered mesh and collision inputs from one deck. Keep the surface
   query independent of the actor's pitch solver. Test both travel signs,
   centimeter sweeps across diagonals, rolling cameras, missing support,
   recovery, real steps, wheel lift and landings.
2. Derive a protected mask from **all** road footprints, switchbacks, walls,
   drainage, intentional cliffs and scenic openings. Protect vertically
   separated roads by layer. Blend only free ground. Taper along station as
   well as across it. Validate each structure's envelope after grading.
3. At junctions, solve one shared apron before grading its perimeter. Test
   every incoming and outgoing lane, diagonal crossings and brake/turn
   combinations. Check signed patch continuity and reject jumps to an
   overhead or neighboring deck.
4. Give planting sites stable world-space identities and project accepted
   roots onto the final surface. Check the same helmet sightlines in both
   directions. Keep exposed rock where the engineered protections demand it.
5. For future streaming, bake overlapping margins wider than the grading
   influence and probe reach. Share exact border vertices and deterministic
   ownership of cross-tile objects. Load render and collision together before
   entry, retain neighboring support through recovery and test tile crossings
   in both directions under delayed loads.

Network grading, junction authoring and streaming are future map work.
Revisit on a multi-road tile with surveyed junctions and a two-tile fixture.
Require matching border samples, unchanged protected alignments, continuous
reachable support and no duplicate structures before extending the rollout.
