#pragma once
#include "CoreMinimal.h"

class AHUD;
class AMotorcyclePawn;
class UCanvas;
struct FCountyPosition;

// Per-local-rider discovery and optional directions. Navigation has no write access to the bike.
struct FCountyMap
{
	FCountyMap();
	void Track(const AMotorcyclePawn& Bike);
	FString Location(const FCountyPosition& Position) const;
	int32 HomeNode(const FCountyPosition& Position) const;
	int32 Count() const { return Discovered; }
	bool bHome = false;
	void Draw(AHUD& HUD, UCanvas& Canvas, const AMotorcyclePawn& Bike, bool bExpanded) const;

private:
	struct FChartRoad
	{
		TArray<FVector2D> Points;
		bool bVisited = false;
	};
	TArray<FChartRoad> Roads;
	FBox2D Bounds = FBox2D(ForceInit);
	TArray<double> ToHome;
	TArray<int32> HomeEdge;
	FString File;
	int32 Discovered = 0;
	int32 LastReset = INDEX_NONE;
	int32 LastRoad = INDEX_NONE;
	double EntryD = 0.;
	double LastD = 0.;
};
