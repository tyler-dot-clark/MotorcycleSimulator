#pragma once
#include "CoreMinimal.h"

class UStaticMesh;
class UMaterialInterface;
class AActor;

// Local metres. P.Z is the deck height, T and R are horizontal. Colors are linear.
struct FFlintPoint
{
	FVector P;
	FVector T;  // unit forward tangent
	FVector R;  // unit right
	double D;   // distance from start in metres
};
enum class ECountyLayer : uint8
{
	Base, Ground, Asphalt, Gravel, Rock, Water, Wood, Concrete, Brick, Metal, Count
};

struct FFlintScene
{
	struct FFlintImpl& Impl; // internals reserved
	const TArray<FFlintPoint>& Road; // closed loop, points ~3 m apart, no duplicate end
	double Length;
	bool bCastLandscapeShadows = false;
	ECountyLayer Layer=ECountyLayer::Base;
	TArray<FTransform> Hedgerow;
	FFlintPoint At(double D) const; // wraps
	double RoadDistance(FVector P) const; // xy only to nearest centerline
	static double RiverX(double Y); // banks start 22m either side, end 32m
	bool Settlement(FVector P) const; // reserved building lots
	void Reserve(FVector P, double Radius); // marks building lot for tree exclusion
	void GroundTile(FIntPoint Index, int32 Width, int32 Height, struct FProcMeshSection&& Section);
	void Plant(FName Model, const FTransform& Transform, const TArray<FVector>& Vertices, const TArray<FLinearColor>& Colors,
		FName RenderGroup=NAME_None);
	void Box(FVector P, FVector Size, FLinearColor Color, double Yaw = 0., bool bBlock = false,ECountyLayer Contact=ECountyLayer::Base);
	void Obstacle(FVector P,FVector Size,double Yaw=0.,ECountyLayer Contact=ECountyLayer::Base);
	void Beam(FVector A, FVector B, double Width, double Height, FLinearColor Color, bool bBlock = false,ECountyLayer Contact=ECountyLayer::Base); // local Y width, Z height
	void Cylinder(FVector P, double Radius, double Height, FLinearColor Color, bool bBlock = false);
	void Rod(FVector A, FVector B, double Radius, FLinearColor Color); // cylinder
	void Tri(FVector A, FVector B, FVector C, FLinearColor Color); // two-sided, auto shade, grouped mesh
	void Quad(FVector A, FVector B, FVector C, FVector D, FLinearColor Color); // corners in order
	void Paving(FVector A,FVector B,FVector C,FVector D,FLinearColor Color,FVector Lane);
	void PavingTriangle(FVector A,FVector B,FVector C,FLinearColor Color,FVector Offsets,double Edge);
	AActor& Owner() const;
	void Text(FVector P, double FacingYaw, double Height, const FString& Value, FLinearColor Color, double FitWidthM=0.); // facing yaw 180 visible from -X
};

struct FFlintRoute
{
	TArray<FFlintPoint> Road;
	double Length = 0.;
	TArray<double> Stations;
	FFlintRoute();
	bool bValley = false;
	double Grade(double D) const;
	FFlintPoint At(double D) const;
	FFlintPoint Nearest(FVector P) const;
	int32 Sector(double D) const;
	const TCHAR* Name(int32 Index) const;
	FTransform Spawn(double D) const;
	static const FFlintRoute& Get();
};
void BuildFlintGroves(FFlintScene& S);
void BuildFlintWater(FFlintScene& S);
void BuildFlintHomes(FFlintScene& S);
void BuildFlintRoad(FFlintScene& S);
void CreateFlintScene(AActor& Owner, UStaticMesh* Cube, UStaticMesh* Cylinder, UMaterialInterface* Base);
