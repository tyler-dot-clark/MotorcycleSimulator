#include "PracticeGameMode.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "BikeVisuals.h"
#include "CountyGraphics.h"
#include "MotorcyclePawn.h"
#include "PracticeLot.h"
#include "RiderController.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

namespace BeamVerification
{
	struct FSite
	{
		const TCHAR* Label;
		const TCHAR* Edge;
		double Metres;
		float Lock=0.f;
		bool Golden=false, Dark=false;
	};
	constexpr FSite Sites[]={
		{TEXT("Day"),TEXT("AB"),134.},
		{TEXT("Shade"),TEXT("DE"),355.},
		{TEXT("Golden"),TEXT("AB"),94.,0,true},
		{TEXT("Dark"),TEXT("AB"),94.,0,false,true},
		{TEXT("Left"),TEXT("AB"),94.,-35,false,true},
		{TEXT("Right"),TEXT("AB"),94.,35,false,true}
	};

	struct FRun
	{
		int32 Index=0, Stage=0, Frames=0;
		double Age=0.;
		FTransform Eye, Body;
		float Bias=0.f;
		bool bDone=false;
		double PeakLean=0., PeakPitch=0., PeakBar=0., PeakBrake=0.;
		void Finish(const TCHAR* Failure=nullptr)
		{
			bDone=true;
			if (Failure) { UE_LOG(LogTemp,Error,TEXT("BeamTest FAILED site=%d stage=%d %s"),Index,Stage,Failure); }
			else { UE_LOG(LogTemp,Display,TEXT("BeamTest PASSED")); }
			FPlatformMisc::RequestExitWithStatus(false,Failure ? 1 : 0);
		}

		void Tick(UWorld& World,float Dt)
		{
			if (bDone) return;
			auto* PC=Cast<ARiderController>(World.GetFirstPlayerController());
			auto* Bike=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
			if (!Bike || !PC->PlayerCameraManager) return;
			auto* Art=Bike->FindComponentByClass<UBikeVisuals>();
			auto& Ride=Bike->TestRide();
			auto& Camera=*PC->PlayerCameraManager;
			if (!Art || !Ride.UsesCoupled()) return Finish(TEXT("expected manual county bike"));
			auto Key=[&](FKey K,bool Down)
			{
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
			};
			auto Tap=[&](FKey K){ Key(K,true); Key(K,false); };
			Age+=FMath::Min(.05f,Dt);
			++Frames;
			auto Next=[&](){ ++Stage; Frames=0; Age=0.; };
			const auto& Map=FCounty::Get();
			if (Index<UE_ARRAY_COUNT(Sites))
			{
				const auto& Site=Sites[Index];
				if (!Stage)
				{
					// Allow the asynchronous sky capture and initial shader setup to settle.
					if (!Index && Age<5.) return;
					if (!PC->HidePanels()) Tap(EKeys::H);
					CountyGraphics::PreviewLight(Site.Golden ? 1 : 0);
					Bike->SetActorTickEnabled(true);
					const int32 Edge=Map.FindEdge(Site.Edge);
					if (Edge==INDEX_NONE) return Finish(TEXT("missing road"));
					Ride.Reset(Map.Spawn(Edge,Site.Metres));
					Next();
					return;
				}
				TActorIterator<APracticeLot> It(&World);
				if (!It) return Finish(TEXT("missing environment"));
				auto* Sun=It->FindComponentByClass<UDirectionalLightComponent>();
				auto* Sky=It->FindComponentByClass<USkyLightComponent>();
				auto* Post=It->FindComponentByClass<UPostProcessComponent>();
				if (!Sun || !Sky || !Post) return Finish(TEXT("missing lighting"));
				if (Stage==1)
				{
					if (Age<1.25) return;
					if (Ride.GetSpeedKmh()>.01) return Finish(TEXT("bike moved"));
					if (Site.Dark) { Sun->SetIntensity(.20f); Sky->SetIntensity(.025f); }
					Bike->SetActorTickEnabled(false);
					// Exercise the physical steering limits on the displayed assembly only.
					Art->UpdatePose(0.f,Site.Lock,0.f,0,0,0,&Ride.Wheels());
					// Hold sun pattern, breeze and the settled bike across this triplet.
					World.GetWorldSettings()->SetTimeDilation(.0001f);
					Body=Bike->GetActorTransform();
					Eye=FTransform(Camera.GetCameraRotation(),Camera.GetCameraLocation());
					Bias=Post->Settings.AutoExposureBias;
					Next();
				}
				const int32 Mode=Stage-2;
				if (Frames==1)
				{
					Art->SetLighting(Mode==2,0,false,0.f,Mode!=0);
					return;
				}
				if (Frames<26 || FScreenshotRequest::IsScreenshotRequested()) return;
				if (!Body.Equals(Bike->GetActorTransform()) || !Eye.Equals(FTransform(Camera.GetCameraRotation(),Camera.GetCameraLocation())) ||
					Bias!=Post->Settings.AutoExposureBias || (Mode && !Art->CheckLighting(Mode==2,0,false))) return Finish(TEXT("capture mismatch"));
				static const TCHAR* Labels[]={TEXT("Off"),TEXT("Low"),TEXT("High")};
				const FString Name=FString(TEXT("Beam"))+Site.Label+Labels[Mode];
				UE_LOG(LogTemp,Display,TEXT("BeamTest %s at %s %.1f lock=%.1f eye=%s bias=%.2f sun=%.3f sky=%.3f"),
					*Name,Site.Edge,Site.Metres,Site.Lock,*Eye.GetLocation().ToString(),Bias,Sun->Intensity,Sky->Intensity);
				FScreenshotRequest::RequestScreenshot(Name,false,true);
				Next();
				if (Mode==2)
				{
					World.GetWorldSettings()->SetTimeDilation(1.f);
					++Index;
					Stage=0;
				}
				return;
			}

			// Live keyboard ride in the reduced light. Inspect movement using actual
			// displayed fork and lamp frames, including pitch under throttle and braking.
			const auto& Cmd=Ride.GetCommands();
			const double Bar=FMath::RadiansToDegrees(Ride.Balance().BarRad);
			const double Pitch=FMath::RadiansToDegrees(Ride.Wheels().PitchRad);
			const double Lean=Ride.GetLeanDegrees();
			if (Stage>=3)
			{
				if (!Art->CheckLighting(PC->bHighBeam,0,Cmd.FrontBrake>.001f || Cmd.RearBrake>.001f)) return Finish(TEXT("moving mount"));
				PeakPitch=FMath::Max(PeakPitch,FMath::Abs(Pitch));
				PeakLean=FMath::Max(PeakLean,FMath::Abs(Lean));
				PeakBar=FMath::Max(PeakBar,FMath::Abs(Bar));
				PeakBrake=FMath::Max(PeakBrake,double(Cmd.FrontBrake));
			}
			switch (Stage)
			{
			case 0:
				Bike->SetActorTickEnabled(true);
				Ride.Reset(Map.Spawn(0,94.));
				Tap(EKeys::I); Key(EKeys::C,true); Next(); break;
			case 1:
				if (Age>.85) { Tap(EKeys::Q); Next(); }
				break;
			case 2:
				if (Age>.25) { Key(EKeys::C,false); Key(EKeys::T,true); Next(); }
				break;
			case 3:
				if (Age>1.6) { Key(EKeys::T,false); Key(EKeys::W,true); Next(); }
				break;
			case 4:
				if (Age>4.) return Finish(TEXT("launch"));
				if (Ride.GetSpeedKmh()>41.)
				{
					FScreenshotRequest::RequestScreenshot(TEXT("BeamDrive"),false,true);
					Key(EKeys::W,false); Key(EKeys::D,true); Tap(EKeys::L); Next();
				}
				break;
			case 5:
				if (Age>.32) { Key(EKeys::D,false); Key(EKeys::SpaceBar,true); Next(); }
				break;
			case 6:
				if (Age>.23)
				{
					UE_LOG(LogTemp,Display,TEXT("BeamTest braking speedKmh=%.2f lean=%.2f pitch=%.2f bar=%.2f brake=%.2f"),Ride.GetSpeedKmh(),Lean,Pitch,Bar,Cmd.FrontBrake);
					FScreenshotRequest::RequestScreenshot(TEXT("BeamBrake"),false,true);
					Next();
				}
				break;
			case 7:
				if (Age<.2) return;
				UE_LOG(LogTemp,Display,TEXT("BeamTest peaks lean=%.2f pitch=%.2f bar=%.2f brake=%.2f"),PeakLean,PeakPitch,PeakBar,PeakBrake);
				Finish(PeakLean>2 && PeakPitch>.3 && PeakBar>.1 && PeakBrake>.3 && PC->bHighBeam &&
					!Ride.IsFallen() ? nullptr : TEXT("motion coverage"));
				break;
			}
		}
	};
}

void StartBeamVerification(APracticeGameMode* Mode)
{
	auto Test=MakeShared<BeamVerification::FRun>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float Dt)
	{
		if (World==Mode->GetWorld()) Test->Tick(*World,Dt);
	});
}
#endif
