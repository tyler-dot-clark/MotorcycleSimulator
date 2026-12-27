#pragma once

#include "Saddle.h"
#include "FireTowerMesh.h"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
namespace Vegetation04
{
	// Metres from the approved rider views. Road IDs survive cell changes.
	struct FWindow
	{
		FVector2D Origin=FVector2D::ZeroVector;
		FVector2D Along=FVector2D::ZeroVector;
		bool bWorkshop=false;
		bool bValid=false;

		void Bind(const FireTowerData::Mesh& Land,bool Workshop)
		{
			bWorkshop=Workshop;
			if (const auto* Road=Saddle::ByRoad(Workshop ? 19:202))
			{
				const auto Point=Land.At(Road->Begin+(Workshop ? 296.:142.));
				Origin={Point.X,Point.Y};
				Along=FVector2D(Point.TX,Point.TY).GetSafeNormal();
				bValid=!Along.IsNearlyZero();
			}
		}

		double Weight(double X,double Y) const
		{
			if (!bValid) return 0.;
			const FVector2D Delta=FVector2D(X,Y)-Origin;
			const double U=Delta|Along, V=Delta^Along;
			// Follow the field perimeter back towards the loading apron.
			const double A=bWorkshop ? (U+123.)/169. : U/133.;
			const double B=V/(bWorkshop ? 188. : 108.);
			return 1.-FMath::SmoothStep(.48,1.,A*A+B*B);
		}
	};

	inline bool Enabled()
	{
		static const bool Requested=FParse::Param(FCommandLine::Get(),TEXT("Vegetation04"));
		return Requested && Farm3E::Roadside() && Farm3EActive();
	}
}
#endif
