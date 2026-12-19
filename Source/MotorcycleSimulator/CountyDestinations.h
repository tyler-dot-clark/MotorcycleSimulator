#pragma once

#include "CoreMinimal.h"

class APawn;

// The selection, pavement paint and arrival all refer to the same frontage.
// Point is the center of the approved bay, in east/south metres at deck level.
struct FCountyDestination
{
	FString Id, Name, Kind, Road, Caption, EdgeId;
	FVector Point = FVector::ZeroVector;
	int32 Edge = INDEX_NONE;
	double FirstStripeM = 0.;
	int32 BayCount = 0, BayIndex = 0;
	static constexpr double StationM = 64., SpacingM = 3.2, OffsetM = 29.7;
};

const TArray<FCountyDestination>& CountyDestinations();

// Only a registered ID may produce a transform. Both outputs are untouched on failure.
bool ResolveCountyTravel(const APawn& Rider, const FString& Id, FTransform& Pose, int32& Edge);
