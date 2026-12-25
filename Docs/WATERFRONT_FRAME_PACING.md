# Waterfront frame pacing

## Design decision check

Tyler Clark reviews this Phase 4.1 maintenance investigation. Both private references were available. Follow [world direction](WORLD_DIRECTION.md).

- Design Philosophy, rider feedback and practice. Compare the same Motor Works round trip at normal speed and count lost inputs to the fixed-step clock. Preserve steering, clutch, engine, suspension, helmet and mirror response.
- World Bible, Canoe Landing and sound and light. Test the hand launch separately. Preserve east-bank access, timber deck and creek bed, separate channels, sightlines, woodland and personal audio.
- [Roadmap](FLINT_COUNTY_ROADMAP.md), Where we are and Phase 4. Keep [the accepted ride](CANOE_LANDING_WATERFRONT.md) intact. Limit changes to repeatable diagnosis and demonstrated causes. No construction, new assets, geographic changes, phase advancement or shared planning edits.
- Use the same b288613 binary on corrected Land09 and Land10. Require completed outward and return legs, unchanged tracking and visual settings, 120 Hz with eight steps maximum, honest discarded time, zero lost steps, no frames over 100 ms and p99 below 16.67 ms on warm validation. Compare contact, recovery, audio, shadow and approach checks. Evidence informs Tyler's decision about 4.2 only.
