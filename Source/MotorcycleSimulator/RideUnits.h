#pragma once

// Convert only at the rider-facing boundary. Version 1 presets keep their original units.
namespace RideUnits
{
	inline constexpr float MphPerKmh = 1.f / 1.609344f;
	inline constexpr float FeetPerMetre = 1.f / .3048f;
	inline constexpr float InchesPerCm = 1.f / 2.54f;
}
