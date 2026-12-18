#pragma once
#include "FlintScene.h"

namespace Valley
{
	FVector Ground(const FFlintPoint& A, double SignedOffset);
	void BuildRoad(FFlintScene& S);
	void BuildGroves(FFlintScene& S);
	void BuildFarms(FFlintScene& S);
	void BuildLand(FFlintScene& S);
}
