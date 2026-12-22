#include "FireTower.h"
#include "FireTowerLoad.inl"
#include "FireTowerContact.inl"

namespace FireTower
{
	static int32 RideEdge = INDEX_NONE;
	static FTransform LaunchPose = FTransform::Identity;

	bool Enabled()
	{
		return FireTowerBridge::Requested();
	}

	int32 Direction()
	{
		static const bool bDown = Enabled() && FParse::Param(FCommandLine::Get(), TEXT("FireTowerDown"));
		return bDown ? -1 : 1;
	}

	const FireTowerData::Mesh& Data()
	{
		static const FireTowerData::Mesh Tile = []
		{
			FireTowerData::Mesh Loaded;
			if (Enabled()) FireTowerBridge::LoadRide(Loaded);
			return Loaded;
		}();
		return Tile;
	}

	void Attach(FCounty& Map)
	{
		const auto& Tile = Data();
		const int32 Index = FireTowerBridge::Append(Map, Tile);
		if (Index == INDEX_NONE || !FireTowerBridge::Start(Tile, Index, LaunchPose, Direction()))
		{
			UE_LOG(LogTemp, Error, TEXT("Fire Tower cannot initialize QT or verify the start. Check Saved/FireTowerRide/FireTower.ftm and the load diagnostic. Exiting."));
			FPlatformMisc::RequestExit(false);
			return;
		}
		RideEdge = Index;
		UE_LOG(LogTemp, Display, TEXT("Fire Tower QT index=%d direction=%d startCm=%s"), Index, Direction(), *LaunchPose.GetLocation().ToString());
	}

	bool Ready()
	{
		if (!Enabled()) return false;
		const FCounty& Map = FCounty::Get();
		return Map.Edges.IsValidIndex(RideEdge);
	}

	int32 Edge()
	{
		return Ready() ? RideEdge : INDEX_NONE;
	}

	FTransform Start()
	{
		return Ready() ? LaunchPose : FTransform::Identity;
	}

	bool Spawn(double Station, int32 TravelDirection, FTransform& Out)
	{
		return Ready() && FireTowerBridge::Spawn(Data(), RideEdge, Station, TravelDirection, Out);
	}

	FCountyPosition Locate(FVector P, FVector Heading, const FCountyPosition& Last, bool bFootprint)
	{
		auto Road = FireTowerBridge::Locate(Data(), RideEdge, P, Heading, Last, bFootprint);
		// Edge zero identifies Valley Store in the original graph.
		if (!Road.bValid) Road.Edge = INDEX_NONE;
		return Road;
	}

	CountySurface::FHit Probe(FVector P, FVector Heading, const FCountyPosition& Last)
	{
		auto Hit = FireTowerBridge::Probe(Data(), Edge(), P, Heading, Last);
		if (!Hit.Road.bValid) Hit.Road.Edge = INDEX_NONE;
		return Hit;
	}
}
