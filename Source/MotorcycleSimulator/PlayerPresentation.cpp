#include "PlayerExperience.h"
#include "AssistedRide.h"
#include "CanvasItem.h"
#include "Components/AudioComponent.h"
#include "CountyLoading.h"
#include "CountyMap.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/HUD.h"
#include "Kismet/GameplayStatics.h"
#include "MotorcyclePawn.h"
#include "RiderController.h"
#include "Sound/SoundWaveProcedural.h"
#include "Styling/CoreStyle.h"

namespace
{
	constexpr int32 AmbienceSampleRate=24000;
	USoundWaveProcedural* Wave()
	{
		auto* Sound=NewObject<USoundWaveProcedural>();
		Sound->SetSampleRate(AmbienceSampleRate);
		Sound->NumChannels=1;
		Sound->Duration=INDEFINITELY_LOOPING_DURATION;
		Sound->bProcedural=true;
		return Sound;
	}
	void FillAir(USoundWaveProcedural& Sound)
	{
		// Two bands of filtered noise, modulated independently for a quiet breeze.
		static const TArray<int16> Air=[]()
		{
			TArray<int16> Samples;
			FRandomStream Wind(271);
			float Low=0,High=0;
			for (int32 I=0;I<8*AmbienceSampleRate;++I)
			{
				const float T=I/float(AmbienceSampleRate),Noise=Wind.FRandRange(-1.f,1.f);
				Low+=.045f*(Noise-Low);
				High+=.28f*(Noise-High);
				Samples.Add(int16(4400.f*Low*(.8f+.19f*FMath::Sin(T*UE_PI*.5f))+
					810.f*(High-Low)*(.8f+.18f*FMath::Sin(T*UE_PI*.75f))));
			}
			return Samples;
		}();
		if (Sound.GetAvailableAudioByteCount()<AmbienceSampleRate) Sound.QueueAudio((const uint8*)Air.GetData(),Air.Num()*2);
	}
}

void FPlayerExperience::Shutdown()
{
	Save();
	if (auto* Audio=Ambient.Get()) Audio->Stop();
}

void FPlayerExperience::UpdateAmbience()
{
	if (!FApp::CanEverRender() || !GEngine || !GEngine->UseSound()) return;
	if (!Ambient.IsValid())
	{
		auto* Air=Wave();
		FillAir(*Air);
		Ambient=UGameplayStatics::SpawnSound2D(PC,Air,.001f);
	}
	if (auto* Audio=Ambient.Get())
	{
		if (auto* Air=Cast<USoundWaveProcedural>(Audio->GetSound())) FillAir(*Air);
		Audio->SetVolumeMultiplier(Settings.Master*Settings.Environment*(IsTitle() ? .84f : IsOpen() ? .08f : .32f));
	}
}

void FPlayerExperience::Play(bool bAccept)
{
	if (!GEngine || !GEngine->UseSound() || Settings.Master*Settings.Interface<=0.f) return;
	auto* Sound=Wave();
	TArray<int16> Samples;
	for (int32 I=0;I<AmbienceSampleRate/10;++I)
	{
		const float T=I/float(AmbienceSampleRate),P=T*UE_TWO_PI*(bAccept ? 660 : 445);
		Samples.Add(int16(5400.f*(FMath::Sin(P)+.24f*FMath::Sin(P*2.02f))*FMath::Min(1.f,T*1300)*FMath::Exp(-T*(bAccept ? 48 : 95))));
	}
	Sound->QueueAudio((const uint8*)Samples.GetData(),Samples.Num()*2);
	if (auto* Audio=UGameplayStatics::SpawnSound2D(PC,Sound,Settings.Master*Settings.Interface))
		Audio->FadeOut(.12f,0.f);
}

bool FPlayerExperience::Draw(AHUD& HUD,UCanvas& Canvas,const AMotorcyclePawn& Bike)
{
	if (!IsOpen()) return false;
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
	auto Line=[&](float A,float B,float C,float D){ HUD.DrawLine(X+A*S,Y+B*S,X+C*S,Y+D*S,Mint,3*S); };
	Line(0,-190,21,-210); Line(21,-210,37,-197); Line(25,-190,55,-217); Line(55,-217,83,-190);
	Label(TEXT("N O R T H    A L A B A M A"),X+106*S,Y-213*S,13*S,Mint);
	Label(TEXT("FLINT"),X-6*S,Y-179*S,109*S,White);
	Label(TEXT("COUNTY"),X-4*S,Y-37*S,77*S,White);
	Box(X,Y+103*S,55*S,3*S,Gold);
	Label(TEXT("M O T O R C Y C L E    S I M U L A T O R"),X+74*S,Y+91*S,13*S,White);
	const float Pulse=.78f+.21f*FMath::Sin(3.2f*Age);
	Box(X,Y+208*S,5*S,31*S,Mint*Pulse);
	Label(TEXT("PRESS ANY BUTTON TO START"),X+23*S,Y+207*S,18*S,FLinearColor(1,1,1,Pulse));
	Label(TEXT("DEVELOPMENT    /    0.4.22"),X,H-57*S,11*S,FLinearColor(.65f,.79f,.82f));
	if (Transition>0) Box(0,0,W,H,FLinearColor(0,0,0,Transition/.36f));
	return true;
}

void FPlayerExperience::DrawOverlay(AHUD& HUD,UCanvas& Canvas,const AMotorcyclePawn& Bike)
{
	if ((!bEnabled && ArrivalSeconds<=0.f) || IsOpen() || PC->IsTuningOpen() || PC->HidePanels()) return;
	const float W=Canvas.SizeX,H=Canvas.SizeY,S=FMath::Min(W/1600,H/900);
	if ((ArrivalSeconds>0.f || Hint>0.f) && !Bike.IsInspecting() && !PC->ShowTelemetry() &&
		!Bike.GetRide().IsCrashed() && !Bike.GetRide().IsStranded())
	{
		const float Alpha=FMath::Min(1.f,FMath::Max(ArrivalSeconds,Hint)*2);
		const float Width=(ArrivalSeconds>0.f ? 464.f : 412.f)*S;
		HUD.DrawRect(FLinearColor(.002f,.013f,.021f,.88f*Alpha),W/2-Width*.5,H*.078f,Width,52*S);
		HUD.DrawRect(FLinearColor(.1f,.92f,.74f,Alpha),W/2-Width*.5,H*.078f,4*S,52*S);
		const TCHAR* Message=bPad ? TEXT("Hold BACK and tap X to start") : TEXT("Start engine     /     I   or   BACK + X");
		FCanvasTextItem Item(FVector2D(W/2,H*.078f+26*S),FText::FromString(ArrivalSeconds>0.f ? *Arrival : Message),
			FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),FMath::Max(6,FMath::RoundToInt(16*S))),FLinearColor(1,1,1,Alpha));
		Item.bCentreX=Item.bCentreY=true;
		Item.Font=GEngine->GetMediumFont();
		Canvas.DrawItem(Item);
	}
	if (Transition>0) HUD.DrawRect(FLinearColor(0,0,0,Transition/.38f),0,0,W,H);
}
