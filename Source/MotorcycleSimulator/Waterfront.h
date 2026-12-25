#pragma once
#include "CoreMinimal.h"

// Independent of road IDs, streaming residency and wheel contact. Metres E/S/up.
namespace Waterfront
{
	struct FSection
	{
		FVector Center,Right;
		double Station,HalfWidth;
	};
	struct FReach
	{
		int32 Id;
		TArray<FSection> Rows;
		bool Stream() const { return Rows[0].HalfWidth<4.; }
		double Extent(int32 I) const { return Rows[I].HalfWidth+(Stream() ? .9 : 2.); }
	};
	struct FWater
	{
		int32 Id=0;
		double Surface=0.,Depth=0.;
	};
	const TArray<FReach>& Channels();
	bool Distances(const FVector& P,double& River,double& Creek,FVector2D* RiverOffset=nullptr,FVector2D* CreekOffset=nullptr);
	bool Sample(const FVector& P,FWater& Water);
	bool ReviewPose(FTransform& Pose);
}
