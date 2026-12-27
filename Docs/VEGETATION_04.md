# Vegetation 04 · Two-site rider comparison

Tyler reviews this local Phase 4.2 experiment. The 14a6a78 Roadside 01 control remains the default for the comparison. There is no county rollout or release change.

* Rider experience — compare the gravel bend in both directions and leave open sky on the Workshop approach.
* Place — keep the working field open, the gates readable and every original root and physical obstacle in place.
* Roadmap — restrict the experiment to the existing Motor Works and Farm Lane area. Wider adoption depends on rider review.

## Reproduction

Use the local Development Editor Roadside 01 ride with its verified Farm 3E B data, skin, profile, reduced oak and both `-FlintCountyFarm3E -Roadside01` switches. Keep that as A. Add only `-Vegetation04` for B. The local review shortcuts seed independent profiles on each launch. Exit before switching. Omit the switch to roll back. No additional plugins, world bake or settings changes are required.

The licensed study packages are private and absent from Git. Check the local asset records before use. Static #56 oak and #72 pine forms pair a trunk with one masked crown, using the existing #04 bark. They approximate local silhouettes. Check the live material names and paired counts in the Veg04 log. An unavailable pair takes the original rendering path for that stem. Missing accent forms are skipped.

The two tapered windows follow FC-0202 and FC-0019. Tree selection runs before the Roadside core and tip submission, separately from collision. The pilot keeps the small tree batches resident. Farm Lane adds #07 litter variation and local #58, #59 and #71 pockets with the existing clearance rules.

## C · Tree streak correction

Start with B at `09fa4f5`. Add only `-TreeStreakFix` for C. Use the same profile and world. Omit this switch to restore B. The original A and B materials and shortcuts remain in place.

The tall tree across the turnaround fence is a retained Roadside form. All three frequencies of its inner crown had the same flat projection. Reversing that projection reversed the stripes. C uses smooth three-dimensional value noise in world metres. It preserves the original mask logic, distance response and scanned branch layer. Only the inner render batch changes for retained stems within 125 m of the Farm Lane samples or inside the Workshop window. No new roots or collision bodies are created. Inspect more distant trees separately before considering any wider adoption.

Build MotorcycleSimulatorEditor Win64 Development. With the original local Roadside material available and Unreal closed, run from the repository root with UE59_ROOT set to the engine installation.

```powershell
& "$env:UE59_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/MotorcycleSimulator.uproject" -run=pythonscript "-script=$PWD/Tools/MapC/tree_streaks.py" -unattended -nosound -NoLiveCoding -AllowCommandletRendering -NoSplash
```

This writes only the private `M_RoadsideBoughVolume` candidate. A missing candidate falls back to the original with a warning. For the isolated diagnostic, add `-TreeStreakFlip` to the commandlet to create a separate Flip material. Never regenerate the entire county material set for this check.

Use the same FarmViews and RoadsideViews test with `-TreeStreakViews -LandPace` on B and C. For the reversal use B with `-TreeStreakViews -TreeStreakFlip`. Check the live Crown batch and stem messages, matching camera poses, tree counts, both mirrors and the gate opening. The fixed data row in the log probe is diagnostic only. The scripted camera approaches the tree, pans and retraces the path. Its four settled timing windows do not measure sustained riding performance.

## Vegetation 05 · Local streaming comparison

Tyler reviews the two existing Phase 4.2 windows. Use C at `af57686` with the
private volume material. Add only `-Vegetation05` to that ride for the candidate.
Exit and start C for rollback. Keep the same seed, personal profile and lighting.
No assets are regenerated. The switch is inactive without Vegetation 04 and
the crown correction in the Development Editor.

The C placement pass still chooses every form, root and transform. The two
planting windows are unchanged. Following the Canoe Landing review, V05
uses the corrected volume material on **all** retained Roadside cores,
including those across the pasture and beyond the racks. C retains its
original two material windows. The masked oak and pine cards and Roadside
cores stay in place. The 64 m grid preloads scanned tips at 345 m and
accents at 200 m, beyond their existing highest quality draw bands. Detailed
pilot trunks load at 620 m. Farther away the same crown gets a slender bark
support. The swap happens in one update. Nothing in the grid owns contact,
collision, access or the camera.

Retain each group another 72 m on departure, including behind the mirrors.
Ordinary movement checks every 8 m and permits 192 instance writes per tick.
Initial placement and jumps over 40 m repopulate synchronously. Profile those
separately. Shared assets, silhouettes and authored transforms still cost
memory as the map grows.

For a focused comparison use the existing private FarmViews and RoadsideViews
profiles. Verify `FarmDraw` reports the volume material on the entire retained
population and zero instances of the original bough material in V05. Use
`-TreeStreakViews` for the gravel pad and slow pan or add
`-AfterDarkHour=6.5 -VergeDawn` to the Roadside views for the 06:30 verge.
Verify the cycle sky is active. Seeking the clock alone leaves the fixed
daylight panorama in place. Check live mirrors, open
gates, shadows and the distant tree line on the return. Compare timing with
`-SaddleCheck -MapCDrive -MapCRoute=4 -MapCReal` and no screenshot or
stress flags. Keep the whole six-leg trace including boundary spikes.

In a separate CountyTest session only, add `-VergeScale` to V05. The probe
stages four overlapping remote copies of the same detail records, exercises
the actual instance components, then returns to the original area before
the first visible frame. Verify four stress rows with zero errors, zero
detailed instances at the empty stop, matching initial and return digests,
and at most 192 writes on every ordinary update. The probe tests instance
residency and reconstruction, not the cost of drawing a larger county.

### V05 local review

The connected route at 1080p with live mirrors and recorded audio averaged
70.5 FPS in C and 72.5 FPS in V05 in one warm pair. Both completed all six
legs without losing simulation steps. The worst frames were 48.42 and
55.41 ms respectively, coinciding with the same existing Farm Lane forest
update. Check that update before expanding coverage. The V05 detail pass
peaked at 5,228 active instances out of 14,625 records on this route.
The isolated stress probe returned to the same 4,977 instances and digest
after the empty stop. Rider approval and larger-world rendering remain open.

## Focused checks

For the original Vegetation 04 pilot, use the following controls.

Compare RoadsideViews at noon, including the reverse view on Farm Lane, the open field by the shop and the unchanged Canoe Landing control. Confirm matched poses, profile and binary. Verify that the original tree count equals retained trees plus replacement crowns. Check the gate lines, mirror, shadows and sky gaps.

With the same Map C pilot data and personal test settings, use `Check4-12-Down` with `-MapCDrive -MapCRoute=11 -MapCReal` for four independent 82 m paths. Each starts with the bike at rest. Compare progress from 20 to 78 m for warm timing and include the entire passes for stalls and dropped steps. Use `-MapCShots` in place of `-MapCReal` for diagnostic stills only. Never use those captures to claim a performance result. This check does not exercise the connecting roads.
