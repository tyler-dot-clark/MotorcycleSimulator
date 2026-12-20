#pragma once
#include "County.h"

// Surveyed county metres, east and south. The drawing datum (256,720) is
// registered to the KL station 64 frame. Use P() for all construction.
namespace Works
{
	inline constexpr double PadW=145., PadE=265., PadN=525., PadS=605.;
	inline constexpr double RingX=183., RingY=565., RingRadius=20.;
	inline constexpr double ShopW=212., ShopE=237., ShopN=625., ShopS=641.;
	inline constexpr double ApronN=PadS, ApronS=ShopN;
	inline constexpr double StraightX=110., StraightWidth=10., ReturnX=131., ReturnWidth=8.;
	inline constexpr double ZeroY=580., FinishY=280., NorthY=120., SouthY=602.;
	inline constexpr double LoopRadius=(ReturnX-StraightX)*.5;
	inline constexpr double GravelW=148., GravelE=188., GravelN=618., GravelS=633.;
	inline constexpr double UphillX=158., DownhillX=184., GradeWidth=8., CrestY=396.;
	inline constexpr double Grade=.05, ToeY=510., Ease=20., TopY=410.;
	inline constexpr double DriveX=280., GateY=660., MouthY=687., BendY=643., BendRadius=28.;
	inline constexpr double DriveY=BendY-BendRadius, DriveWidth=7.;
	inline constexpr int32 StartCount=5;
	FVector P(double X,double Y,double H=0.);
	FTransform Start(int32 Index); // apron, pad, straight, incline, gravel. Ground metres.
	FFlintPoint Exit(double D);
	double ExitLength();
	bool Inside(FVector Point); // includes the recovery verge
	bool Paved(FVector Point); // all hardstand including the loose strip
	bool Locate(FVector Point,FVector Heading,const FCountyPosition& Last,bool bFootprint,FCountyPosition& Out);
	bool Sample(FVector Point,double& Z,FVector& Normal,double& Grip,bool& bLoose);
	bool GradeLand(FVector Point,double& Z);
	double GradeLimit(FVector Point,double Natural);
	bool Clear(FVector Point,double Margin);
	void Build(FFlintScene& S);
	void Verge(FFlintScene& S,FVector A,FVector B,FVector C,FLinearColor Tint,FVector Distances);
	void Support(TArray<FVector>& Verts,TArray<int32>& Indices);
}
