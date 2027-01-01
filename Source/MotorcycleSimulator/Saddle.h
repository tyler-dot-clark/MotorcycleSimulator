#pragma once
#include "CoreMinimal.h"
#include "Misc/Paths.h"

// Set once when binding a verified Yard07 scene on the game thread.
namespace Farm3E
{
    inline int32 Stage=0;
    inline bool Roadside()
    {
        static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("Roadside01"));
        return Enabled;
    }
}
inline bool Farm3EActive() { return Farm3E::Stage==3; }

namespace FireTowerData { class Mesh; }
struct FCounty;

// Opt-in Development ride. All coordinates in east/south/up metres until the UE boundary.
namespace Saddle
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Read-only scheduling hint for optional plant uploads on the game thread.
    inline uint64 RearSubmission=MAX_uint64;
#endif
#if WITH_DEV_AUTOMATION_TESTS
    // Hold the preceding frame's residency while the camera moves into place.
    inline bool HoldWindow=false;
    inline bool TraceChanges=false;
    // Single R07 game world, written on the game thread only.
    inline uint64 MirrorFrame=MAX_uint64, ForestFrame=MAX_uint64;
    inline int32 ForestLive=0, ForestAdded=0, ForestRemoved=0, ResidentBlocks=0;
    bool SaveSweep();
#endif
	bool Enabled();
	// Only the standalone Editor game has the reviewed vegetation, shadow
	// bindings and an isolated renderer. Never switch the host editor or PIE.
	inline bool Performance02()
	{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		static const bool Requested=FParse::Param(FCommandLine::Get(),TEXT("Performance02")) &&
			FParse::Param(FCommandLine::Get(),TEXT("Performance01")) &&
			FParse::Param(FCommandLine::Get(),TEXT("Vegetation06"));
		return Requested && !GIsEditor && FApp::IsGame() && Enabled();
#else
		return false;
#endif
	}
	inline bool Performance021()
	{
		static const bool Requested=FParse::Param(FCommandLine::Get(),TEXT("Performance021")) &&
			!FParse::Param(FCommandLine::Get(),TEXT("P2VSM"));
		return Requested && Performance02();
	}
	// Regional Map C cache. Axis stations are global, county edge distances
	// are local to the included portion of a particular road.
	struct FRoad
	{
		uint32 Road=0, First=0, Count=0;
		double Begin=0., End=0., Length=0., HalfWidth=0.;
		FString Name, SegmentKey;
		uint32 SourceId=0;
		int32 A=0, B=0, JA=0, JB=0;
		int32 Edge=INDEX_NONE, StartNode=INDEX_NONE, EndNode=INDEX_NONE;
		bool bFourLane=false, bSharedExit=false, bHighwayArm=false;

		// Local station in metres. Positive to the rider's right. Use the
		// outer through lane for entry and recovery in either direction.
		double DriveOffset(double Local,double Fallback) const
		{
			if (bFourLane) return HalfWidth*.75;
			if (bSharedExit) return FMath::Lerp(1.55,Fallback,FMath::SmoothStep(10.,34.,Local));
			return Fallback;
		}
	};
	struct FSurfaceInfo
	{
		uint32 Road, Junction, Material, Role;
	};
	bool IsNetwork();
	bool IsPilot();
	bool IsHymnal();
	bool HasLivingCover();
	bool IsShadeTree(float X,float Y);
	void ApplyLivingCover(uint32 Vertex,FLinearColor& Color,FVector2D& Ground);
	uint8 Cover(uint32 Vertex);
	uint32 PlaceRoad(FName Place);
	const TArray<FRoad>& Roads();
	const FRoad* ByRoad(uint32 Road);
	const FRoad* AtStation(double S);
	const FSurfaceInfo& FaceInfo(uint32 Face);
	int32 AttachNetwork(FCounty& Map,const FireTowerData::Mesh& Data);
	int32 JunctionNode(int32 Junction);
	// Game-thread only. Reload missing pinned resources before accepting input.
	bool Expansion();
	bool Expansion02();
	bool Roads01();
    struct FLivingPart { float Kind,Seed,X,Y,DX,DY,W,D; };
    struct FPowerNode
    {
        FVector P=FVector::ZeroVector,Arm=FVector::ZeroVector;
        double H=0.;
        int32 Kind=0;
        uint32 Seed=0;
        bool IsMast() const { return Kind==3 || Kind==4; }
    };
    struct FPowerSpan { int32 A,B; double Sag; bool bDrop; };
    struct FPowerNetwork
    {
        TArray<FPowerNode> Nodes;
        TArray<FPowerSpan> Spans;
    };
    const FPowerNetwork& LivingPower();
    bool LivingCounty();
    uint8 LivingUse(double X,double Y);
    bool OnPrivateDrive(double X,double Y);

    // Surveyed private access. Indexed once by the original terrain face, which
    // has the same ID in the root mesh and every resident contact page.
    struct FAccessFace { uint32 Parent,Code; FVector V[3]; };
    const TArray<FAccessFace>& AccessFaces();
    uint32 AccessAt(uint32 Parent,double X,double Y,double& Z,double& NX,double& NY,double& NZ);
    bool AdjustAccessTree(float& X,float& Y);

    const TArray<FLivingPart>& LivingParts();
    const TArray<FVector>& LivingGravel();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    void AddRanchSurface(TConstArrayView<FVector> Gravel,const FTransform& Frame,const FBox& Footprint);
#endif
    const TArray<FVector3f>& LivingRowsData();
    bool ExpansionSettled();
	bool CheckInput(const TCHAR* Name,uint32 Observed,uint32 Legacy);
    void BeginContactRide();
    bool PinCells(FVector CurrentM,FVector SafeM,const FVector* PendingM=nullptr,FVector VelocityMps=FVector::ZeroVector);
	bool PinnedQuery(const FBox& BoundsCm);
	int32 Generation(int32 Id);
	uint64 CellBytes(int32 Id);
#if WITH_DEV_AUTOMATION_TESTS
	bool SetCellLive(int32 Id,bool bLive);
#endif
	const FString& Directory();
	const FString& Id();
	const FString& Name();
	int32 Layer();
	bool OmitCaster(const TCHAR* Category);
	double MinStation();
	double MaxStation();
	double StartStation(int32 Direction);
	int32 Cell(FVector PositionM);
	bool Load(FireTowerData::Mesh& Data);
	bool SurveyActive();
	void EndSurvey();
}
