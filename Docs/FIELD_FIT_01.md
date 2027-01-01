# Field Fit 01

Private successor to Terrace Milk 01 b2be752. Keep the separate TM01 profile and launcher as rollback. Start with the inherited TM01 flags plus `-FieldFit`. No new art or changes to surface/contact data.

## Working land
Crops25.inl uses the fitted Crops25.bin receivers as the planting source at load. FieldCover.inl reads the bed's continuous drill coordinates, not the finite samples from earlier road-ranked generators. New large receivers inherit this at runtime through the same path, including beds appended by Harvest. Keep one signed crop mesh in the asset table for each new bed type. Continue fitting the drill pitch to the signed revision and clipping driveways and holes in the bed generator. Hand-planted plots below 64 square metres retain their own placements. Preserve B1, bale entries, existing masked stands and supplemental Miltown wheat.

The receiver triangles provide elevation and orientation. The rake pass follows the hay drill, with a low connected profile beyond mesh range. Pasture gets varied height, scale and cover. Wheat stubble and straw keep their own models. FieldMargin.inl blends the crop and worn turn areas into grass on boundary triangles. Their interpolated receiver heights remain on the original plane. No collision, crop damage, tire, lighting, mirror or personal setting change.

A 12 m grid stores candidate locations. At runtime 168 reusable component slots serve nearby cells with distance tiers, retention bands and a maximum of three ordinary replacement batches per update. Teleports refill the local window immediately. Compare the runtime FieldFit group counts against the installed receiver indices and stable IDs, never against draw calls or the old sample counts.

## Pavement
SaddleScene builds a boundary mask from welded surface faces before caching road vertices. Cross-section offsets alone cannot classify flares at four-lane junctions. Retain the shoulder on true exterior edges and keep the paved openings sealed. N006 uses the original fitted surface and marking geometry.

## Focused verification
On a cold arbitrary StandViews pose, MapCChecks now pins the destination pages using the expansion photo protocol before checking surface support. This affects the survey driver only. Check the actual cockpit through the first turn and inside new and inherited beds. Use real-time native 1080p Ultra passes separately for timing. The integration folder holds the private ID crosswalk and local measurements.
