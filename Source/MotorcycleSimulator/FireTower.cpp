#include "FireTower.h"
#include "ExpansionBridge.h"
#include "Saddle.h"
#include "RideSupport.h"
#include "WheelDynamics.h"
#include "FireTowerLoad.inl"
#include "MapCContact.inl"
#include "FireTowerContact.inl"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "FireTowerReplay.h"
#include "FireTowerResident.h"
#endif
#include "FireTowerGeneration.inl"
#include "FireTowerJunction.inl"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "FireTowerResidentLoad.inl"
#endif

namespace FireTower
{
	static int32 RideEdge = INDEX_NONE;
	static FTransform LaunchPose = FTransform::Identity;

	bool Enabled()
	{
		return Saddle::Enabled() || FireTowerBridge::Requested();
	}

	bool Blended()
	{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		static const bool bBlend = Enabled() && FParse::Param(FCommandLine::Get(), TEXT("FireTowerBlend"));
		return Saddle::Enabled() || bBlend;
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
		if (Hit.Kind==1 || Hit.Kind==2 || (M5() && Hit.FaceIndex>=uint32(PlantingMask.Num()))) return 0.;
		return PlantingMask.IsEmpty() ? (Hit.Kind == 0 ? Hit.NZ : 0.) : PlantingMask[Hit.FaceIndex];
	}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	// M1 is a locked comparison. A new payload or manifest needs a new
	// review. Never silently use an installed FTM for a failed replay.
	static bool LoadReplay(const FString& Dir, FireTowerData::Mesh& Loaded)
	{
		auto Read=[&](const TCHAR* Name, int32 Size, const TCHAR* Expected, TArray<uint8>& Bytes)
		{
			const FString File=Dir/Name;
			if (IFileManager::Get().FileSize(*File)!=Size || !FFileHelper::LoadFileToArray(Bytes,*File) ||
				Bytes.Num()!=Size || !FSHA1::HashBuffer(Bytes.GetData(),Size).ToString().Equals(Expected,ESearchCase::IgnoreCase))
			{
				UE_LOG(LogTemp,Error,TEXT("FireTowerM1 rejected %s (missing or changed). Rebuild with Tools/VerifyFireTowerM1.ps1"),*File);
				return false;
			}
			return true;
		};
		TArray<uint8> Manifest, Bytes;
		std::vector<double> Mask;
		if (!Read(TEXT("manifest.json"),1099,TEXT("5D7DEBF04DE21419D8D020146DE33340B1272CE1"),Manifest) ||
			!Read(TEXT("QT.road"),14574380,TEXT("C7C1E212E8A6CDD3BE468ABB7FE44F13912F6FF0"),Bytes) ||
			!FireTowerData::Replay::Decode(Bytes.GetData(),Bytes.Num(),Loaded,Mask)) return false;
		PlantingMask.Append(Mask.data(),int32(Mask.size()));
		UE_LOG(LogTemp,Display,TEXT("FireTowerM1 loaded QTROAD01 blended from %s"),*Dir);
		return true;
	}

	static void ReportReplay(const FireTowerData::Mesh& Loaded,const TCHAR* Source)
	{
		const auto Bytes=FireTowerData::Replay::Encode(Loaded,PlantingMask.GetData(),PlantingMask.Num());
		const FString Digest=FSHA1::HashBuffer(Bytes.data(),uint32(Bytes.size())).ToString();
		UE_LOG(LogTemp,Display,TEXT("FireTowerM1 source=%s stations=%d vertices=%d faces=%d sha1=%s"),
			Source,int32(Loaded.Samples.size()),int32(Loaded.Vertices.size()),int32(Loaded.Faces.size()),*Digest);
	}
#endif

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	bool Streaming()
	{
		static const bool bStream=Enabled() && (M5() || FCString::Strifind(FCommandLine::Get(),TEXT("-FireTowerM3=")) ||
			FParse::Param(FCommandLine::Get(),TEXT("FireTowerM3")));
		return !Saddle::Enabled() && bStream;
	}
	const FString& CellDirectory()
	{
		static const FString Path=[]{
			FString Dir;
			if (M6()) return SelectedGeneration();
			FParse::Value(FCommandLine::Get(),M5() ? TEXT("FireTowerM5="):TEXT("FireTowerM3="),Dir);
			return Dir;
		}();
		return Path;
	}
#endif

	static FireTowerData::Mesh& RootData()
	{
		static FireTowerData::Mesh Tile = []
		{
			FireTowerData::Mesh Loaded;
			if (Saddle::Enabled())
			{
				if (!Saddle::Load(Loaded))
				{
					UE_LOG(LogTemp,Error,TEXT("Invalid Saddle Gap cache at %s"),*Saddle::Directory());
					return FireTowerData::Mesh{};
				}
				return Loaded;
			}
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
			FString Directory;
			if (Streaming())
			{
				if (!Blended() || !RideSupport::Enabled() || CellDirectory().IsEmpty() ||
					(M5() && (FCString::Strifind(FCommandLine::Get(),TEXT("-FireTowerM3=")) || !LoadJunction(CellDirectory()))) ||
					FCString::Strifind(FCommandLine::Get(),TEXT("-FireTowerM1=")) ||
					FCString::Strifind(FCommandLine::Get(),TEXT("-FireTowerM2=")) ||
					FParse::Param(FCommandLine::Get(),TEXT("FireTowerCoarseDeck")) ||
					!LoadResident(CellDirectory(),Loaded,PlantingMask))
				{
					UE_LOG(LogTemp,Error,TEXT("FireTower%s rejected initial set"),M5()?TEXT("M5"):TEXT("M3"));
					return FireTowerData::Mesh{};
				}
				return Loaded;
			}
			if (FParse::Value(FCommandLine::Get(),TEXT("FireTowerM2="),Directory) ||
				FParse::Param(FCommandLine::Get(),TEXT("FireTowerM2")) ||
				FCString::Strifind(FCommandLine::Get(),TEXT("-FireTowerM2=")))
			{
				if (!Blended() || !RideSupport::Enabled() || Directory.IsEmpty() ||
					FCString::Strifind(FCommandLine::Get(),TEXT("-FireTowerM1=")) ||
					FParse::Param(FCommandLine::Get(),TEXT("FireTowerCoarseDeck")) ||
					!LoadResident(Directory,Loaded,PlantingMask))
				{
					UE_LOG(LogTemp,Error,TEXT("FireTowerM2 requires all four verified tiles, blended ride and refined pitch"));
					return FireTowerData::Mesh{};
				}
				return Loaded;
			}
			const bool Specified=FParse::Value(FCommandLine::Get(),TEXT("FireTowerM1="),Directory);
			if (Specified || FParse::Param(FCommandLine::Get(),TEXT("FireTowerM1")) ||
				FCString::Strifind(FCommandLine::Get(),TEXT("-FireTowerM1=")))
			{
				if (!Blended() || !RideSupport::Enabled() || Directory.IsEmpty() ||
					FParse::Param(FCommandLine::Get(),TEXT("FireTowerCoarseDeck")) || !LoadReplay(Directory,Loaded))
				{
					UE_LOG(LogTemp,Error,TEXT("FireTowerM1 requires -FireTowerRide -FireTowerBlend -FireTowerM1=<verified directory> and refined pitch"));
					return FireTowerData::Mesh{};
				}
				ReportReplay(Loaded,TEXT("offline"));
				return Loaded;
			}
#endif
			if (!Enabled() || !FireTowerBridge::LoadTile(Loaded, Blended())) return Loaded;
			if (Blended() && !BuildPlantingMask()) return FireTowerData::Mesh{};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
			if (RideSupport::Enabled() && !FParse::Param(FCommandLine::Get(),TEXT("FireTowerCoarseDeck")) &&
				!Loaded.RefinePavement())
			{
				UE_LOG(LogTemp,Error,TEXT("Fire Tower pavement subdivision failed"));
				return FireTowerData::Mesh{};
			}
			if (Blended() && FParse::Param(FCommandLine::Get(),TEXT("FireTowerM1Check")))
				ReportReplay(Loaded,TEXT("control"));
#endif
			UE_LOG(LogTemp, Display, TEXT("Fire Tower loaded %s, road %.3f m, net rise %.3f m"),
				Blended() ? TEXT("FireTower-TerrainBlend.ftm") : TEXT("FireTower.ftm"),
				Loaded.Samples.back().S, Loaded.Samples.back().Z);
			return Loaded;
		}();
		return Tile;
	}

	const FireTowerData::Mesh& Data() { return RootData(); }
    FireTowerData::Mesh& PlacementRoot()
    {
        check(Saddle::Expansion() && IsInGameThread());
        return RootData();
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	FireTowerData::Mesh& StreamRoot()
	{
		check(Streaming() && IsInGameThread());
		return RootData();
	}
#endif

	void Attach(FCounty& Map)
	{
		const auto& Tile = Data();
		const int32 Index = Saddle::IsNetwork() ? Saddle::AttachNetwork(Map,Tile) : FireTowerBridge::Append(Map,Tile);
		if (Index == INDEX_NONE || (M5() && !AppendBranch(Map,Index)) ||
			!FireTowerBridge::Start(Tile, Index, LaunchPose, Direction()))
		{
			UE_LOG(LogTemp, Error, TEXT("Fire Tower cannot initialize QT or verify the start. Check Saved/FireTowerRide and the load diagnostic. Exiting."));
			FPlatformMisc::RequestExit(false);
			return;
		}
		RideEdge = Index;
		UE_LOG(LogTemp, Display, TEXT("%s index=%d direction=%d startCm=%s"),
			Saddle::Enabled() ? *Saddle::Name() : TEXT("Fire Tower QT"), Index, Direction(), *LaunchPose.GetLocation().ToString());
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
		if (M5()) return SpawnOn(RideEdge,Station,TravelDirection,Out);
		FTransform Pose;
		if (!Ready() || !FireTowerBridge::Spawn(Data(), RideEdge, Station, TravelDirection, Pose) ||
			!RideSupport::AlignSpawn(Pose)) return false;
		Out = Pose;
		return true;
	}

	static void Provenance(FCountyPosition& Road,FVector P)
	{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (Road.RoadId)
		{
			if (Saddle::Enabled())
			{
				Road.SurfaceOwner=Saddle::Cell(P);
				Road.SurfaceGeneration=Saddle::IsNetwork() ? Saddle::Generation(Road.SurfaceOwner) : 1;
				return;
			}
			Road.SurfaceOwner=int32(FireTowerData::Owner(P.X,P.Y));
			Road.SurfaceGeneration=CellGeneration(Road.SurfaceOwner);
		}
#endif
	}

	FCountyPosition Locate(FVector P, FVector Heading, const FCountyPosition& Last, bool bFootprint)
	{
		auto Road = FireTowerBridge::Locate(Data(), RideEdge, P, Heading, Last, bFootprint);
		Provenance(Road,P);
		// Edge zero identifies Valley Store in the original graph.
		if (!Road.bValid) Road.Edge = INDEX_NONE;
		return Road;
	}

	CountySurface::FHit Probe(FVector P, FVector Heading, const FCountyPosition& Last)
	{
		auto Hit = FireTowerBridge::Probe(Data(), Edge(), P, Heading, Last);
		Provenance(Hit.Road,P);
		if (!Hit.Road.bValid) Hit.Road.Edge = INDEX_NONE;
		return Hit;
	}

#include "FireTowerRecovery.inl"
}
