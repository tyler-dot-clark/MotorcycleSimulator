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
#include "RiderAirflow.h"
#include "RiderSoundtrack.h"
#include "UnrealClient.h"

// Seed each exercise once. From then on use the actual County contact, engine,
// wheel and balance solvers. Only the normalized control requests are scripted.
struct FRiderReview
{
	enum ECase { Idle, Walk, Cruise20, Cruise30, Cruise50, Cruise60, Cruise80, Cruise100, Pull, RollOff, Progressive,
		Emergency, Bank, Weave, Road, Loose, Verge, Gentle, Lift, Overrun, Weight, Transition, Impact, Count };
	struct FCase { const TCHAR* Name; double Mph; int32 Gear,Seconds; };
	static constexpr FCase Cases[]={
		{TEXT("Idle"),0,0,2},{TEXT("Walk"),4,0,2},{TEXT("Cruise20"),20,2,4},
		{TEXT("Cruise30"),30,3,4},{TEXT("Cruise50"),50,4,4},{TEXT("Cruise60"),60,5,4},{TEXT("Cruise80"),80,6,4},
		{TEXT("Cruise100"),100,6,5},{TEXT("Pull"),25,2,8},{TEXT("RollOff"),55,3,3},
		{TEXT("Progressive"),55,3,5},{TEXT("Emergency"),55,3,4},{TEXT("Bank"),24,2,4},
		{TEXT("Weave"),24,2,4},{TEXT("Road"),42,4,5},{TEXT("Loose"),12,0,5},
		{TEXT("Verge"),9,0,4},{TEXT("Gentle"),31,2,3},{TEXT("Lift"),31,2,3},
		{TEXT("Overrun"),100,6,6},{TEXT("Weight"),95,6,5},{TEXT("Transition"),14,0,4},{TEXT("Impact"),20,0,5}};
	static_assert(UE_ARRAY_COUNT(Cases)==Count);
	int32 Rate=60,WorldFrame=0,Scenario=0,Frame=0,Failures=0,Phase=0;
	const bool Film=FParse::Param(FCommandLine::Get(),TEXT("RiderFilm"));
	const bool Original=FParse::Param(FCommandLine::Get(),TEXT("OriginalRiderExperience"));
	const bool Revised=!Original && !FParse::Param(FCommandLine::Get(),TEXT("PreviousRiderExperience"));
	const bool Edges=FParse::Param(FCommandLine::Get(),TEXT("RiderPeriphery"));
	const bool Profile=FParse::Param(FCommandLine::Get(),TEXT("RiderEdgeProfile"));
	int32 Lap=0,Events=0;
	double LastTick=0.,LastAge=-1.,Dip=0.,DipAge=0.,ReturnDepth=0.,Residual=0.,GentleDip=0.;
	double MinShift=0.,MaxShift=0.;
	TArray<double> Times;
	bool bChangedSurface=false;
	TUniquePtr<FRiderSoundtrack> Soundtrack;

	bool FilmScene() const
	{
		return Scenario==Cruise100 || (!Edges && (Scenario==Pull || Scenario==Gentle || Scenario==Lift || Scenario==Overrun));
	}
	FRiderBuffer Buffer;
	FString Output=TEXT("case,t,x,y,z,mph,gear,rpm,accel,bank,gap,front,back,dx,dy,dz,nod,roll,fov,eyeX,eyeY,eyeZ,surface,crash,tuck,age,landing,severity,closing,shift,forkRate,frontN,eyePitch,air,exposure,turbulence\n");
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
		if ((Scenario>=Cruise20 && Scenario<=Cruise100) || Scenario==Overrun || Scenario==Weight)
			Pose=FCounty::Get().Spawn(FCounty::Get().FindEdge(TEXT("KL")),48.);
		if (Scenario==Road) Pose=FCounty::Get().Spawn(0,50.);
		if (Scenario==Walk || Scenario==Bank || Scenario==Weave) Pose=Yard(167.,574.,0.);
		if (Scenario==Loose) Pose=Yard(196.,625.,180.);
		if (Scenario==Verge) Pose=Yard(259.,567.,0.);
		if (Scenario==Transition) Pose=Yard(156.,625.,180.);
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
		Events=0;
		LastAge=-1.;
		Dip=DipAge=ReturnDepth=Residual=MinShift=MaxShift=0.;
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
		const auto Up=FRiderAirflow::Sample(59.*.44704,0.);
		const auto Half=FRiderAirflow::Sample(59.*.44704,.5);
		const auto Down=FRiderAirflow::Sample(59.*.44704,1.);
		Check(Up.Airspeed==Half.Airspeed && Up.Airspeed==Down.Airspeed &&
			Up.Exposure>Half.Exposure && Half.Exposure>Down.Exposure && Down.Exposure>.55 &&
			Up.Turbulence>Half.Turbulence && Half.Turbulence>Down.Turbulence &&
			Down.Turbulence<.5*Down.Exposure && Down.Turbulence>.1,TEXT("air shelter"));
		FWheelState W;
		W.bInitialized=W.Front.bContact=W.Rear.bContact=true;
		// A momentary loss of contact, an extended small ripple or a
		// suspended ride resumed mid-lift must not deliver a landing.
		for (int Test=0;Test<3;++Test)
		{
			FRiderMotion Probe;
			auto Wheel=W;
			for (int I=0;I<90;++I)
			{
				const bool Lifted=I>=20 && I<(Test==0 ? 24 : 42);
				Wheel.Front.bContact=!Lifted;
				Wheel.Front.GapM=Lifted ? (Test==1 ? .005 : .1) : 0.;
				Wheel.Front.VerticalMps=Lifted ? -2. : 0.;
				if (Test==2 && I==39) Probe.Pause();
				Probe.Step(1./120.,14.,Wheel,{});
				Check(Probe.Pose().TouchdownAge<0.,TEXT("reject incidental contact"));
			}
		}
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
		case Overrun: if (T>=2.) U.Throttle=0.f; break;
		case Weight: U.RiderShift=T<1. ? 0.f : T<2.5 ? 1.f : T<4. ? -1.f : 0.f; break;
		case Gentle:
		case Lift:
			Released|=Gap>(Scenario==Gentle ? .020 : .12) || T>2.;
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
		if (Scenario==Transition)
		{
			if (W.Front.Surface==EWheelSurface::Gravel) Terrain=true;
			else if (Terrain) bChangedSurface=true;
		}
		MinShift=FMath::Min(MinShift,double(W.RiderShift));
		MaxShift=FMath::Max(MaxShift,double(W.RiderShift));
		if (P.TouchdownAge>=0.)
		{
			if (LastAge<0. || LastAge>P.TouchdownAge) ++Events;
			if (P.LandingCm>Dip) { Dip=P.LandingCm; DipAge=P.TouchdownAge; }
			ReturnDepth=FMath::Min(ReturnDepth,P.LandingCm);
			if (P.TouchdownAge>.8) Residual=FMath::Max(Residual,FMath::Abs(P.LandingCm));
		}
		LastAge=P.TouchdownAge;
		Check(!Eye.ContainsNaN() && !B.Helmet->GetComponentQuat().ContainsNaN() && D<=(Revised ? 27.2 : 8.8) &&
			P.Tuck>=0. && P.Tuck<=1. && (Revised || (P.Tuck==0. && P.LandingCm==0.)) &&
			FMath::Abs(P.PitchDeg)<=(Revised ? 3.36 : 1.55) && FMath::Abs(P.RollDeg)<=.75 &&
			(!Original || D==0.) && (Scenario==Impact || (Fov>=0. && Fov<=3.201 && !R.IsFallen())),TEXT("camera envelope"));
		if (Profile) return;
		const auto Air=FRiderAirflow::Sample(R.Speed,P.Tuck);
		Output+=FString::Printf(TEXT("%s,%.5f,%.5f,%.5f,%.5f,%.4f,%d,%.1f,%.4f,%.4f,%.5f,%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.4f,%.4f,%.4f,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.4f,%.5f,%.6f,%.6f,%.6f\n"),
			C.Name,T,A.X,A.Y,A.Z,Mph,R.GetGear(),R.GetRpm(),W.AccelMps2,R.GetLeanDegrees(),W.Front.GapM,
			int32(W.Front.bContact),int32(W.Rear.bContact),P.ForwardCm,P.RightCm,P.UpCm,P.PitchDeg,P.RollDeg,Fov,
			Eye.X,Eye.Y,Eye.Z,int32(W.Front.Surface),int32(R.IsCrashed()),P.Tuck,P.TouchdownAge,P.LandingCm,P.Touchdown,
			P.ClosingMps,W.RiderShift,W.Front.TravelRate,W.Front.LoadN,B.Helmet->GetRelativeRotation().Pitch,
			Air.Airspeed,Air.Exposure,Air.Turbulence);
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
		const auto P=R.RiderPose();
		if(Scenario==Lift || Scenario==Gentle)
		{
			Check(Gap>.01 && R.Wheels().Front.bContact,TEXT("lift and landing"));
			UE_LOG(LogTemp,Display,TEXT("Landing %s count=%d closing=%.3f severity=%.3f dip=%.3fcm peakTime=%.3f rebound=%.3f residual=%.4f"),
				C.Name,Events,P.ClosingMps,P.Touchdown,Dip,DipAge,ReturnDepth,Residual);
			if (Revised)
			{
				Check(Events==1 && Dip>.02 && DipAge>.04 && DipAge<.16 && ReturnDepth<0. && LastAge>.85 && Residual<.06,TEXT("post-contact recovery"));
				if(Scenario==Gentle) GentleDip=Dip;
				else Check(Dip>2.*GentleDip && Dip>1.,TEXT("impact scaling"));
			}
		}
		else Check(!Events,TEXT("unexpected touchdown"));
		if (Scenario==Weight) Check(MinShift<-.7 && MaxShift>.7,TEXT("manual body shift"));
		if (Scenario==Transition) Check(bChangedSurface,TEXT("gravel exit"));
		if (Revised && Scenario<=Cruise30) Check(P.Tuck==0.,TEXT("no low speed tuck"));
		if (Revised && Scenario==Cruise100) Check(P.Tuck>.98 && P.ForwardCm>8. && P.UpCm< -5.,TEXT("settled posture"));
		if (Revised && Scenario==Overrun) Check(P.Tuck<.95,TEXT("untuck on overrun"));
		if(Scenario==Impact) Check(R.IsCrashed() && R.RiderPose().ForwardCm==0.,TEXT("crash handoff"));
	}
	void Finish()
	{
		const FString Folder=FPaths::ProjectSavedDir()/TEXT("RiderExperience2");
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
	void MeasureEdges(AMotorcyclePawn& B)
	{
		// Repeat the same five seconds. Pair off/on and on/off, with four
		// initial warmup runs. Include the frames crossing the segment seam.
		const bool On=Lap%4==1 || Lap%4==2;
		const double Now=FPlatformTime::Seconds();
		if (LastTick>0.) Times.Add((Now-LastTick)*1000.);
		LastTick=Now;
		if (!Frame)
		{
			Scenario=Cruise100;
			B.bForcePeriphery=On;
			Begin(B);
		}
		RunFrame(B);
		if (!Frame) Check(B.bPeripheryActive==On,TEXT("profile switches motion pass"));
		if (++Frame>=Rate*5)
		{
			Times.Sort();
			double Mean=0.;
			for (double Ms : Times) Mean+=Ms;
			UE_LOG(LogTemp,Display,TEXT("EdgeProfile pass=%d enabled=%d frames=%d meanMs=%.4f p95Ms=%.4f"),
				Lap,int(On),Times.Num(),Mean/Times.Num(),Times[Times.Num()*95/100]);
			Frame=0;
			Times.Reset();
			if (++Lap==20) Finish();
		}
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
			if (FParse::Param(FCommandLine::Get(),TEXT("RiderSoundtrack")))
			{
				Soundtrack=MakeUnique<FRiderSoundtrack>();
				Rate=30;
			}
			if(Rate!=30 && Rate!=60 && Rate!=120) { Check(false,TEXT("cadence")); return Finish(); }
			B->SetActorTickEnabled(false);
			CheckGrade();
			PC->GetHUD()->bShowHUD=false;
			Check(PC->GetViewTarget()==B && R.UsesCoupled() && R.bRiderMotion!=Original,TEXT("live manual camera"));
			Check(R.bRevisedRider==Revised && (!Edges || B->PeripheralMaterial!=nullptr),TEXT("comparison options"));
		}
		if (Profile) return MeasureEdges(*B);
		if(Phase==0)
		{
			if(FScreenshotRequest::IsScreenshotRequested()) return;
			if (Film || Soundtrack)
			{
				while (Scenario<Count && !FilmScene()) ++Scenario;
				if (Scenario==Count)
				{
					if (Soundtrack)
					{
						if (!Soundtrack->Ready(World,0,TEXT("End"))) return;
						Check(Soundtrack->Finish(World),TEXT("scene mix"));
					}
					return Finish();
				}
				if (Soundtrack && !Soundtrack->Ready(World,Frame,Cases[Scenario].Name)) return;
			}
			// The compact telemetry run groups frames without rendering every step.
			// Film uses one advance per rendered frame and no HUD.
			do
			{
				if(!Frame) Begin(*B);
				RunFrame(*B);
				if (Soundtrack) B->UpdateEnvironment();
				if(Film)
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
			} while(!Film && !Soundtrack);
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
			if (Edges) Check(B->bPeripheryActive,TEXT("high speed peripheral pass"));
			Look.bValid=Look.bSteeringValid=true;
			Look.LookYaw=.5f;
			auto LookFrame=[&]()
			{
				const float Dt=1.f/Rate;
				B->UpdateView(Dt,R.Advance(Dt,Look,nullptr));
			};
			for(int32 I=0;I<Rate/2;++I) LookFrame();
			Check(B->HeadYaw>10.f,TEXT("manual look"));
			Check(!B->bPeripheryActive,TEXT("look blocks peripheral pass"));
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
			Check(!B->bPeripheryActive,TEXT("pause blocks peripheral pass"));
			Check(B->Helmet->FieldOfView==PausedField && PausedEye.Equals(B->Helmet->GetRelativeLocation(),.001),TEXT("pause holds camera"));
			Tap(EKeys::Escape);
			Check(!PC->Experience->IsOpen(),TEXT("resume"));
		}
		else if(Phase==3)
		{
			Check(FMath::Abs(B->Helmet->FieldOfView-PausedField)<.05f &&
				FVector::Distance(PausedEye,B->Helmet->GetRelativeLocation())<1.,TEXT("resume eased"));
			Tap(EKeys::M);
			Check(PC->IsMapOpen(),TEXT("open map"));
			PausedEye=B->Helmet->GetRelativeLocation();
		}
		else if(Phase==4)
		{
			Check(!B->bPeripheryActive,TEXT("map blocks peripheral pass"));
			Check(PausedEye.Equals(B->Helmet->GetRelativeLocation(),.001),TEXT("map holds camera"));
			Tap(EKeys::M);
			Check(!PC->IsMapOpen(),TEXT("close map"));
		}
		else if(Phase==5)
		{
			Check(R.RiderPose().TouchdownAge<0. && FVector::Distance(PausedEye,B->Helmet->GetRelativeLocation())<1.,TEXT("map resume"));
			Check(B->RequestTravel(TEXT("flint-river-motor-works")),TEXT("travel request"));
		}
		else if(Phase==6)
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
