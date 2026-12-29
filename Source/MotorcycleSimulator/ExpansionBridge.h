#pragma once
#include "CoreMinimal.h"

namespace FireTowerData { class Mesh; }

// Surveyed east/south/up metres. The ordinary Map C lane and shoulder
// triangles remain the single source of both the visible deck and tyre plane.
namespace ExpansionBridge
{
	struct FTriangle { FVector A,B,C; };
	struct FSection { FVector Right,Left; };
	struct FSpan
	{
		FString Key;
		uint32 Road=0;
		double Start=0.,Stop=0.;
		TArray<FSection> Sections;
		TArray<FTriangle> Water,Fascia,Soffit,Protection,Seats;
		TArray<uint32> BedFaces;
		FBox WetBounds{ForceInit};
	};

	bool Load(FireTowerData::Mesh& Data);
	const TArray<FSpan>& Spans();
	bool WaterHeight(FVector P,double& Height);
}
