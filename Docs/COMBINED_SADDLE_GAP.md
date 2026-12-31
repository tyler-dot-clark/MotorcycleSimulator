# Combined Saddle Gap | Engineering review

The first commit brings in the Expansion 03 circuit and Half Moon pilot from the local development line. The second contains the combined Second Lap and After the Gap runtime changes. The Unreal source and MapC tools match the corresponding local snapshots. Review only. No release or merge decision has been made.

## What to ride

The local candidate starts at Mill Creek Baptist on the manual MT-07. Head up Mill Creek Road to Saddle Gap, turn onto Shelter Road and look for the Half Moon sign. Ticket Lane leads to the visitor parking, pie window and stands. The pits and oval stay closed. Continue to Laurel Branch for the Lost Mile loop and Supper Hollow. Return via Highway 60, Highway 155 and Landing Road.

Check whether the sign gives enough warning from both directions, the gravel turns feel natural, the hillside seats are visible from the pull-in and the blue rung and clock house reward a second pass.

## Local verification

- All four automated powered rides passed. Both directions covered the 19-leg circuit and both directions covered the three optional stops. Total distance was 171 km with no lost simulation steps or streaming holds. The accelerated runs started at Motor Works to cover the entire loop.
- The normal ride and the isolated paired-closure configuration passed 44 bike collision sweeps each. The normal ride leaves both ends of the Lost Mile open.
- At 1080p Ultra the four matched candidate samples averaged 54.3 FPS on the shaded climb, 59.4 at Cove Fork, 59.8 on Landing and 59.2 on the Half Moon approach. The same control samples averaged 51.9, 57.1, 54.1 and 57.0 FPS on the repeat. These are short real-time measurements. Sustained 60 FPS remains open.
- Both mirror panes delivered 1,391 image changes apiece across five separate readback windows, with no update mismatches. The final clock-house foliage adjustment received parked rider and access checks after the powered runs.

## Review boundary

The combined candidate depends on locally staged Unreal packages, fitted terrain and district data, mask data and diagnostic routes. Those inputs, launchers, recordings and personal profiles remain local. This branch supports source review. Use the existing local candidate for a ride. Human acceptance, physical controls and audio remain for rider review.
