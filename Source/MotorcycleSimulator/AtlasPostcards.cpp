#include "PracticeGameMode.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "County.h"
#include "MotorWorks.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

// Screen captures from the same baked county, at deliberately chosen views. Local
// frontage coordinates in metres except for the dam and the overhead survey views.
void StartAtlasPostcards(APracticeGameMode* Mode)
{
	auto* World=Mode->GetWorld();
	auto* PC=World->GetFirstPlayerController();
	PC->GetHUD()->bShowHUD=false;
	PC->GetPawn()->SetActorHiddenInGame(true);
	PC->GetPawn()->SetActorTickEnabled(false);
	auto* Cam=World->SpawnActor<ACameraActor>();
	PC->SetViewTarget(Cam);
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,PC,Cam,Tick=0](UWorld* W,ELevelTick,float) mutable
	{
		if(W!=Mode->GetWorld() || FScreenshotRequest::IsScreenshotRequested()) return;
		struct FShot { const TCHAR* Id; const TCHAR* Edge; FVector From,At; float Width; };
		static const FShot Shots[]={
			{TEXT("valley-store"),TEXT("AB"),{19,8,2.4},{0,36,3.7},58},
			{TEXT("fire-tower"),TEXT("JD"),{21,-6,2.2},{-6,42,21},86},
			{TEXT("canoe-landing"),TEXT("KL"),{10,19,1.7},{-.9,36,2.6},65},
			{TEXT("old-mill"),TEXT("LA"),{18,11,2.5},{2,38,6.1},68},
			{TEXT("milltown"),TEXT("WH"),{-21,10,2.1},{-2,36,3.8},75},
			{TEXT("lookout-dam"),nullptr,{69,2559,24},{-6,2636,-1},66},
			{TEXT("flint-river-motor-works"),nullptr,
				Works::P(Works::ShopE-4.,Works::ApronN-4.,2.35),
				Works::P((Works::ShopW+Works::ShopE)*.5+1.5,Works::ShopN,3.),62},
			{TEXT("bridge"),nullptr,{0,0,155},{0,0,0},245},
			{TEXT("lot"),nullptr,{-1116,23,130},{-1116,23,0},148},
			{TEXT("bend"),nullptr,{1430,250,580},{1430,250,0},720},
			{TEXT("yard"),nullptr,Works::P(200,610,180),Works::P(200,610),340},
			{TEXT("straight"),nullptr,Works::P(165,355,570),Works::P(165,355),1050}
		};
		const int32 Index=Tick/80;
		if(Index>=UE_ARRAY_COUNT(Shots))
		{
			UE_LOG(LogTemp,Display,TEXT("AtlasSurvey finished"));
			FPlatformMisc::RequestExit(false);
			return;
		}
		auto S=Shots[Index];
		if(Tick%80==0)
		{
			if(S.Edge)
			{
				const auto& Map=FCounty::Get();
				const auto Frame=Map.Edges[Map.FindEdge(S.Edge)].At(64.);
				auto Local=[&](FVector V){return Frame.P+V.X*Frame.T+V.Y*Frame.R+V.Z*FVector::UpVector;};
				S.From=Local(S.From); S.At=Local(S.At);
			}
			auto* Lens=Cam->GetCameraComponent();
			const bool Top=S.Width>100;
			if(Top)
			{
				Lens->SetProjectionMode(ECameraProjectionMode::Orthographic);
				Lens->SetOrthoWidth(S.Width*100);
			}
			else Lens->SetFieldOfView(S.Width);
			Cam->SetActorLocationAndRotation(100.*S.From,Top?FRotator(-90,-90,0):(S.At-S.From).Rotation());
			PC->SetViewTarget(Cam);
		}
		if(Tick%80==78) FScreenshotRequest::RequestScreenshot(FString(TEXT("Survey22-"))+S.Id,false,true);
		++Tick;
	});
}
#endif
