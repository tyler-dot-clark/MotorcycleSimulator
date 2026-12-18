#pragma once
// Common provisional road inputs, SI units. See Docs/MT07_REFERENCE.md.
namespace MT07
{
	constexpr double GearRatios[] = {37./13., 34./16., 31./19., 26./20., 24./22., 27./28.};
	constexpr double Primary = 77./40.;
	constexpr double Final = 43./16.;
	constexpr double CurbKg = 183.;

	// Estimated laden tire radius, rotating wheel equivalent mass and resistance on level ground.
	constexpr double RadiusM = .31;
	constexpr double WheelsKg = 12.;
	constexpr double Efficiency = .92;
	constexpr double CdAreaM2 = .48;
	constexpr double Rolling = .015;
	constexpr int32 ShiftDuration = 12; // 100 ms at 120 Hz

	inline double RadPerMetre(int32 Gear)
	{
		return Primary * GearRatios[Gear - 1] * Final / RadiusM;
	}
}
