#pragma once

#include "CoreMinimal.h"

class APawn;

// Public bays use the frontage stripe registry. The workshop is behind KL and
// has its own paint and approach, independent of the Canoe Landing bays.
// Point is the center of the approved bay, in east/south metres at deck level.
struct FCountyDestination
{
	FString Id, Name, Kind, Road, Caption, EdgeId;
	FVector Point = FVector::ZeroVector;
	FVector Forward = FVector::ForwardVector;
	bool bWorkshop = false;
	int32 Edge = INDEX_NONE;
	double FirstStripeM = 0.;
	int32 BayCount = 0, BayIndex = 0;
	static constexpr double StationM = 64., SpacingM = 3.2, OffsetM = 29.7;
};

const TArray<FCountyDestination>& CountyDestinations();

// Only a registered ID may produce a transform. Both outputs are untouched on failure.
bool ResolveCountyTravel(const APawn& Rider, const FString& Id, FTransform& Pose, int32& Edge);

// All test resets and the workshop destination share the same physical gate.
// Pose is in Unreal centimetres, with the pawn root offset already applied.
bool ResolveWorksStart(const APawn& Rider, int32 Index, FTransform& Pose);
