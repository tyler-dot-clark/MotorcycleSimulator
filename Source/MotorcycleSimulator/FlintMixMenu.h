#pragma once

#include "CoreMinimal.h"
#include "FlintMix.h"

namespace FlintMixMenu
{
	struct FChannel
	{
		const TCHAR* Key;
		const TCHAR* Label;
		const TCHAR* Help;
	};

	// Player.json keys stay stable even if player-facing labels change.
	// Keep row order aligned with FlintMix::ELayer.
	inline constexpr FChannel Channels[]={
		{TEXT("envWind"),TEXT("Wind"),TEXT("Air rushing past your helmet at speed.")},
		{TEXT("envPavement"),TEXT("Tire noise"),TEXT("The sound of tires rolling on pavement.")},
		{TEXT("envSlip"),TEXT("Tire slip"),TEXT("Rubber scrubbing and skidding on pavement.")},
		{TEXT("envGrass"),TEXT("Grass"),TEXT("Rolling, sliding and landing on grass.")},
		{TEXT("envGravel"),TEXT("Gravel"),TEXT("Loose stones under the tires.")},
		{TEXT("envBirds"),TEXT("Birds"),TEXT("Bird calls along wooded roads.")},
		{TEXT("envWater"),TEXT("Water"),TEXT("River and reservoir sounds near the shore.")},
		{TEXT("envFoliage"),TEXT("Foliage"),TEXT("Leaves and branches rustling in the breeze.")},
		{TEXT("envImpacts"),TEXT("Impacts and scrapes"),TEXT("Hard impacts and scrapes on roads and barriers.")}
	};
	inline constexpr int32 ResetRow=UE_ARRAY_COUNT(Channels);
	static_assert(ResetRow==static_cast<int32>(FlintMix::ELayer::Count));
}
