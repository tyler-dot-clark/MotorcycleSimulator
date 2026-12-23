# Boathouse barn to hay · provisional sweep

Tyler reviews this offline supplement to [the original access test](BOATHOUSE_ACCESS.md). The [world direction](WORLD_DIRECTION.md) check is **Give every road a reason to exist**. The yard has a working private continuation past the old barn, while Motor Works and Canoe Landing keep their separate public arrivals. The sweep neither moves a building nor opens a shortcut. This is a specific driver line, not general clearance for all equipment.

## Repeat

From the repository root with the original pilot package extracted and both accepted bakes available, run in the QGIS Python environment with NumPy, GDAL, Pillow, SciPy and Shapely 2.1 or later.

```powershell
python -B Tools/MapC/sweep_work.py Saved/Land01/Flint-County-Codex "Saved/SaddleGap01/Flint County" Saved/Land01 Saved/Land02/Sweep
```

Every run reads the proposal and revision links, their respective exported FarmSites, FieldRows, Surface and FaceInfo, and Groundwork water banks. The local output includes four north-up PNG plans, CSV traces for all six wheel centers, axles, hitch and headings, JSON swept polygons and summary.json with nearest pairs in east/north metres. The red post symbol is enlarged for visibility.

## Assumptions

- The [project width](BOATHOUSE_ACCESS.md) is 3 m. Other dimensions are provisional. Tractor wheelbase 2.45 m, track 1.80 m, body width 2.40 m including wheels, 0.80 m overhang beyond each axle, 36° maximum inner wheel lock. The centered hitch is 0.90 m aft of the rear axle.
- Single towed axle 3.60 m behind the pin, 2.00 m track, implement body 3.00 m wide including wheels, 1.35 m forward and 1.45 m aft of its axle. Both the drawbar and tractor coupling are 0.18 m wide.
- Forward low-speed runs each way. Start aligned with the rear axle 11 m inside one end and finish 11 m before the other. The 118.21 m test covers both gates and the barn bend on IN_Y, DRIVE_Y, YARD_EXIT and HAY_GATE. All six wheel centers must reach AGP, the intended hay destination. No reversal, turning around in the field, public approach or use of the barn interior is implied.
- Follow 6.20 m tangent arcs at the rear axle, allowing a pause to change steering at tangent points. Peak inner steer 24.81°. Integrate drawbar heading with fourth-order Runge–Kutta under a rolling constraint at the towed axle, including hitch motion due to tractor rotation. Check lateral slip residual, articulation, body overlap and wheel paths. Union successive-pose hulls separately for both bodies, hitch and drawbar.
- The 11 × 22 m planning footprint encloses the barn proxy. Compare with actual exported open steel leaves, posts including caps and side rails, mapped channel bank buffers, planted canopy edges and adjacent BEND and POINT boundaries. Hay is the destination. No local ditch survey exists. Check the wheel-center paths against the union of the exported private loose triangles. Body overhang may extend onto a clear verge.

## Measured offline

The initial tangent arcs on the unadjusted centerline put a combined 0.630 m of wheel paths outside the loose surface toward hay and 0.791 m on return. Aim 0.10 m east and 0.56 m south of the second bend control point on YARD_EXIT before fitting the arcs. Only the driver line changes. Both P7 and R7 independently produced the following minimum distances in metres.

| Bake and direction | Barn | Open leaf | Posts and rails | Bank | Crop canopy | Crop boundary | Wheel center to track edge |
|---|---:|---:|---:|---:|---:|---:|---:|
| P7 to hay | 4.766 | 2.378 | 2.172 | 479.411 | 157.145 | 151.274 | 0.199 |
| P7 to yard | 4.853 | 2.378 | 2.163 | 481.151 | 155.868 | 150.012 | 0.155 |
| R7 to hay | 4.766 | 2.378 | 2.172 | 479.411 | 157.145 | 151.274 | 0.199 |
| R7 to yard | 4.853 | 2.378 | 2.163 | 481.151 | 155.868 | 150.012 | 0.155 |

Towed axle cut inside the rear-axle trace by up to 0.797 m outbound and 0.795 m returning. The tail corners reached another 0.137 m beyond a half-width offset of their own axle trace both ways. Peak articulation was 35.11° and 35.03°. Halving station steps from 0.10 to 0.05 m changed the reported distances by at most 0.21 mm. That is a numerical sensitivity result only.

All four corrected runs passed. Each rejected an injected 0.24 m diameter post in the implement sweep while the tractor alone and the original 3 m width-only corridor both cleared it. The surface guard requires at least 0.125 m wheel-center margin. Actual tire widths, steering tolerances, load, roll, axle articulation limits and hydraulic drainage have no physical sign-off. Before using this for equipment approval, repeat with agreed dimensions and full tire widths on surveyed ground. The tight inside wheel is the first place to review.
