#include "PracticeGameMode.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "MotorcyclePawn.h"
#include "MotorWorks.h"
#include "MT07Reference.h"
#include "PlayerExperience.h"
#include "RiderController.h"
#include "UnrealClient.h"

// Seed each exercise once. From then on use the actual County contact, engine,
// wheel and balance solvers. Only the normalized control requests are scripted.
struct FRiderReview
{
	enum ECase { Idle, Walk, Cruise20, Cruise30, Cruise50, Cruise80, Cruise100, Pull, RollOff, Progressive,
		Emergency, Bank, Weave, Road, Loose, Verge, Lift, Impact, Count };
	struct FCase { const TCHAR* Name; double Mph; int32 Gear,Seconds; };
	static constexpr FCase Cases[]={
		{TEXT("Idle"),0,0,2},{TEXT("Walk"),4,0,2},{TEXT("Cruise20"),20,2,4},
		{TEXT("Cruise30"),30,3,4},{TEXT("Cruise50"),50,4,4},{TEXT("Cruise80"),80,6,4},
		{TEXT("Cruise100"),100,6,5},{TEXT("Pull"),25,2,8},{TEXT("RollOff"),55,3,3},
		{TEXT("Progressive"),55,3,5},{TEXT("Emergency"),55,3,4},{TEXT("Bank"),24,2,4},
		{TEXT("Weave"),24,2,4},{TEXT("Road"),42,4,5},{TEXT("Loose"),12,0,5},
		{TEXT("Verge"),9,0,4},{TEXT("Lift"),31,2,3},{TEXT("Impact"),20,0,5}};
	static_assert(UE_ARRAY_COUNT(Cases)==Count);
	int32 Rate=60,WorldFrame=0,Scenario=0,Frame=0,Failures=0,Phase=0;
	const bool Film=FParse::Param(FCommandLine::Get(),TEXT("RiderFilm"));
	const bool Original=FParse::Param(FCommandLine::Get(),TEXT("OriginalRiderExperience"));
	FRiderBuffer Buffer;
	FString Output=TEXT("case,t,x,y,z,mph,gear,rpm,accel,bank,gap,front,back,dx,dy,dz,nod,roll,fov,eyeX,eyeY,eyeZ,surface,crash\n");
	double Peak=0.,Low=0.,High=0.,Gap=0.,Slope=0.,PeakBank=0.,MinBank=0.,LastSpeed=0.;
	bool Terrain=false,Released=false;
	float PausedField=0.f;
	FVector PausedEye=FVector::ZeroVector;

	void Check(bool Ok,const TCHAR* Label)
	{
		if (!Ok && ++Failures<=15)
			UE_LOG(LogTemp,Error,TEXT("RiderReview failed case=%d frame=%d %s"),Scenario,Frame,Label);
	}
	void Begin(AMotorcyclePawn& B)
	{
		auto& R=B.TestRide();
		const auto& C=Cases[Scenario];
		const auto Yard=[](double X,double Y,double Yaw)
		{
			return FTransform(FRotator(0.,Yaw,0.),Works::P(X,Y,.96)*100.);
		};
		auto Pose=Yard(110.,585.,-90.);
		if (Scenario>=Cruise20 && Scenario<=Cruise100)
			Pose=FCounty::Get().Spawn(FCounty::Get().FindEdge(TEXT("KL")),48.);
		if (Scenario==Road) Pose=FCounty::Get().Spawn(0,50.);
		if (Scenario==Walk || Scenario==Bank || Scenario==Weave) Pose=Yard(167.,574.,0.);
		if (Scenario==Loose) Pose=Yard(196.,625.,180.);
		if (Scenario==Verge) Pose=Yard(259.,567.,0.);
		if (Scenario==Impact) Pose=Yard(230.,616.,90.);
		R.Reset(Pose);
		R.Manual.Reset();
		R.Manual.bParked=false;
		R.Speed=float(C.Mph*.44704);
		R.Manual.Wheels.Front.Omega=R.Speed/WheelDynamics::FrontRadiusM;
		R.Manual.Wheels.Rear.Omega=R.Speed/MT07::RadiusM;
		auto& S=R.Manual.State;
		if(C.Gear)
		{
			S.Gear=C.Gear;
			S.Omega=MT07::RadPerMetre(C.Gear)*R.Speed;
			S.Rpm=S.Omega*30./UE_DOUBLE_PI;
		}
		Peak=Low=High=Gap=Slope=PeakBank=MinBank=LastSpeed=0.;
		Terrain=Released=false;
		Buffer={};
		FRiderCommands Neutral;
		Neutral.bValid=true;
		Neutral.SampleTimeSeconds=FPlatformTime::Seconds();
		Neutral.Sequence=1;
		Buffer.Accept(Neutral,Neutral.SampleTimeSeconds,true);
		B.HeadYaw=B.HeadPitch=B.RearBlend=0.f;
		B.UpdateView(0.f,0.f);
		Check(R.RiderPose().FovDeg==0. && R.RiderPose().ForwardCm==0.,TEXT("reset"));
	}

	void CheckGrade()
	{
		FWheelState W;
		W.bInitialized=W.Front.bContact=W.Rear.bContact=true;
		FRiderMotion Flat,Hill;
		for(int32 I=0;I<240;++I)
		{
			Flat.Step(1./120.,18.,W,{});
			auto Climb=W;
			Climb.Front.RoadZ=.07;
			Climb.Rear.RoadZ=-.07;
			Climb.HeaveRate=1.8;
			Hill.Step(1./120.,18.,Climb,{});
			Check(Hill.Pose().UpCm==Flat.Pose().UpCm && Hill.Pose().PitchDeg==Flat.Pose().PitchDeg &&
				Hill.Pose().ForwardCm==Flat.Pose().ForwardCm,TEXT("constant speed grade"));
		}
	}

	void RunFrame(AMotorcyclePawn& B)
	{
		const FCase& C=Cases[Scenario];
		auto& R=B.TestRide();
		const double T=double(Frame)/Rate;
		FRiderCommands U;
		U.bSteeringValid=U.bValid=true;
		if(C.Gear)
		{
			const double V=C.Mph*.44704;
			const double Drag=FEngineParameters::DragNm(R.GetRpm());
			const double Force=.5*1.225*MT07::CdAreaM2*V*V+265.*9.81*MT07::Rolling;
			const double Hold=(Drag+Force/(MT07::RadPerMetre(C.Gear)*MT07::Efficiency))/
				(Drag+FEngineParameters{}.FullThrottleNm(R.GetRpm()));
			U.Throttle=float(FMath::Clamp(Hold+.17*(V-R.Speed),0.,1.));
		}
		bool Shift=false;
		switch (Scenario)
		{
		case Walk: U.Steer=.37f; break;
		case Bank: U.Steer=.48f; break;
		case Weave: U.Steer=float(.54*FMath::Sin(4.*T)); break;
		case Pull:
			U.Throttle=T<.5 ? U.Throttle : T<6.5 ? 1.f : 0.f;
			for (double At : {2.6,4.6})
			{
				if (T>=At && T<At+.167) { U.Clutch=1.f; U.Throttle=0.f; }
				if (Frame==FMath::RoundToInt(At*Rate)) Shift=true;
			}
			break;
		case RollOff: U.Throttle=T<1. ? .85f : 0.f; break;
		case Progressive:
		case Emergency:
			if(T>.5)
			{
				const float Level=float(FMath::Min(1.,(T-.5)*(Scenario==Emergency ? 6. : .56)));
				U.Clutch=1.f;
				U.Throttle=0.f;
				U.FrontBrake=Level*(Scenario==Emergency ? 1.f : .64f);
				U.RearBrake=Level*.35f;
			}
			break;
		case Lift:
			Released|=Gap>.12 || T>2.;
			U.Throttle=Released ? 0.f : 1.f;
			U.Clutch=Released ? 1.f : float(FMath::Clamp(1.-(T-.55)/.08,0.,1.));
			break;
		default: break;
		}
		Buffer.Buttons(Shift ? 1 : 0,FPlatformTime::Seconds());
		const float Dt=1.f/Rate;
		const float Cm=R.Advance(Dt,U,&Buffer);
		B.UpdateView(Dt,Cm);
		const auto P=R.RiderPose();
		const auto& W=R.Wheels();
		const FVector Eye=B.Helmet->GetRelativeLocation(),A=B.GetActorLocation()*.01;
		const double Mph=R.Speed/.44704;
		const double Fov=B.Helmet->FieldOfView-B.HorizontalFOV;
		const double D=FVector(P.ForwardCm,P.RightCm,P.UpCm).Size();
		Peak=FMath::Max(Peak,D);
		Low=FMath::Min(Low,P.ForwardCm);
		High=FMath::Max(High,P.ForwardCm);
		PeakBank=FMath::Max(PeakBank,double(R.GetLeanDegrees()));
		MinBank=FMath::Min(MinBank,double(R.GetLeanDegrees()));
		Slope=FMath::Max(Slope,FMath::Abs(W.HeaveRate));
		Gap=FMath::Max(Gap,W.Front.GapM);
		Terrain|=(Scenario==Loose && W.Front.Surface==EWheelSurface::Gravel) ||
			(Scenario==Verge && W.Front.Surface==EWheelSurface::Grass);
		LastSpeed=Mph;
		Check(!Eye.ContainsNaN() && !B.Helmet->GetComponentQuat().ContainsNaN() && D<=8.8 &&
			FMath::Abs(P.PitchDeg)<=1.55 && FMath::Abs(P.RollDeg)<=.75 &&
			(!Original || D==0.) && (Scenario==Impact || (Fov>=0. && Fov<=3.201 && !R.IsFallen())),TEXT("camera envelope"));
		Output+=FString::Printf(TEXT("%s,%.5f,%.5f,%.5f,%.5f,%.4f,%d,%.1f,%.4f,%.4f,%.5f,%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.4f,%.4f,%.4f,%d,%d\n"),
			C.Name,T,A.X,A.Y,A.Z,Mph,R.GetGear(),R.GetRpm(),W.AccelMps2,R.GetLeanDegrees(),W.Front.GapM,
			int32(W.Front.bContact),int32(W.Rear.bContact),P.ForwardCm,P.RightCm,P.UpCm,P.PitchDeg,P.RollDeg,Fov,
			Eye.X,Eye.Y,Eye.Z,int32(W.Front.Surface),int32(R.IsCrashed()));
	}

	void EndCase(AMotorcyclePawn& B)
	{
		auto& R=B.TestRide();
		const auto& C=Cases[Scenario];
		UE_LOG(LogTemp,Display,TEXT("RiderReview %s mph=%.2f gear=%d shiftCm=[%.3f,%.3f] peakCm=%.3f fov=%.3f roll=[%.2f,%.2f] gap=%.3f vertical=%.4f"),
			C.Name,LastSpeed,R.GetGear(),Low,High,Peak,R.RiderPose().FovDeg,MinBank,PeakBank,Gap,Slope);
		if(Scenario==Idle) Check(Peak==0. && R.Shaft().bRunning,TEXT("no idle shake"));
		if(Scenario>=Cruise20 && Scenario<=Cruise100)
			Check(FMath::Abs(LastSpeed-C.Mph)<1. && (Original || Scenario<Cruise80 || R.RiderPose().FovDeg>2.),TEXT("steady speed"));
		if(Scenario==Pull) Check(R.GetGear()==4 && (Original || Low<-1.),TEXT("drive through gears"));
		if(Scenario==RollOff || Scenario==Emergency || Scenario==Progressive)
			Check(LastSpeed<C.Mph && (Original || High>.3),TEXT("deceleration"));
		if(Scenario==Bank) Check(PeakBank>6.,TEXT("sustained lean"));
		if(Scenario==Weave) Check(PeakBank>2. && MinBank<-2.,TEXT("reversal"));
		if(Scenario==Road) Check(Slope>.0001,TEXT("road displacement"));
		if(Scenario==Loose || Scenario==Verge) Check(Terrain,TEXT("surface reached"));
		if(Scenario==Lift) Check(Gap>.01 && R.Wheels().Front.bContact,TEXT("lift and landing"));
		if(Scenario==Impact) Check(R.IsCrashed() && R.RiderPose().ForwardCm==0.,TEXT("crash handoff"));
	}
	void Finish()
	{
		const FString Folder=FPaths::ProjectSavedDir()/TEXT("RiderExperienceReview");
		IFileManager::Get().MakeDirectory(*Folder,true);
		const FString File=Folder/TEXT("Trace.csv");
		Check(FFileHelper::SaveStringToFile(Output,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("save trace"));
		UE_LOG(LogTemp,Display,TEXT("RiderReview %s Hz=%d original=%d failures=%d"),Failures?TEXT("FAILED"):TEXT("PASSED"),Rate,int32(Original),Failures);
		Phase=-1;
		FPlatformMisc::RequestExit(false);
	}
	void ConfirmCamera(UWorld& World)
	{
		auto* PC=World.GetFirstPlayerController();
		auto* B=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
		Check(B && PC->PlayerCameraManager && !B->IsInspecting() &&
			PC->PlayerCameraManager->GetCameraLocation().Equals(B->Helmet->GetComponentLocation(),.1),TEXT("same-frame helmet"));
	}
	void Tick(UWorld& World)
	{
		auto* PC=Cast<ARiderController>(World.GetFirstPlayerController());
		auto* B=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
		if(!B || !PC->Experience || Phase<0 || ++WorldFrame<10) return;
		auto& R=B->TestRide();
		if(WorldFrame==10)
		{
			FParse::Value(FCommandLine::Get(),TEXT("FPS="),Rate);
			if(Rate!=30 && Rate!=60 && Rate!=120) { Check(false,TEXT("cadence")); return Finish(); }
			B->SetActorTickEnabled(false);
			CheckGrade();
			PC->GetHUD()->bShowHUD=false;
			Check(PC->GetViewTarget()==B && R.UsesCoupled() && R.bRiderMotion!=Original,TEXT("live manual camera"));
		}
		if(Phase==0)
		{
			if(FScreenshotRequest::IsScreenshotRequested()) return;
			// The compact telemetry run groups frames without rendering every step.
			// Film uses one advance per rendered frame and no HUD.
			do
			{
				if(!Frame) Begin(*B);
				RunFrame(*B);
				if(Film && ((Scenario==Pull || Scenario==Cruise100 || Scenario==Emergency || Scenario==Lift ||
					Scenario==Weave || Scenario==Road) ? Frame>=Rate/3 : Frame==Rate))
				{
					FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Rider-%s-%04d"),Cases[Scenario].Name,Frame),false,false);
				}
				if(++Frame>=Cases[Scenario].Seconds*Rate)
				{
					EndCase(*B);
					Frame=0;
					if(++Scenario==Count)
					{
						B->SetActorTickEnabled(true);
						B->RequestRecovery();
						Phase=1;
						return;
					}
				}
			} while(!Film);
			return;
		}
		auto Tap=[&](FKey K)
		{
			for(auto Action : {IE_Pressed,IE_Released})
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Action,1.f,0,FInputDeviceId::CreateFromInternalId(424)));
		};
		if(Phase==1)
		{
			Check(!R.IsFallen() && R.RiderPose().FovDeg==0. && B->AtMotorWorks(),TEXT("recover"));
			Scenario=Cruise100;
			const int32 TraceEnd=Output.Len();
			Begin(*B);
			for(Frame=0;Frame<Rate;++Frame) RunFrame(*B);
			Output.LeftInline(TraceEnd);
			FRiderCommands Look;
			Look.bValid=Look.bSteeringValid=true;
			Look.LookYaw=.5f;
			auto LookFrame=[&]()
			{
				const float Dt=1.f/Rate;
				B->UpdateView(Dt,R.Advance(Dt,Look,nullptr));
			};
			for(int32 I=0;I<Rate/2;++I) LookFrame();
			Check(B->HeadYaw>10.f,TEXT("manual look"));
			PC->bRearLook=true;
			for(int32 I=0;I<Rate;++I) LookFrame();
			Check(B->RearBlend>.99 && FMath::Abs(B->Helmet->FieldOfView-B->HorizontalFOV)<.01f,TEXT("rear look"));
			PC->bRearLook=false;
			FRiderBuffer Inhibited;
			Inhibited.Clear(true);
			Look.Sequence=1;
			Look.SampleTimeSeconds=FPlatformTime::Seconds();
			Look.FrontBrake=.25f;
			Look=Inhibited.Accept(Look,Look.SampleTimeSeconds,false);
			LookFrame();
			Check(!Look.bValid && (Original || R.RiderPose().FovDeg>2.),TEXT("coast through drive inhibit"));
			Look={};
			Look.Sequence=2;
			LookFrame();
			Check(R.RiderPose().FovDeg==0.,TEXT("lost sample"));
			Begin(*B);
			for(Frame=0;Frame<Rate;++Frame) RunFrame(*B);
			Output.LeftInline(TraceEnd);
			Check(Original || R.RiderPose().FovDeg>2.,TEXT("prior pressure"));
			PausedField=B->Helmet->FieldOfView;
			PausedEye=B->Helmet->GetRelativeLocation();
			Tap(EKeys::Escape);
			Check(PC->Experience->IsOpen(),TEXT("open pause"));
		}
		else if(Phase==2)
		{
			Check(B->Helmet->FieldOfView==PausedField && PausedEye.Equals(B->Helmet->GetRelativeLocation(),.001),TEXT("pause holds camera"));
			Tap(EKeys::Escape);
			Check(!PC->Experience->IsOpen(),TEXT("resume"));
		}
		else if(Phase==3)
		{
			Check(FMath::Abs(B->Helmet->FieldOfView-PausedField)<.05f &&
				FVector::Distance(PausedEye,B->Helmet->GetRelativeLocation())<1.,TEXT("resume eased"));
			Check(B->RequestTravel(TEXT("flint-river-motor-works")),TEXT("travel request"));
		}
		else if(Phase==4)
		{
			Check(B->AtMotorWorks() && !B->HasPendingTravel() && R.RiderPose().FovDeg==0.,TEXT("travel cleared"));
			return Finish();
		}
		++Phase;
	}
};

void StartRiderReview(APracticeGameMode* Mode)
{
	auto Review=MakeShared<FRiderReview>();
	// Advance the fixture before the normal camera-manager update. Doing this
	// after actor tick leaves the cached eye a whole frame behind the mesh.
	FWorldDelegates::OnWorldPreActorTick.AddWeakLambda(Mode,[Mode,Review](UWorld* World,ELevelTick,float)
	{
		if(World==Mode->GetWorld()) Review->Tick(*World);
	});
	if(Review->Film)
	{
		FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Review](UWorld* World,ELevelTick,float)
		{
			if(World!=Mode->GetWorld() || Review->Phase!=0 || !FScreenshotRequest::IsScreenshotRequested()) return;
			Review->ConfirmCamera(*World);
		});
	}
}
#endif
