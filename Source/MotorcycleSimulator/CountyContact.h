#pragma once

#include "CoreMinimal.h"

struct FCountyPosition;
struct FWheelContact;

namespace CountyContact
{
	// PositionM is the deck under the bike midpoint. Heights are relative to it.
	// Surface properties have no authority over Chaos support or route validity.
	void Sample(const FCountyPosition& Center, FVector PositionM, FVector Forward, FWheelContact& Contact);
#if WITH_DEV_AUTOMATION_TESTS
	bool Verify();
#endif
}
