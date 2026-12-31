# Motion 01 · local rendering study

Reviewer Tyler. Baseline 3eec5f6, Valley Life 02 with the combined Saddle Gap map. Development editor game only. No change to collision, placement, personal files, physics, mirrors, asset quality or global configuration.

## Rider view

With -Motion01 and the existing -Travel021, CountyShade corrects main-view disocclusions in native TAA. It keeps the current HDR input and matches it to the same renderer frame and graph, then resolves after TAA before tonemapping. The compute pass runs on the native half-float history only where typed read/write is supported. Each invocation owns only its output pixel. All neighborhood samples come from separate read-only color and depth. No new persistent render target or full-screen history copy.

The camera uses the double-precision transform pair already composed in CountyShade. An old depth appreciably nearer than the predicted depth of a current pixel means the previous color may have belonged to a different surface. Require both a relative separation and sufficient screen motion including the old occluder's parallax. Fade corrections in over 3–12 m/s of camera travel. Use current coverage compensated for TAA jitter. Preserve the alpha payload, foreground within 145 cm and its immediate silhouette. Temper correction in a mixed-depth footprint. Preserve the existing shading history, AO and peripheral effects. Other AA methods, reconstructed views, rear capture, pauses, cuts, invalid or missing depth, blur-enabled and mismatched frames bypass the correction.

The launcher also applies its existing disabled Lumen reflection and diffuse GI choices at initialization, before the first scene render, via process-local engine options. Do not change editor defaults. This avoids creating surface-cache work for lighting methods the actual ride does not use. Both existing commands remain present. No quality, FPS or presentation settings change.

## Checks

- Use the private control and candidate launch profiles. Keep the normal 60 FPS cap and both mirrors. Check edges outside both housings, stems, trees against distant slopes and the lateral wake of near poles at FC-0072 +1441. Compare the sunrise or dusk ridge, crop edge, slow and parked cockpit.
- The guarded development runner uses CountyTest. MotionSpeeds pairs with ExpansionStops and LightViews for a fixed 60 Hz helmet replay. It can capture 24 consecutive native BGRA frames per stop. With MotionVariants, test modes change TAA, history weight or periphery. MotionPair aligns rear submissions to alternate rendered frames only for the replay. Stages reads short matched scene, depth, velocity, TAA, tone and shade windows. These tests are unsuitable for timing.
- MotionStraight and PoweredFrames operate within real-time route 11 on FC-0072, using throttle, gear and steering commands only. P2Delivery reads actual pane texture changes. Keep all readbacks, traces and GPU profiling out of clean timings. Compare both loading and settled windows. Pause and camera cut guards require a continuous view before reusing history.
- The private MotionNight01 evidence bundle holds the launch switches, frame strips, timings, checks and caveats. No physical monitor diagnosis, controller certification or full-circuit timing claim.
