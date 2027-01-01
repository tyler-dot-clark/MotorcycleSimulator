#pragma once
#include "CountyMap.h"
#include "FlintAtlasCues.h"

class FPlayerExperience;
namespace Garage05
{
	inline bool On() { static const bool Active=FParse::Param(FCommandLine::Get(),TEXT("Garage05")); return Active; }
	inline bool Test() { return On() && FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("GarageCheck")); }
	struct FSettings
	{
		bool Reduced=false,Contrast=false;
		int32 Text=100,Pad=0;
		void Load();
		void Save() const;
	};
	FSettings& Options();
	void RidingNotice(UCanvas& Canvas,const FString& Message,const FString& Key=TEXT(""),const FString& Action=TEXT(""),bool Raised=false);
#if WITH_DEV_AUTOMATION_TESTS
	extern bool PreviewRecovery;
#endif
	struct FFocus
	{
		int32 Index=-1;
		double Start=0.,From=0.,At=0.;
		double Step(int32 I,double Duration);
	};
	struct FSurvey
	{
		struct FLayer { int32 Kind; FString Name; FBox2D Box{ForceInit}; TArray<FVector2D> Points; };
		struct FEntry { FString Name,Label,Group,Info; FVector2D Anchor; };
		TArray<FLayer> Layers;
		TSharedPtr<struct FContourCache> Contours;
#if WITH_DEV_AUTOMATION_TESTS
		bool ReferenceContours=false;
		int32 Profile=0;
#endif
		TArray<FEntry> Entries;
		TArray<int32> Filtered;
		FCountyProjection View;
		FVector2D Goal{},Mouse{},Stick{};
		double Scale=1.,Gas=0.,Brake=0.,Repeat=0.;
		bool Legend=true,Index=false,Type=false,Grab=false,Pad=false,Deflected=false;
		int32 Group=0,Row=0,Focus=-1,Letter=0,First=0,StepY=0;
		FString Query;
		TSet<FKey> Held;
		TArray<TPair<FBox2D,int32>> Hits;
		bool Load();
		void Clear();
		void Begin(ARiderController& PC);
		void Filter();
		void Select(int32 Id);
		void Center(FVector2D P);
		void Zoom(double K,FVector2D P);
		bool Input(ARiderController& PC,const FInputKeyEventArgs& Event);
		void Tick(ARiderController& PC,float Dt);
		void Draw(UCanvas& Canvas,const AMotorcyclePawn& Bike);
	};
}
