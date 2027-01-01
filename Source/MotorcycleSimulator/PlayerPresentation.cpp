#include "PlayerExperience.h"
#include "AssistedRide.h"
#include "CanvasItem.h"
#include "CountyArt.h"
#include "CountyLoading.h"
#include "CountyMap.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/HUD.h"
#include "MotorcyclePawn.h"
#include "RiderController.h"
#include "Styling/CoreStyle.h"

void FPlayerExperience::Shutdown()
{
	Cues.Reset();
	MenuMusic.Reset();
	Save();
}

bool FPlayerExperience::Draw(AHUD& HUD,UCanvas& Canvas,const AMotorcyclePawn& Bike)
{
	if (!IsOpen()) return false;
	if (Garage05::On())
	{
		if (Screen==EScreen::Map) { Survey.Draw(Canvas,Bike); return true; }
		if (IsTitle()) { DrawGarage(Canvas); return true; }
	}
	if (Screen==EScreen::Map)
	{
		if (const auto* Atlas=PC->GetCountyMap())
		{
			Atlas->Draw(HUD,Canvas,Bike,true);
			if (Atlas->Fade>0.f)
				HUD.DrawRect(FLinearColor(0,0,0,FMath::SmoothStep(.12f,1.f,Atlas->Fade)),0,0,Canvas.SizeX,Canvas.SizeY);
		}
		return true;
	}
	if (Screen==EScreen::Pause)
	{
		Menu.Draw(*PC,HUD,Canvas,bPad,bLost);
		return true;
	}
	const float W=Canvas.SizeX,H=Canvas.SizeY,S=FMath::Min(W/1600,H/900);
	if (S<=0) return true;
	auto Box=[&](float X,float Y,float Width,float Height,FLinearColor C){ HUD.DrawRect(C,X,Y,Width,Height); };
	auto Label=[&](const TCHAR* T,float X,float Y,float Pt,FLinearColor C)
	{
		FCanvasTextItem Item(FVector2D(X,Y),FText::FromString(T),
			FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),FMath::Max(6,FMath::RoundToInt(Pt))),C);
		Item.bCentreX=!bReady;
		Item.Font=GEngine->GetMediumFont();
		Canvas.DrawItem(Item);
	};
	if (!bReady)
	{
		CountyLoading::Paint(W,H,Box,Label);
		return true;
	}
	const FLinearColor Mint(.13f,.92f,.74f),Gold(1,.6f,.18f),White(.98f,.99f,1);
	// Share exact pixel edges. Even a fractional overlap double-blends vertical
	// seams on the title when the frame width is not divisible by the strip count.
	constexpr int32 Strips=384;
	int32 Left=0;
	for (int32 I=0;I<Strips;++I)
	{
		const float Opacity=1.f-FMath::SmoothStep(.04f,.67f,(I+.5f)/Strips);
		if (Opacity<=0.f) break;
		const int32 Right=FMath::RoundToInt((I+1)*W/Strips);
		if (Right>Left) Box(Left,0,Right-Left,H,FLinearColor(.002f,.009f,.016f,.83f*Opacity));
		Left=Right;
	}
	const float X=.072f*W,Y=.5f*H;
	CountyCartography::FArt Art(Canvas,S);
	auto Line=[&](float A,float B,float C,float D){ Art.Line({X+A*S,Y+B*S},{X+C*S,Y+D*S},3*S,Mint); };
	Art.Disc({X+82*S,Y-219*S},9*S,Gold);
	Line(0,-194,21,-214); Line(21,-214,37,-201); Line(25,-194,55,-221); Line(55,-221,83,-194);
	const float Right=X+Art.Measure(TEXT("COUNTY"),77).X-6*S;
	Art.Line({X+83*S,Y-194*S},{Right,Y-194*S},3*S,Mint);
	Art.Flush();
	Label(TEXT("FLINT"),X-6*S,Y-187*S,114*S,White);
	Label(TEXT("COUNTY"),X-4*S,Y-37*S,77*S,White);
	const TCHAR* Subtitle=TEXT("M O T O R C Y C L E    S I M U L A T O R");
	const float SubtitleX=Right-Art.Measure(Subtitle,13).X;
	Box(X,Y+103*S,FMath::Max(0.f,SubtitleX-X-19*S),3*S,Gold);
	Label(Subtitle,SubtitleX,Y+91*S,13*S,White);
	const float Pulse=.78f+.21f*FMath::Sin(3.2f*Age);
	Box(X,Y+208*S,5*S,31*S,Mint*Pulse);
	Label(TEXT("PRESS ANY BUTTON TO START"),X+23*S,Y+207*S,18*S,FLinearColor(1,1,1,Pulse));
	if (Transition>0) Box(0,0,W,H,FLinearColor(0,0,0,Transition/.36f));
	return true;
}

void FPlayerExperience::DrawOverlay(AHUD& HUD,UCanvas& Canvas,const AMotorcyclePawn& Bike)
{
	if ((!bEnabled && ArrivalSeconds<=0.f) || IsOpen() || PC->IsTuningOpen()) return;
	const float W=Canvas.SizeX,H=Canvas.SizeY,S=FMath::Min(W/1600,H/900);
	if (ArrivalSeconds>0.f && !PC->HidePanels() && !Bike.IsInspecting() && !PC->ShowTelemetry() &&
		!Bike.GetRide().IsCrashed() && !Bike.GetRide().IsStranded())
	{
		const float Alpha=FMath::Min(1.f,ArrivalSeconds*2);
		CountyCartography::FArt Art(Canvas,S);
		const float Width=Art.Measure(Arrival,15).X+54*S,Top=H-128*S;
		if(Garage05::On()) Garage05::RidingNotice(Canvas,Arrival,TEXT(""),TEXT(""),true);
		else
		{
			Art.Panel({(W-Width)*.5,Top},{Width,42*S},8*S,FLinearColor(.002f,.013f,.021f,.88f*Alpha));
			Art.Disc({(W-Width)*.5+17*S,Top+21*S},4*S,FLinearColor(.1f,.92f,.74f,Alpha));
			Art.Label(Arrival,{W/2+6*S,Top+21*S},15,FLinearColor(1,1,1,Alpha),.5);
		}
	}
	if (Transition>0) HUD.DrawRect(FLinearColor(0,0,0,Transition/.38f),0,0,W,H);
}
