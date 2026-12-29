#pragma once

#include "CountySurface.h"
#include "FireTowerMesh.h"

// Private, opt-in QGIS tile. Metres throughout except for actor transforms.
namespace FireTower
{
	bool Enabled();
	bool M5();
	bool M6();
	FVector ExpectedCrossing();
	double ExpectedLength();
	bool ReadM6Seed(TArray<uint8>& Bytes);
	struct FFeature { FString Type,Side; TArray<FVector> Points; };
	const TArray<FFeature>& Features();
	const TArray<FVector>& PlantFaces();
	const FireTowerData::Mesh& Spur();
	double JunctionStation();
	int32 SpurEdge();
	bool SpawnOn(int32 EdgeId,double Station,int32 TravelDirection,FTransform& Out);
	bool RecoveryTarget(const FCountyPosition& Here, FTransform& Out);
	bool Blended();
	bool Ready();
	const FireTowerData::Mesh& Data();
	FireTowerData::Mesh& PlacementRoot();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	bool Streaming();
	FireTowerData::Mesh& StreamRoot();
	bool ReadCell(const FString& Directory,int32 Id,FireTowerData::Mesh& Cell);
	const FString& CellDirectory();
	int32 CycleTest();
	bool AdvanceStream(FVector PositionM,FVector VelocityMps,double Station,const FVector* DestinationM);
	void UseTires(FVector PositionM,FVector Forward,double Station);
	bool ActiveCell(int32 Id);
	int32 CellGeneration(int32 Id);
	int32 M5Cycle();
	bool VacantCell(int32 Id);
	bool SceneCheck(int32 Id,bool bLive);
	int32 StageCell(int32 Id,bool bLoad,FVector P,double S);
	void FaultSource(int32 Mode);
	bool FaultHold();
	bool FaultGate();
	bool FaultRejected();
#endif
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
