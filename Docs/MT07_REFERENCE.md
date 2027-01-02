# Reference motorcycle · 2019 Yamaha MT-07

Use the director's **stock, full-power, US-market six-speed manual** as the performance reference. The revised configuration, `mt07-us-2019-v2`, powers [the neutral test](RIDE_GUIDE.md#try-the-engine-in-neutral). The assisted MT-07 ride uses this map and the stock reductions below. [LegacyRide.cmd](../Tools/Presets/LegacyRide.cmd) preserves the former acceleration model.

## Engine evidence

| Quantity | Evidence | Simulator decision |
| --- | --- | --- |
| 689 cc twin, 68.0 N·m (50.2 lb-ft) at 6,500 RPM and 55.0 kW (73.8 hp) at 9,000 RPM | [Yamaha 2019 full-power European specification, p. 4](https://cdn2.yamaha-motor.eu/prod/product-assets/2019/MT07/Factsheets/2019-MT07_en.pdf#page=4). [US review](https://gorollick.com/articles/consumer/2019-yamaha-mt-07-review-and-test-ride/) reports similar rounded ratings. | Use these two points as provisional net crank output for the US model. A US-specific full-load curve and ECU calibration remain unknown. At 9,000 RPM the torque is 55,000 W divided by shaft speed in rad/s, about 58.36 N·m. |
| Warm idle 1,250–1,450 RPM with coolant at 85–105 °C | [Service manual, idling condition](https://www.scribd.com/document/776549316/MT07-18-20). [Parts catalog](https://www.revzilla.com/motorcycle/yamaha-service-manual-mt-07-2018-2020) lists LIT-11616-31-60 for 2018–20. | Choose the midpoint of 1,350 RPM. Assume warm operation and use an artificial idle controller. |
| Tachometer red zone begins at 10,000 RPM | [US MT07K/MT07KC owner's manual, p. 4-5](https://library.ymcapps.net/library/om/contents/pdf/10/B4C-28199-11_02.pdf#page=23) | Use that boundary for the simulated cut and 9,800 RPM for recovery (9,900 RPM with a locked manual clutch). Actual ECU thresholds, delay and cut pattern remain unknown. |

[EngineModel.cpp](../Source/MotorcycleSimulator/EngineModel.cpp) interpolates a provisional torque curve. All other knots, part-throttle response, drag and effective inertia are estimates. The [physics specification](PHYSICS_SPEC.md) defines loss accounting. The [software tests](TEST_PLAN.md#mechanical-simulation) guard both peaks and measure response separately for a recorded roll-on and a simulated W press. The W result includes the keyboard ramp. Neither time is a measured Yamaha specification.

## Road model inputs

- **M05** — Use 183 kg (403 lb) curb mass from the [US owner's manual, specifications](https://library.ymcapps.net/library/om/contents/pdf/10/B4C-28199-11_02.pdf#page=93). Track rider, gear and payload separately. Record effective rolling circumference, wheel inertia, driveline losses, grade, aerodynamic drag and rolling resistance before comparing acceleration.
- **M06** — Use the six US gear reductions in order, 37/13, 34/16, 31/19, 26/20, 24/22 and 27/28. See the [US manual mirror, specifications](https://www.notice-facile.com/en/manual/2342797/yamaha%2Bmt07k). Use primary 77/40 and final 43/16 from the [service transmission data](https://www.scribd.com/document/776549316/MT07-18-20). With locked clutch and no tire slip, wheel RPM equals engine RPM divided by the product of all three reductions. Check each gear before comparing road speed.
- **M08** — Compare steady RPM versus mph first, then in-gear roll-on and coast times under matched conditions. Keep rear-wheel measurements separate from engine ratings. [Rider's 2018 test](https://ridermagazine.com/2018-yamaha-mt-07-road-test-review/) reports about 69 hp and 48 lb-ft at the rear wheel. Use this adjacent model year only as a plausibility check.

The [2019 Yamaha specification](https://cdn2.yamaha-motor.eu/prod/product-assets/2019/MT07/Factsheets/2019-MT07_en.pdf#page=4) lists 1,400 mm wheelbase and 120/70 ZR17 front and 180/55 ZR17 rear tires. Nominal unloaded rear radius is 0.315 m from the sidewall and rim dimensions. Use 0.31 m for estimated rolling radius until measured. The [assisted preview](PHYSICS_SPEC.md#assisted-mt-07-ride) does not validate road performance.

## Engine sound

[Yamaha's MT-07 ABS description](https://global.yamaha-motor.com/news/2015/1028/tms-03.html) identifies a 270° crank. EngineVoice uses a provisional 270°/450° pulse pattern over two turns. The synthesis uses original resonances and noise. The rider's separate phone recording supplies optional private startup, idle and shutdown layers in the [shared voice](ARCHITECTURE.md#manual-drivetrain-and-audio). The loop speed is estimated by waveform repetition. Neither absolute level nor exhaust spectrum has been calibrated.

The rider's short aftermarket-exhaust cold-start reference guided the bass and transient balance. In several near-idle windows the recording showed prominent components around 65–80 and 140–190 Hz. Throttle blips added substantial upper-midrange energy. These observations inform the sound design only. Microphone response, gain processing, RPM, load and exhaust details are uncontrolled. The supplied clip and dash images stay outside the repository. The stock performance targets are unchanged.

## Evidence needed to improve feel

Track each build's response to throttle onset, release and load separately. For neutral calibration seek synchronized throttle and RPM data from comparable stock, warmed machines, including starting speed, clutch position, time base and instrument lag. For road comparisons add gear, speed, load and conditions. Define tolerances before tuning, reserve independent traces for verification and publish residual errors. Rider feedback can guide adjustments while these measurements are unavailable. Record a new configuration ID when parameter changes affect the trace.
