#pragma once

#include <cstdint>

namespace FlintContact
{
	enum class ESurface : std::uint8_t { Pavement, Barrier, Turf, Gravel, Water, Steel, Wood, Stone, Brush };
	enum class EPart : std::uint8_t { FrontWheel, RearWheel, Frame, Bar, Mirror, Fork };

	// Portable snapshot. Re-publish a short history with every continuous mix
	// frame so an intermediate triple-buffer exchange cannot erase a strike.
	struct FCue
	{
		double Seconds=0.;
		float Strength=0, Slip=0;
		ESurface Surface=ESurface::Pavement;
		std::uint8_t Part=std::uint8_t(EPart::Frame);
		float ImpulseNs=0, ClosingMps=0, LossJ=0;
		std::uint32_t ObjectId=0;
	};

	struct FHistory
	{
		// Eight catch-up steps can each contribute two surfaces, a splash and brush.
		static constexpr std::uint32_t Capacity=32;
		FCue Events[Capacity]{};
		std::uint32_t Total=0;
		double Seconds=0.;

		void Add(FCue Cue) { Events[Total++%Capacity]=Cue; }
	};
}
