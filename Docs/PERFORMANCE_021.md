# Performance 02.1 | Moving tree shadows

> **Recording retirement.** Workflow 02.1 closed this historical investigation for storage purposes. The 49 raw sequences, four diagnostic luma extracts and 12 encoded playback studies were retired. The local study links now show static summaries. Pose tables, timing and scoring data, representative frames, capture tools and playable builds remain. Use the recorded settings below with fresh run names if the issue returns. This decision does not certify that flicker is resolved. See the [retirement report](WORKFLOW_021.md).

## Rider follow-up F | Dusk on the return to Paddles & Bait

Tyler reported pulsing while rolling past the woods in E. F is a local comparison. In `Saved/Performance021/Ride`, use `Park F - Paddles 7.15 PM.lnk` and roll at roughly 6 mph watching the left canopy, then stop. Use `F - Dusk.lnk` for the regular 18:00 start. Return to E by omitting `-Dusk021` from the F flags or using the previous E ride. Open `Saved/Performance021/PulseDusk.html` for the E/F stills and metrics. The two ten-second runs match on every logged camera and sun pose.

In moving deep shade E could reject history on one mismatched leaf depth or vary its correction strongly over a few display codes. F allows two nearby agreeing depths to support a missed sample, then steadies small variations below 0.085 display luma, tapering to E by 0.165. This applies to all dark distant surfaces. Large changes and fast movement still reject history. The stationary filter, cockpit exclusion, moving sun, headlight, vegetation and handling are unchanged.

Win64 Development Editor, 1080p. The 60 Hz diagnostic drive used E plus `-AfterDarkHour=19.24666667 -P021Start=-63 -P021At=108 -P021Capture -P021Top=45 -P021Left=0 -SaddleCheck -MapCDrive -MapCRoute=11 -MapCReal -VergeSettle -PaceClock -PaceSingle -VergeRoad=-63 -VergeFrom=108 -P021Slow`. Captures start at 19:16. Holding E's sun direction at the first sample with `-CountyTest -P2Hold -P021HoldHour=19.26666667` barely changed the result. Other lighting still follows the clock.

| Separation each side of a sample | E | E held sun | F |
|---|---:|---:|---:|
| 100 ms | 0.3160 | 0.3135 | 0.1997 |
| 200 ms | 0.3891 | 0.3877 | 0.3206 |
| 267 ms | 0.4180 | 0.4226 | 0.3735 |

Values are RMS brightness reversals in 8-bit luma units across over 5,100 matched dark 17×17 patches per row. Local tracking uses E's patch offsets for all three runs and measures the smaller excursion on either side of a peak or trough, zero otherwise. Tracking from F instead preserved the direction of the result. This measures local fluctuation, including some parallax. Broad fixed-screen variation did **not** improve (0.232 to 0.239 after removing a half-second running mean). Near foliage horizontal contrast fell from 1.57 to 1.39. Check for softer leaves and trailing trunks. At the earlier 18:37 bend shaded-crown adjacent reversals fell from 0.0754% to 0.0576%, road gradient 1.0051 to 1.0047.

One warmed running-cycle pass starting 18:00 with live mirrors, local engine recording, no capture and 10,557 replacements, zero fallbacks. FC-0022 from 70 m, 90 m and Farm Lane averaged 81.69 / 78.42 / 92.82 FPS with p99 18.22 / 16.39 / 14.45 ms. No dropped steps or frames over 33.3 ms after warmup. E previously averaged 86.20 / 86.11 / 94.38. First leg exceeds 16.67 ms at p99. No claim of identical cost or complete pulse removal. Tyler to compare slow rolling and stop/start at dusk before adoption. If broad pulsing persists, isolate camera motion and indirect lighting on this same route before increasing smoothing.

## Rider follow-up E | Moving shade

D stopped using its history the instant the view moved. Tyler saw shaded crowns flash again while riding slowly, especially around 18:37. The new local E option adds `-Travel021` to D. Use `Ride/Park E - Wooded bend 6.37 PM.lnk` to approach the shaded trees on the right, or `Ride/E - Moving shade.lnk` for the usual departure. Return to D for the previous behavior. No change to the headlight, orbit, route or handling.

E uses current depth and the two camera transforms to find the previous screen position of each visible point. It checks the previous depth, clamps old colour to the current neighbourhood and rejects large changes, uncovered surfaces and fast motion. At seven pixels per frame it uses the current image alone. The stationary path stays in place. The extra half-float depth history is about 4 MiB per 1080p image. A first attempt requested history before the render pass produced it. Moving extraction after the producing pass resolved the startup assertion. The first running version softened pavement grain. The final shader reduces temporal correction for small colour differences, bringing pavement horizontal contrast from 0.84 to 1.01 versus 1.05 in D.

Open `Saved/Performance021/TravelCreep.html` for stills from the moving comparison. Each pair uses 600 consecutive frames with matching recorded camera and solar poses, a fixed 60 Hz simulation and a powered route 11 approach. FC-0022 station 45 m approximates the pictured bend. Use `-P021Capture -P021Start=22 -P021At=45 -P021Top=60 -AfterDarkHour=18.6 -SaddleCheck -MapCDrive -MapCRoute=11 -MapCReal -VergeSettle -PaceClock -PaceSingle -VergeRoad=22 -VergeFrom=45 -P021Slow` in the existing check harness. Add `-P021High` for high beam. Omit the slow flag and begin at 25 m for the faster view. The slow flag sets only the diagnostic driver's target. Logged camera travel averaged 6.44 and 15.01 mph respectively.

| Adjacent reversals in a fixed screen patch | D | E |
|---|---:|---:|
| Slow, low beam, shaded crown | 1.3716% | 0.0754% |
| Slow, high beam, same patch | 1.2221% | 0.0670% |
| Slow, low beam, wider tree patch | 1.7264% | 0.2554% |
| Faster, wider tree patch | 3.6522% | 1.8005% |
| Parked 18:02 crest tree | 0.0043% | 0.0043% |

In the slow low-beam patch (60 × 72 at 548,136 within the crop), peak mean pulse fell from 1.626 to 0.291 luma codes, with 95th–5th percentile contrast 46 in both. At six-frame spacing reversals fell from 10.76% to 6.78%. Real movement across fixed screen pixels also contributes to these counts. The headlight raised shaded mean brightness from 28.08 to 29.63 on D. High beam from this path only partially suppressed the effect, so this does not prove the cause of Tyler's aim-dependent observation. The filter assumes static geometry. Check for residual shimmer and trails on moving leaves, quick glances, nearby trunks and brake-to-stop transitions before adopting E.

The focused `MTravelE3B` pass used the existing 18:00 route 11 command with captures off, both mirrors live and 10,557 replacements. Wooded 70 m / 90 m and Farm Lane measured 86.20 / 86.11 / 94.38 FPS after warmup. P99 was 14.93 / 14.75 / 14.32 ms, worst 15.79 / 15.92 / 17.97 ms. No frames over 33.3 ms or dropped steps, 11,373 checks passed. Mirror rates were 29.90 / 29.97 / 29.97 Hz. This single run is a budget check. It does not establish a speedup. Win64 Development Editor built in four final actions. All six moving clips checked for camera, solar and frame continuity. Parked crest reversals matched D. Both E shortcuts passed launch-argument verification. No new full regression matrix, packaged build, fixed-light survey or controller ride by the developer.

## Rider follow-up D | Stationary view

Tyler still saw the flashes on C. The personal session logged the correct 18:02 return hill, 162 m, two cascades and exponent 10.5. Changing the split alone was insufficient. D keeps C and adds `-Steady021` to isolate one change. Use `Ride/Park D - Return hill.lnk` or `Ride/D - Steady.lnk` under `Saved/Performance021`. Open `SteadyCrest.html` for the C/D summary. Use C for the prior behavior.

For the rotating sun at 100% TAA, the main stationary view keeps a short per-pixel color history after tonemapping. It tracks sustained changes faster than single flashes. It samples no neighboring pixels. Depth excludes the nearest 2.5 m including the cockpit. This operates on the distant image, so wind motion and lighting changes can also soften briefly. The characteristic response is 125 ms, dropping to 28 ms for sustained large changes. A change in the unjittered camera transform or projection, a cut or a missed frame drops history. Riding, looking around and engine vibration that moves the helmet can therefore still show C's shimmer. Fixed lighting, title, mirrors, other scales and TSR bypass the effect. No changes to the solar clock, shadow casters or motorcycle.

The dedicated CountyShade module registers its global shader at PostConfigInit, before the game module can load. The first trial failed during shader registration because a module of type Editor loads too late under `-game`. Runtime with an Editor target allowlist fixes that load order while limiting this experiment to the Editor target. The view extension lives with the active graphics scene. Built MotorcycleSimulatorEditor Win64 Development (seven final actions, pre-existing toolchain and Fab dependency warnings).

Matched 600-frame windows, same masks and thresholds as C below, using `-P021Top=115`. Values are percent of tested pixel windows at each spacing, not a subjective score.

| Mask | Adjacent C → D | Six frames C → D | 95th–5th percentile contrast C → D |
|---|---|---|---|
| Crest tree 18:02 | 1.1656 → 0.0043 | 4.7360 → 0.2650 | 54 → 52 |
| Crest gap | 0.4632 → 0.0017 | 2.2186 → 0.1087 | 48 → 48 |
| Rentals gap 18:55 | 1.4899 → 0.0038 | 5.5665 → 0.0633 | 46 → 45 |
| Rentals tree | 0.7204 → 0.0012 | 2.6845 → 0.0173 | 57 → 57 |
| Outfitter crown 12:23 | 0.1617 → 0.0019 | 2.9276 → 0.1044 | 114 → 113 |

Separate offscreen real-time helmet check `FreeD2B` used no lock or forced step. Camera stayed still over 600 consecutive samples while sun yaw moved 161.479° to 162.110° in 6.34 seconds. Crest tree adjacent reversals were 0.0015%. The D2B run labels refer to the B launch profile with both C and D switches. Check the transition from stopped to moving and back in a personal ride before adoption.

The focused moving run `MShadeD2B` logged history release on view change. With captures off at 18:00, route 11 wooded starts and Farm Lane averaged 83.76 / 82.98 / 92.09 FPS after warmup. P99 was 15.96 / 15.66 / 14.74 ms, worst 24.34 / 18.07 / 18.30 ms. No frames over 33.3 ms or dropped steps. Mirrors measured 30.03 / 29.97 / 29.98 Hz. Verified 10,557 replacements, zero fallbacks, local engine recording, 10,971 checks with no failures. No repeat of the full A/B matrix, dedicated mirror delivery, fixed-light comparison or physical controller test for D. Tyler reported a large initial visual improvement. The local D shortcuts were checked in verify mode. No adoption decision.

## Original A/B scope

Tyler reviews this local Development Editor experiment. Branch `codex/performance-02-1` starts at `4e8d10e` (Performance 02, tested code `fb6b31c`). Instrumentation is at `abe7dcb` and the tested change at `2610b19`. Phase 4.2 maintenance only. At the rider's eye keep the fine bands of sunlight in motion. Protect the outfitter's approach and canopy without changing plantings, access or district boundaries. No adoption decision or roadmap change.

## Ride and rollback

The local `Saved/Performance021/Ride` folder contains A (the old Performance 02 **B**) and B (the same ride with `-Performance021`). Both use a new private profile copy per launch, the manual MT-07 and the V06, Lighting 01, Performance 01 and Performance 02 options. The previous launcher, seed and saves remain separate. Neither free ride includes diagnostic overrides. Exit and choose A, or remove the new switch to roll back. The original Performance 02 B shortcut also works. No project defaults, assets or engine installation changes.

Open `Saved/Performance021/Review.html` for matched frames, poses and archived results. The separate **Park A/B - Return hill** shortcuts start facing back on FC-0022 at 162 m. **Park - Moving shade** starts B outbound at 108 m. Wait without pausing, compare the slivers of light in the middle distance, cross the crest, then toggle the day cycle off in pause and resume. Check head movement, turns and both rear panes. Final visual judgment and physical controller response are Tyler's.

## What changed and why

A revealed fine edge sparkle with solar motion even after locking the helmet. Direction changed each frame while other atmosphere updates came about every nine simulated frames. Starting the capture at the exact 18:00 angle (161° yaw), moving A gave 1.0856% far reversals versus 0.2431% with direction alone held. The clock kept running in both. The nearby evenly shaded reference remained quiet. The still-foliage test left 1.6309% versus 1.6839% normally. It suppressed instanced world-position offset where supported, and did not establish which individual leaves animated. These results implicate sampling of moving shadows. They do not isolate a specific GPU instruction.

* `CountyGraphics.cpp` moves the nominal first split from about 22 to 32 m on the running cycle only. Same two conventional cascades, 2048 setting and 512 m reach. The distribution exponent changes from 22 to 15. Nothing steps the sun, changes exposure, alters wind or filters the complete frame.
* `PerfTreeShadows.inl` and `Vegetation05.inl` use minimum LOD 3 instead of 2 only for eligible hidden stem shadow proxies in cycle mode. Visible trees, crowns and oak leaf shading are unchanged. This is for timing margin. The split alone reduced the outbound far rate to 0.3704%, stem-only gave 2.0873%. B combines them. The pause test logged 1,284 proxy changes back to LOD 2 and exponent 22 for fixed light, then 3 and 15 on resuming the cycle.
* Restoring detailed casters lowered far reversals to 0.5615% but lost fine contrast in the trial. Virtual maps yielded 0.4009% far and worsened near to 0.4248%. The proposed combined trunk 3 and oak 4 experiment worsened far reversals to 3.5357%. A third cascade and the 2304 trial separately missed timing targets. None are active in the final shortcuts.
* Original-binary moving sanity check gave 82.13, 81.74 and 89.12 FPS, with Farm Lane p99 16.99 ms. Test variability matters. The fresh interleaved A control is used below.

## Image evidence

`P021Park.inl` saves a native 960 × 360 crop at (480,220) after common warmup via bounded asynchronous GPU readbacks. The 10-bit display path converts to 8-bit BGRA. Each of 28 final sequences has 600 consecutive frame IDs, zero missing samples and a pose/clock CSV. The matched pairs use a 1/60 s step for ten simulated seconds. The additional unpaused normal-speed pair ran at 87.73 and 89.16 samples/s with readbacks and different clock spans. It is corroboration only. The locked outbound yaw advanced from 161.298° to 162.292° in both arms. Clock progression matched one in-world hour per 150 simulated seconds. Failed early readbacks and dispatcher conflicts were corrected before the final series.

A reversal requires at least four luma levels up and down or down and up in three consecutive samples. Rates below are percentages of pixel intervals in each fixed far patch. Patches include some shoulder. Natural leaf gaps can also reverse. The figures quantify instability, not a perceptual pass.

| View | A % | B % |
|---|---:|---:|
| FC-0022 return 162 m | 3.7439 | 0.1573 |
| FC-0022 outbound 108 m | 1.6839 | 0.3924 |
| Outbound helmet unlocked | 1.6858 | 0.3933 |
| Unpaused at native rate | 0.8181 | 0.3030 |
| Cycling noon | 0.8734 | 0.5558 |
| FC-0063 58 m | 1.1315 | 0.8051 |
| Farm Lane 143 m | 0.0136 | 0.0091 |
| Fixed Golden Hour | 0.3000 | 0.3003 |
| Fixed day | 0.0856 | 0.0828 |

On the return hill the affected area fell from 63.94% to 10.82%, peak patch-wide pulse from 2.529 to 0.509 levels and contrast stayed at 16 (95th minus 5th percentile). Outbound affected area fell from 30.24% to 13.71%. Near outbound streaks remain visible but slightly softer, with contrast 17 to 15 and mean luma 53.39 to 53.14. Verge reversals there went from 0.0408% to 0.0365%. Farm verge rose slightly from 0.0891% to 0.0911%. Fixed-mode mean absolute RGB differences were 0.024 and 0.051 levels out of 255 for Golden Hour and daylight respectively. Visually close, not byte-identical.

Reviewed bidirectional helmet sequences, flagged frames and daylight, dawn, dusk, night and headlight views. The sampled rides show continuous bands and no obvious new pop. Browser playback depends on the display. No claim of eliminating every shimmer. The pose data, masks, adjacent peak samples, clock, rapid reversal rates at multiple lags and live checks are indexed locally in `ShadowScores.csv`, `Parity.csv`, `optic-readme.md` and `Review.html`. Use frame percentages for the live comparison because its samples are uneven.

## Reproduction and timing

UE 5.9, Win64 Development Editor game, Ryzen 7 5700G, RTX 3070 8 GB, 32 GB, native 1920 × 1080 DX12, TAA 100%, uncapped, VSync off and live 30 Hz mirrors. Built using `Build.bat MotorcycleSimulatorEditor Win64 Development -Project=<absolute-uproject> -WaitMutex`. Final incremental build succeeded with four actions and warnings about non-preferred MSVC and the Fab ToolsetRegistry dependency. DLL SHA-256 `B1871D1086AB5948D3F21EBA79FC57E4C4582C338F8D6AB26B22F06619C1F7CA`. No packaged build, full unrelated regression suite or physical validation.

Use the prior B launcher flags. For parked development captures add `-CountyTest -P021Start=-22 -P021At=162 -P021Capture -P021Lock` and cycling `-AfterDarkHour=18`. Omit the lock for the normal helmet. For real-time parked capture use `-P021Live` instead of the test harness and lock. For clean offscreen timing use `-CountyTest -SaddleCheck -MapCDrive -MapCRoute=11 -VergeSettle -LightingPace -PaceMetrics -MapCReal` with exactly one of `-AfterDarkHour=18`, `-GoldenHour` or `-CountyDaylight`. No readbacks or event tracing during scored runs. One process per launch, AB then BA then AB per mode, both FC-0022 starts and Farm Lane. Each segment gets one five-second exclusion. Step loss includes warmup. Use `-PaceClock` for routes 3 and 4, `-PaceFast` separately and `-P2Soak` on route 3. Local `tests.log`, `Progress.md`, run-name pointers and each profile's `Review.txt`, `run.log` and `Saved` directory document the inputs and preserved measurements.

All 27 B segments passed ≥60 FPS, p99 ≤16.67 ms, zero frames over 33.3 ms and zero lost steps. All 27 A segments also met those limits. Averages of segment FPS and maximum segment p99 follow.

| Mode | 70 m FPS A/B | 90 m FPS A/B | Farm FPS A/B | Worst p99 ms A/B |
|---|---:|---:|---:|---:|
| Cycling 18:00 | 82.05 / 83.28 | 81.23 / 82.39 | 90.94 / 91.67 | 16.201 / 15.876 |
| Golden | 81.70 / 81.86 | 80.68 / 80.83 | 90.10 / 90.63 | 16.104 / 16.183 |
| Day | 80.43 / 80.57 | 80.75 / 80.97 | 91.25 / 91.52 | 16.590 / 16.596 |

A/B means 84.35 / 84.86 FPS. Worst individual frames 18.35 / 19.99 ms. Both recorded 40 frames above 16.67 ms, so the percentile result permits occasional misses. Tightest B headroom only 0.074 ms. GPU and render averages across segment medians were 10.44 / 10.32 and 11.00 / 10.98 ms respectively. B peak process reading 4,507 MiB, sampled device memory 2,780 MiB. One PC, no guarantee under other workloads.

| Continuous ride | A FPS / p99 ms | B FPS / p99 ms | B peak ms |
|---|---:|---:|---:|
| Evening 3 | 101.44 / 16.22 | 102.71 / 15.72 | 28.88 |
| Night 4 | 114.27 / 12.36 | 114.26 / 12.88 | 25.46 |
| Three circuits, 1269.89 s | Not repeated | 112.86 / 14.98 | 22.94 |

All completed without lost simulation steps or warmed frames over 33.3 ms. No B leg missed on completed rides. B endurance peak sampled device usage was 2,742 MiB, up 73 MiB at the end relative to start. This single run cannot exclude longer-term drift. V06 logged all 10,557 conversions, no fallback and the Lighting 01 oak parent. The fullscreen scripted input runs loaded the recorded engine, swept roughly ±40° and applied brakes. B median sample-to-submission by segment was 8.45–9.63 ms, with one unmatched boundary frame per segment and no lost steps. This checks the software path, not audible quality or display latency.

## Paddles & Bait

FC-0063 evening p99 by signed leg, in ms, retaining the original 2.25 m driving tolerance.

| Section | A | B |
|---|---:|---:|
| 5 outbound | 17.056 | 16.237 |
| 6 inbound | 16.903 | 16.395 |
| 8 partial return | 16.798 | 16.328 |

The full evening A had 121 of 126 late frames on these legs two frames after a rear request. B had 16 of 18. In isolated tests suppressing rear updates after a valid image dropped outbound/return p99 from 16.85/16.82 to 12.11/11.75 ms. The rear pass contributes work. That experiment does not identify a subpass or explain a 346 ms stall. Both ride versions keep the full rear pass. The two clean fast B attempts also stayed within 16.535 ms on the measured landing legs. They failed **later** on another road.

**Original stall unresolved.** No repeat of 346.245 ms with 33 lost steps or the second 41.50 ms interruption. Four clean fast route 3 attempts (AB then BA) gave eight signed station crossings before the downstream failures. Two ordinary evening rides gave four more and three B endurance circuits gave six. Across 18 crossings the peak in 123–133 m was 18.8313 ms with no lost steps. A crossing requires adjacent station samples straddling 128 m with a nonzero step under 2 m. This avoids counting apron station resets or the short return as extra passes. These are repeated visits on a warmed machine, not independent cold boots.

An additional fast B run, `Visit3B`, used `-P021Events` and is **diagnostic only** in the local tables. `P021Events.inl` retains a 32-frame history and 24 trailing frames around lost steps, stalls or proximity to station 128. The two instrumented passes yielded 872 rows, no overflow, maximum 16.283 ms wall, maximum 2.15 ms measured game work, no GC, no lost steps and both wheel contacts throughout. Streaming removed instances in the window. There was no coincident stall. The per-thread counters are sampled, not a synchronized execution trace. If the hitch returns, use the buffered frame IDs to guide a single focused trace, then repeat without tracing. Require a matching event before attributing a cause.

**Fast probes remain incomplete.** Four clean route 3 attempts plus the diagnostic stopped on FC-0021 near 362 m with 2.252–2.272 m error. Five route 4 attempts including the repeat stopped on FC-0201 near 233 m at 2.251–2.257 m. One other route 4 A attempt failed the powered contact check on the first frame at FC-0019, zero speed and offset. Retained in `Night2A`. The startup failure did not recur on the repeat. No physics, control or test tolerance changes. Before relying on these as complete high-speed regressions, isolate first-step ordering and automated tracking on those two bends and require clean completion at the current tolerance.

## Mirror delivery and limitations

Separate `-P2Delivery` traces checked per-pane image changes, left and right binding, intervening submitted frames and request correspondence. Both panes stayed at 576 × 176, 70° FOV and 360 m reach with shadows. No binding, mismatch or missing-read flags. Rates below are measured per pane. Age is at submission, not scanout.

| Wooded start | Fresh Hz A / B | p95 age ms A / B | Gap deviation ms A / B | Worst gap ms A / B |
|---|---:|---:|---:|---:|
| 70 m | 30.01 / 29.97 | 38.23 / 36.79 | 5.23 / 4.87 | 41.63 / 38.78 |
| 90 m | 30.02 / 30.04 | 38.98 / 37.80 | 5.88 / 4.78 | 41.66 / 39.92 |

B compares favorably to the old wooded reference of 38–39 ms p95 and 40.11 ms worst gap. Farm Lane worst was 42.44 / 42.71 ms. At FC-0063 B showed one 50.57 ms gap at 57.47 m around a 28.39 ms frame (28.41 ms render counter, both panes in sync). A peaked at 42.32 ms there. Reversing run order gave 41.31 ms B and 39.17 ms A, B p95 age 38.20 ms versus A 40.43 ms. Inbound B peaked at 39.22 ms. No consistent added lag observed, no guarantee against isolated gaps. B rate switches measured 9.85, 14.80, 20.06 and 29.88 Hz. The unpaused settings stress remains separate with a 58.83 ms B frame. Ordinary cycling uses no settings churn. No rear scheduler, reflection or dusk fill changes.

See local `Timing.html` and `Score*.csv` for per-leg results, individual timing windows, mirror freshness, control markers, hardware readings and incomplete attempts. The matrix verdict covers only the 54 primary segments. The instrumentation, launchers and private data have different scopes. Only the project-side code and this note are versioned.

## Follow-up | Canopy C, partial improvement

Tyler's three parked views highlighted foliage above the original pavement masks. The extra local C ride adds `-Canopy021` to B. While the clock runs it moves the nominal first directional shadow split from 32 to 44.5 m (exponent 10.5), retaining two maps, the 2048 setting and 512 m reach. A third map missed the timing target in a trial. Fixed light, orbit, wind, anti-aliasing and the mirror scheduler retain B's settings. Use B to roll back. Keep C optional pending review.

The same Win64 Development Editor configuration recorded 600 consecutive frames per side per stop with `-P021Top=115` and a locked camera. The original generator checked camera, clock and sun matches before assembling the clips. The local `Review.html` links the three static Leaves summaries. The two outer stops approximate the reported views. Values below are the percent of pixel windows reversing by at least four luma codes on both steps. This is sensitive to real motion too.

| Stop and mask | Signed road / station m | Adjacent frames B → C | Six-frame spacing B → C |
|---|---|---|---|
| Return hill 18:02, tree | −22 / 162 | 2.384 → 1.166 | 7.857 → 4.736 |
| Same, gap | −22 / 162 | 1.363 → 0.463 | 5.124 → 2.219 |
| Paddles & Bait 12:23, crown | −63 / 50 | 0.196 → 0.162 | 1.748 → 2.928 |
| Rentals 18:55, gap | +22 / 142 | 1.520 → 1.490 | 5.701 → 5.567 |
| Same, tree | +22 / 142 | 0.719 → 0.720 | 2.685 → 2.685 |

Return hill crown contrast (95th minus 5th percentile) rose from 50 to 54 codes and the gap from 46 to 48. At noon the crown dropped from 122 to 114 with more slow variation. At rentals disabling directional cascades for diagnosis cut adjacent gap reversals to 0.419%, but raised mean luma from 19 to 52. Removing contact shadows or volumetric fog independently had little effect. No diagnostic overrides ship in C. The residual issue remains open. A next investigation should hold only the light direction at the exact dusk angle and isolate shadow casters against matched brightness before considering another global split change.

Focused C check `MLeafFinalB` used B plus the C switch and the 18:00 route 11 command above. Wooded starts and Farm Lane averaged 84.01 / 83.01 / 92.02 FPS with p99 15.59 / 15.92 / 14.73 ms, worst 16.82 / 17.44 / 19.56 ms, no frames over 33.3 ms and zero dropped steps. Both mirrors active, 10,557 conversions, 11,076 checks passed. The earlier full matrix and delivery traces apply to A/B only. C remains subject to a personal ride.
