#pragma once

#include <cstdint>

namespace FlintContact
{
	enum class ESurface : std::uint8_t { Pavement, Barrier, Turf, Gravel, Water, Steel, Wood, Stone, Brush };

	// Portable snapshot. Re-publish a short history with every continuous mix
	// frame so an intermediate triple-buffer exchange cannot erase a strike.
	struct FCue
	{
		double Seconds=0.;
		float Strength=0, Slip=0;
		ESurface Surface=ESurface::Pavement;
	};

	struct FHistory
	{
		// Enough for the ride clock's eight steps, one solid and one wet cue per step.
		static constexpr std::uint32_t Capacity=16;
		FCue Events[Capacity]{};
		std::uint32_t Total=0;
		double Seconds=0.;

		void Add(FCue Cue) { Events[Total++%Capacity]=Cue; }
	};
}
