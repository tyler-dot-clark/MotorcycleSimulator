#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class AHUD;
class AMotorcyclePawn;
class ARiderController;
class FCountyImagery;
class UCanvas;
struct FCountyPosition;
struct FInputKeyEventArgs;

// X east, Y south in metres. Viewport coordinates are physical pixels, north up.
struct FCountyProjection
{
	FVector2D Center=FVector2D::ZeroVector;
	FVector2D Size={1600.,900.};
	double Scale=1.;
	static FVector2D ToMetres(FVector Cm) { return FVector2D(Cm)*.01; }
	FVector2D Project(FVector2D M) const { return (M-Center)*Scale+Size*.5; }
	FVector2D Unproject(FVector2D Px) const { return (Px-Size*.5)/Scale+Center; }
	bool Clip(FVector2D& A,FVector2D& B) const;
};

// Local rider discovery, atlas camera and destination picker. The pawn owns all movement.
struct FCountyMap
{
	FCountyMap();
	~FCountyMap();
	void Track(const AMotorcyclePawn& Bike);
	FString Location(const FCountyPosition& Position) const;
	int32 Count() const { return Discovered; }
	void Draw(AHUD& HUD, UCanvas& Canvas, const AMotorcyclePawn& Bike, bool bExpanded) const;
	void Begin(ARiderController& PC,bool bUsingPad);
	void ClearInput();
	bool Input(ARiderController& PC,const FInputKeyEventArgs& Event);
	bool Back(bool bClose);
	bool Advance(ARiderController& PC,float Dt);
	int32 Pick(FVector2D Px) const;
	double FitScale() const;
	double MaxScale() const;

	FCountyProjection View;
	FVector2D Cursor={-1.,-1.};
	int32 Selected=INDEX_NONE;
	bool bPad=false,bConfirm=false,bAccept=false,bOverlay=true,bReduced=false;
	float Clock=0.f,Fade=0.f;
	FString Error;
	// Hit geometry follows last frame's actual collision-adjusted art.
	mutable FBox2D Card=FBox2D(ForceInit),Action=FBox2D(ForceInit),Cancel=FBox2D(ForceInit),Accept=FBox2D(ForceInit);
	mutable TArray<FVector2D> Pins;

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend struct FAtlasVerification;
	friend struct FAtlasAudit;
	friend struct FAtlasEndurance;
	friend struct FAtlasRejectTest;
#endif
	void SetTarget(FVector2D M,double Scale);
	void Zoom(double Factor,FVector2D Anchor);
	void Focus(int32 Index);
	void SelectTowards(FVector2D Direction);
	void Choose();
	bool DispatchInput(ARiderController& PC,const FInputKeyEventArgs& Event);
	void Pointer(ARiderController& PC);
	void Pan(FVector2D Delta);
	bool bDrag=false,bMoved=false,bDeparting=false;
	FVector2D Target=FVector2D::ZeroVector,PressAt=FVector2D::ZeroVector,Stick=FVector2D::ZeroVector;
	double TargetScale=1.;
	float Gas=0.f,Brake=0.f;
	TSet<FKey> Keys;
	mutable TSharedPtr<FCountyImagery> Imagery;
	struct FChartRoad
	{
		TArray<FVector2D> Points;
		TArray<FVector2D> Lods[5];
		FBox2D Range=FBox2D(ForceInit);
		bool bVisited = false;
	};
	TArray<FChartRoad> Roads;
	FBox2D Bounds = FBox2D(ForceInit);
	void SaveDiscovery();
	bool WriteDiscovery() const;
	double DiscoveryRetryAt=0.; // Real seconds, zero when clean
	FString File;
	int32 Discovered = 0;
	int32 LastReset = INDEX_NONE;
	uint32 LastMotionEpoch = 0;
	int32 LastRoad = INDEX_NONE;
	double EntryD = 0.;
	double LastD = 0.;
};
