#pragma once

#include "CountySurface.h"
#include "FireTowerMesh.h"

// Private, opt-in QGIS tile. Metres throughout except for actor transforms.
namespace FireTower
{
	bool Enabled();
	bool Blended();
	bool Ready();
	const FireTowerData::Mesh& Data();
	// Planting eligibility only. Placement, render and contact use Data().
	double PlantingUp(const FireTowerData::Hit& Hit);
	int32 Edge();
	int32 Direction();
	FTransform Start();
	bool Spawn(double Station, int32 TravelDirection, FTransform& Out);

	// Called only at the end of FCounty's constructor. Never calls Get().
	void Attach(FCounty& Map);
	FCountyPosition Locate(FVector P, FVector Heading, const FCountyPosition& Last, bool bFootprint);
	CountySurface::FHit Probe(FVector P, FVector Heading, const FCountyPosition& Last);
}
