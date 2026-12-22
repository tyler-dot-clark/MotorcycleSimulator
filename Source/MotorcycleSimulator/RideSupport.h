#pragma once

#include "CoreMinimal.h"

struct FCountyPosition;

namespace RideSupport
{
	// The initial rollout is limited to the Fire Tower experiment.
	bool Enabled();

	// P is the ground point in metres. Use the proposed yaw and incoming
	// deck pitch. Leave Heading unchanged if either patch is out of reach.
	bool GroundPitch(FVector P, FRotator& Heading, const FCountyPosition& Last);
	bool AlignSpawn(FTransform& Pose);
}
