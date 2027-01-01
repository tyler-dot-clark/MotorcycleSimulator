# Field Fit 02

Private successor to Field Fit 01. Use the existing -FieldFit flag and an independent profile. No crop package, seed, contact or lighting changes.

## Motion

FieldCover.inl previously changed an entire 12 m bin at its centre crossing. The mesh window now prepares cells out of sight. Windrows keep their length and blend vertically into the continuous fitted rake from 52 to 108 m. Other crops use a stable distribution of individual outer distances up to 70 m for heavier meshes and 84 m for lighter ones. Height uses a cubic smoothstep over the outer 47 percent of each range. Foot positions, orientation and local pasture variation remain fixed. The field skins and stands remain beyond the detail window.

Keep seeds sorted by density rank within each crop bin. The resident prefix can then append or retire only hidden groups. A half diagonal guard protects near corners. Upload changed scales through instance data updates. Avoid rebuilding the scene proxy on each transition. Leave the hand-placed small plots and bales independent.

## Focused checks

Add -FieldMotion to the existing private -StandViews survey with an XYZ-style file of east, south and Unreal yaw in degrees. It advances the parked cockpit by 0.30 m each step after settling, looks right on the first pass and records every 3 m. Use a separate screenshot-free -ExpansionPace=76:230 -VergeLengthM=165 pass for timing. The parked witness does not test handling.
