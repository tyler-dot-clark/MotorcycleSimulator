#include "FireTower.h"
#include "RideSupport.h"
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

	bool Blended()
	{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		static const bool bBlend = Enabled() && FParse::Param(FCommandLine::Get(), TEXT("FireTowerBlend"));
		return bBlend;
#else
		return false;
#endif
	}

	int32 Direction()
	{
		static const bool bDown = Enabled() && FParse::Param(FCommandLine::Get(), TEXT("FireTowerDown"));
		return bDown ? -1 : 1;
	}

	// The two pinned files share XY and triangle order. Keep just the original
	// grass slope per face, so a changed cut cannot shift either random stream
	// or the index-based species selection for the rest of the mountain.
	static TArray<double> PlantingMask;

	static bool BuildPlantingMask()
	{
		FireTowerData::Mesh Original;
		if (!FireTowerBridge::LoadTile(Original, false)) return false;
		PlantingMask.Reserve(int32(Original.Faces.size()));
		for (const auto& Face : Original.Faces)
		{
			const auto& A = Original.Vertices[Face.A];
			const auto& B = Original.Vertices[Face.B];
			const auto& C = Original.Vertices[Face.C];
			const FVector N = FVector::CrossProduct(FVector(B.X-A.X, B.Y-A.Y, B.Z-A.Z),
				FVector(C.X-A.X, C.Y-A.Y, C.Z-A.Z));
			PlantingMask.Add(Face.Kind == 0 ? N.Z / N.Size() : 0.);
		}
		return true;
	}

	double PlantingUp(const FireTowerData::Hit& Hit)
	{
		if (Hit.Kind==1 || Hit.Kind==2) return 0.;
		return PlantingMask.IsEmpty() ? (Hit.Kind == 0 ? Hit.NZ : 0.) : PlantingMask[Hit.FaceIndex];
	}

	const FireTowerData::Mesh& Data()
	{
		static const FireTowerData::Mesh Tile = []
		{
			FireTowerData::Mesh Loaded;
			if (!Enabled() || !FireTowerBridge::LoadTile(Loaded, Blended())) return Loaded;
			if (Blended() && !BuildPlantingMask()) return FireTowerData::Mesh{};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
			if (RideSupport::Enabled() && !FParse::Param(FCommandLine::Get(),TEXT("FireTowerCoarseDeck")) &&
				!Loaded.RefinePavement())
			{
				UE_LOG(LogTemp,Error,TEXT("Fire Tower pavement subdivision failed"));
				return FireTowerData::Mesh{};
			}
#endif
			UE_LOG(LogTemp, Display, TEXT("Fire Tower loaded %s, road %.3f m, net rise %.3f m"),
				Blended() ? TEXT("FireTower-TerrainBlend.ftm") : TEXT("FireTower.ftm"),
				Loaded.Samples.back().S, Loaded.Samples.back().Z);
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
			UE_LOG(LogTemp, Error, TEXT("Fire Tower cannot initialize QT or verify the start. Check Saved/FireTowerRide and the load diagnostic. Exiting."));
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
		if (!Ready()) return FTransform::Identity;
		// Only now is the county singleton ready for reachable-patch queries.
		FTransform Pose = LaunchPose;
		if (!RideSupport::AlignSpawn(Pose))
		{
			UE_LOG(LogTemp, Error, TEXT("Fire Tower start lacks two reachable contacts. Exiting."));
			FPlatformMisc::RequestExit(false);
			return LaunchPose;
		}
		return Pose;
	}

	bool Spawn(double Station, int32 TravelDirection, FTransform& Out)
	{
		FTransform Pose;
		if (!Ready() || !FireTowerBridge::Spawn(Data(), RideEdge, Station, TravelDirection, Pose) ||
			!RideSupport::AlignSpawn(Pose)) return false;
		Out = Pose;
		return true;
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
