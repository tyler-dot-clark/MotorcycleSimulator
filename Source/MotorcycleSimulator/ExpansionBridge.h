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
		// Zero for a bridge. Culverts carry a separate water-relative roof
		// and soffit profile, shared by construction and collision probes.
		double DrainRoof=0.;
		bool bArch=false;
		static constexpr int32 ArchPanels=12;
		double Air(double T) const
		{
			const double X=2.*T-1.;
			return DrainRoof-.20-(bArch ? .49*X*X : 0.);
		}
		TArray<FSection> Sections;
		TArray<FTriangle> Water,Fascia,Soffit,Protection,Seats;
		TArray<uint32> BedFaces;
		FBox WetBounds{ForceInit};
	};

	bool Load(FireTowerData::Mesh& Data);
	const TArray<FSpan>& Spans();
	bool WaterHeight(FVector P,double& Height);
}
