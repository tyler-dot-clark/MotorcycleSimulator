#pragma once
#include "FlintScene.h"

// Metres, X east, Y south. Sample tangents are unit length in plan view.
struct FCountyEdge
{
	FString Id; // two letters e.g. AB. Travel A to B increases D.
	FString Name;
	int32 A=0, B=0;
	double Length=0.;
	TArray<FFlintPoint> Samples;
	FFlintPoint At(double D) const;
	double Grade(double D) const;
	int32 Other(int32 Node) const { return Node==A ? B : A; }
	FFlintPoint Out(int32 Node,double Distance) const; // points away from Node
	bool bLot=false; // paved apron at A end, right of road
	bool bBridge=false; // centered at X=0
};
struct FCountyNode
{
	FString Id; // single letter
	FString Name;
	FVector P;
	TArray<int32> Edges;
	TArray<FVector> Polygon;
};
struct FCountyPosition
{
	int32 Edge=0, Node=INDEX_NONE, Direction=1;
	double D=0., Offset=0., Z=0., Grade=0.;
	bool bValid=false, bLot=false, bWorks=false;
	// Optional experimental contact provenance. No permissions on legacy data.
	uint8 RoadId=0, SurfaceRole=0, MaterialId=0, Recovery=0;
	int32 SurfaceOwner=INDEX_NONE, SurfaceGeneration=0;
};
struct FCounty
{
	TArray<FCountyNode> Nodes;
	TArray<FCountyEdge> Edges;
	double Length=0.;
	static const FCounty& Get();
	FCounty();
	int32 FindEdge(const TCHAR* Id) const;
	int32 FindNode(const TCHAR* Id) const;
	FCountyPosition Locate(FVector P,FVector Heading,const FCountyPosition& Last,bool bFootprint=false) const;
	FTransform Spawn(int32 Edge,double Distance,int32 Direction=1) const;
	double Ground(FVector P) const;
	double Clearance(FVector P) const;
private:
	TMap<FIntPoint,TArray<FIntPoint>> Grid;
	FCountyPosition Nearest(FVector P, bool bSurface, int32 Prefer) const;
};
namespace County
{
	constexpr double Cut=18., HalfWidth=5.5;
	bool Enabled();
	bool Enhanced();
	bool Showcase();
	void BuildDetails(FFlintScene& S);
	void QueueHedgerow(FFlintScene& S,FVector P,double HeightM,double YawDeg);
	void DressDrive(FFlintScene& S,FFlintPoint Site,double Side,int32 Style);
	void Reflector(FFlintScene& S,FVector P,FVector Q);
	void BuildRoads(FFlintScene& S);
	void BuildPlaces(FFlintScene& S);
	void BuildTerrain(FFlintScene& S);
	double Slope(FVector P); // rise/run on the rendered triangle
	bool TerrainPoint(FVector P,double& Z,FVector& Face);
	constexpr double WaterZ=-6.;
	FVector RoadToe(const FFlintPoint& Site,double Side);
	struct FFillet { FVector A,B,C,D; };
	const TArray<FFillet>& Fillets();
	double ForestCover(FVector P); // 0..1, P.Z in metres
	void BuildRock(FFlintScene& S);
#if WITH_DEV_AUTOMATION_TESTS
	bool VerifyTerrain();
#endif
	void BuildForest(FFlintScene& S);
}
