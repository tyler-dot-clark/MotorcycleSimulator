# Boathouse R7 · no-HUD approach review

Tyler reviews this supplement to the [Boathouse pilot](BOATHOUSE_PILOT.md). The [world direction](WORLD_DIRECTION.md) question is whether the barn, two homes, public turnaround and private split give enough information for a first visit and the ride back without GPS. The [equipment clearance](WORK_SWEEP.md) is a separate offline result.

## Method

The first noon pass (SlowR) exposed a camera timing problem. The 20-step test batch advanced farther than the cached eye position before rendering. The whole saddle was visible from behind. I excluded its 121 images from the rider-height assessment. The replacement refreshes the camera after the batch and checks the view target and helmet position within 2 cm. This affects the slow capture harness only.

Review the original PNGs at 1920 × 1080 under the run's Saved/Screenshots folder. Contact sheets identify candidate frames. Check signs at native resolution. Filenames use rounded **metres of scripted route progress from the Workshop start**, then local road slot. These are sampled observations at roughly 12 m spacing. First sight means the earliest confident sample. A leg change means recovery authority has transferred, which can happen after the visual turn. No text is inferred from a known sign location.

Repeat with the local Development Editor built and no other Unreal instance running.

```powershell
& .\Tools\SaddleGap\verify.ps1 -Runs Check4-12-Down -Data Saved\Land01\R7 -Label BarsR -Extra '-MapCDrive -MapCRoute=4 -MapCShots -LandSlow'
```

The local BarsR run at `Saved/SaddleGap01/Runs/20261223-153408-4968-Check4-12-Down-BarsR` returned 0. It recorded 121 HUD-free screenshots between 791 and 2230 m. The powered test completed 3005.43 m, visited the pad, dropped no steps and reported zero failures. Peak speed 4.755 m/s, largest route error 0.410 m. The signed leg transitions in the log were −19 at 0 m, −201 at 332.46 m, +202 at 930.32 m, −202 at 1524.33 m, +201 at 2089.57 m and +19 at 2690.73 m. The local 201 and 202 slots represent Boathouse and Farm Lane. This was a fixed-step, muted, daylight test.

## What the rider can see in the captured frames

| Outbound cue | First sight | Clear sample and interpretation |
|---|---:|---|
| Entrance and older house | 791 m | A dark board and the pale house are already visible on the right in the first sample. A distinct gravel strip leaves the bend by 875 m. At 898 m the lettering is too small to rely on. At 910 m both GRAVEL and NO OUTLET are legible. The bike turns at 922 m. |
| Homes | 935 m on gravel | The chimney and shaded porch on the left stand out at 947 m. The left mailbox and drive pass at 1007 m. A faint strip on the right at 1043 m becomes a mailbox and drive at 1055–1066 m. The east house itself is hard to pick out in this forward view. |
| Barn and work entrance | 995 m | Cupola and roof appear over the rise. The red gable is clear at 1055 m. Paired cross-braced doors read by 1163 m. Gate and barn share the frame at 1235 m, with the left track mouth plain by 1318 m. |
| Public turnaround | 1198 m | The dark board appears in the distance. The gravel widens beyond the dip by 1331 m. TURNAROUND can be read at 1451 m, PRIVATE BEYOND at 1463 m. By 1475 m the lettering has passed out of frame. |
| Private split | 1331 m | Gaps and posts appear beyond the wider public surface. By 1427 m two separate sets of rails read clearly, one left and one ahead. The pale left track is easiest to distinguish at 1475–1499 m. The bike swings left on the public apron without having to use the private fork. |

| Return cue | First sight | Clear sample and interpretation |
|---|---:|---|
| Turn back onto Farm Lane | 1511 m | Uphill lane and sunlit barn gable reappear together. The back of the turnaround sign is on the left by 1523 m. The red gate stands out on the right by 1594 m. |
| Older and newer homes | 1631 m and 1727 m | Roof tips rise above the field. By 1799 m the newer green ranch and attached garage on the left differ visibly from the pale older house on the right. The left drive is easiest to see at 1895–1918 m. The right mailbox and drive stand out by 1967 m. |
| Return to pavement | 1943 m | The back of the entrance board appears beyond the tree. By 1991 m the dark crossroad is visible, and by 2039 m the T is distinct. At 2075 m the bike reaches asphalt and turns left by 2087 m. The blank sign back marks a place, without giving a direction. |

## Review gaps

The pale yard and grass reduce the contrast of private gravel. The eastern approach is about 115 m including both links and visually separates its mailbox from the house. The two homes are much easier to distinguish on return. The warning signs can be read only quite close in these samples. Check this at Tyler's preferred approach speed before deciding on lettering or contrast changes. During a blind ride, look for the leftward field track beyond the public apron and try to find the paved return without prompts. This remains a human decision. The frames do not establish subjective recognition, a night result or performance. No scenery, rights or controls were changed by this review.
