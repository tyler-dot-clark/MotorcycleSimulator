#include "PracticeGameMode.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "Engine/World.h"
#include "FireTower.h"
#include "MotorcyclePawn.h"
#include "UnrealClient.h"

struct FFireTowerVerification
{
	using Kind=CountySurface::EKind;
	int32 Checks=0, Failures=0, Frame=0, Phase=0, View=0;
	int32 Dir=FireTower::Direction();
	double End=FireTower::Data().Samples.back().S;
	FVector Safe;

	void Check(bool OK,const TCHAR* Label,double Station=0.,double Offset=0.)
	{
		++Checks;
		if (!OK && ++Failures<16)
			UE_LOG(LogTemp,Error,TEXT("FireTowerTest %s at %.3f offset %.3f"),Label,Station,Offset);
	}

	void Survey(AMotorcyclePawn& Bike)
	{
		const auto& Tile=FireTower::Data();
		auto& Ride=Bike.TestRide();
		auto& World=*Bike.GetWorld();
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(FireTowerSurvey),false,&Bike);
		auto DeckParams=Params;
		DeckParams.bTraceComplex=true;
		const auto Start=Ride.CountyPose;
		const double Origin=Dir==1 ? 12. : End-12.;
		Check(Start.bValid && Start.Edge==FireTower::Edge() && Start.Direction==Dir &&
			FMath::Abs(Start.D-Origin)<.3 && FMath::Abs(Start.Offset-Dir*1.75)<.05 &&
			!Ride.Shaft().bRunning && Ride.Wheels().Front.bContact && Ride.Wheels().Rear.bContact,
			TEXT("start lane, heading, ignition and contact"),Start.D,Start.Offset);
		UE_LOG(LogTemp,Display,TEXT("FireTowerTest start direction=%d D=%.2f offset=%.2f pitch=%.2f tires=%d/%d running=%d"),
			Start.Direction,Start.D,Start.Offset,Bike.GetActorRotation().Pitch,int32(Ride.Wheels().Front.bContact),
			int32(Ride.Wheels().Rear.bContact),int32(Ride.Shaft().bRunning));
		double Worst=0.;
		int32 Traces=0;
		for (double S:{12.,341.,987.,1047.,1933.,1951.,2639.,3611.,4179.,5027.,5049.})
		{
			const auto K=Tile.At(S);
			for (double L:{-4.5,-3.9,-1.75,1.75,3.9,4.5})
			{
				FVector P(K.X-L*K.TY,K.Y+L*K.TX,K.Z);
				FireTowerData::Hit H{};
				Check(Tile.Query(P.X,P.Y,H),TEXT("triangle"),S,L);
				P.Z=H.Z;
				const Kind Type=FMath::Abs(L)<3.5 ? Kind::Asphalt : FMath::Abs(L)<4.25 ? Kind::Gravel : Kind::Grass;
				double Grade=0.;
				for (int32 Sign:{1,-1})
				{
					const FVector F(Sign*K.TX,Sign*K.TY,0.);
					const auto Hit=CountySurface::Query(P,F,{});
					const auto Road=FCounty::Get().Locate(P,F,{});
					Check(Hit.bValid && Hit.Kind==Type && FMath::Abs(Hit.Z-H.Z)<.001 &&
						FMath::Abs(FCounty::Get().Ground(P)-H.Z)<.001,TEXT("ground/contact"),S,L);
					if (Type==Kind::Grass)
					{
						Check(!Road.bValid && !Hit.Road.bValid,TEXT("off deck"),S,L);
						continue;
					}
					Check(Road.bValid && Road.Edge==FireTower::Edge() && Road.Direction==Sign &&
						FMath::Abs(Road.D-S)<.3 && FMath::Abs(Road.Offset-L)<.03,TEXT("road identity"),S,L);
					if (Sign>0) Grade=Road.Grade;
					else Check(FMath::Abs(Grade+Road.Grade)<1.e-6,TEXT("slope sign"),S,L);
					FWheelContact Tires;
					CountySurface::FHit Front,Rear;
					CountySurface::Sample(P,F,Road,Tires,Front,Rear);
					Check(Tires.Front && Tires.Rear,TEXT("support"),S,L);
					Check(FMath::Abs(Tires.SlopeSin-(Front.Z-Rear.Z)/FMath::Sqrt(FMath::Square(WheelDynamics::WheelbaseM)+
						FMath::Square(Front.Z-Rear.Z)))<1.e-5,TEXT("signed patch grade"),S,L);
					CountySurface::Sample(P+FVector::UpVector,F,Road,Tires,Front,Rear);
					Check(!Tires.Front && !Tires.Rear,TEXT("gap"),S,L);
					FHitResult Trace;
					const auto A=P*100.;
					const bool OK=World.LineTraceSingleByChannel(Trace,A+FVector(0,0,30),A-FVector(0,0,30),ECC_Visibility,Sign>0 ? DeckParams : Params);
					const double Error=FMath::Abs(Trace.ImpactPoint.Z-A.Z);
					if (OK) { ++Traces; Worst=FMath::Max(Worst,Error); }
					Check(OK && Error<=2. && Trace.ImpactNormal.Z>.9,TEXT("support trace"),S,L);
				}
			}
		}
		for (double S=2.;S<End-2.;S+=2.)
		{
			const auto K=Tile.At(S);
			Check(!World.OverlapBlockingTestByChannel(FVector(K.X,K.Y,K.Z+.96)*100.,
				FVector(K.TX,K.TY,0.).Rotation().Quaternion(),ECC_Pawn,FCollisionShape::MakeBox(FVector(104,340,88)),Params),
				TEXT("lane obstruction"),S);
		}
		const FVector Outside(5000.,5000.,0.);
		Check(!CountySurface::Query(Outside,FVector::ForwardVector,{}).bValid &&
			!FCounty::Get().Locate(Outside,FVector::ForwardVector,{},true).bValid,TEXT("outside"));
		UE_LOG(LogTemp,Display,TEXT("FireTowerTest survey traces=%d maxErrorCm=%.5f failures=%d"),Traces,Worst,Failures);
	}

	// Drive with measured bar inputs and a forward look point. Never constrain
	// the pose or velocity during a run, even when both wheels leave the road.
	void Drive(AMotorcyclePawn& Bike,bool Verge)
	{
		auto& R=Bike.TestRide();
		const auto& Tile=FireTower::Data();
		const int32 Sign=Verge ? 1 : Dir;
		// Surveyed open shoulder, clear of both cut faces and drop barriers.
		const double Start=Verge ? 1203. : Sign==1 ? 12. : End-12.;
		FTransform Pose;
		if (!FireTower::Spawn(Start,Sign,Pose)) { Check(false,TEXT("drive spawn")); return; }
		R.Reset(Pose);
		R.Manual.Reset();
		FRiderBuffer Events;
		FRiderCommands C;
		C.bValid=C.bMeasuredBars=C.bSteeringValid=true;
		C.SampleTimeSeconds=FPlatformTime::Seconds();
		C.Sequence=1;
		Events.Accept(C,C.SampleTimeSeconds,true);
		double S=Start,Peak=0.,Worst=0.,Speed=0.;
		bool Grass=false,Gravel=false,Return=false,Stopped=false;
		int32 Unloaded=0,MaxUnloaded=0;
		const double Goal=Verge ? 112. : End-24.;
		for (int32 I=0;I<60*2100;++I)
		{
			const double T=I/60.;
			const FVector Here=Bike.GetActorLocation()*.01;
			const auto Near=Tile.At(S);
			S=Near.S+(Here.X-Near.X)*Near.TX+(Here.Y-Near.Y)*Near.TY;
			if (I==10) Events.Buttons(2,FPlatformTime::Seconds());
			const double Done=(S-Start)*Sign;
			const double Bend=1.-FMath::SmoothStep(12.,32.,FMath::Abs(S-1937.));
			const double Preview=Verge ? 4. : 6.-2.6*Bend;
			const auto K=Tile.At(S+Sign*Preview);
			const double Lane=Verge ? 1.75+2.78*(FMath::SmoothStep(10.,47.,Done+Preview)-
				FMath::SmoothStep(60.,97.,Done+Preview)) : (1.75-.65*Bend)*Sign;
			const FVector Look=FVector(K.X-K.TY*Lane,K.Y+K.TX*Lane,K.Z)-Here;
			const double Curve=2.*Look.Dot(Bike.GetActorRightVector())/FMath::Max(2.,Look.SizeSquared2D());
			C.BarDegrees=float(FMath::RadiansToDegrees(FMath::Atan(Curve*WheelDynamics::WheelbaseM)));
			const double V=R.GetSignedSpeedKmh()/3.6;
			const double Target=Verge ? 3.35 : 4.6;
			const bool Brake=Done>Goal-(Verge ? 4. : 8.);
			const double Slip=FMath::Clamp(.56-.09*FMath::Max(0.,V-2.3),.20,.56);
			C.Clutch=Brake ? 1.f : float(FMath::Max(FMath::Clamp(1.-(T-.65)/2.2,0.,1.),Slip));
			C.Throttle=Brake || T<.4 ? 0.f : float(FMath::Clamp(.12+(Target-V)*.15,0.,.22));
			C.RearBrake=Brake ? .25f : T<1.2 ? .2f : float(FMath::Clamp((V-Target-.15)*.36,0.,.38));
			C.FrontBrake=Brake ? .32f : 0.f;
			R.Advance(1.f/60,C,&Events);
			if (I==120 || I==300)
				UE_LOG(LogTemp,Display,TEXT("FireTowerTest launch t=%.1f D=%.3f V=%.2f gear=%d rpm=%.0f clutch=%.2f valid=%d"),T,S,V,R.GetGear(),R.GetRpm(),C.Clutch,int32(R.GetCommands().bValid));
			if (!(I%30)) Bike.TrackRecovery();
			Peak=FMath::Max(Peak,V);
			Speed=V;
			Grass|=R.FrontPatch.Kind==Kind::Grass && R.RearPatch.Kind==Kind::Grass;
			Gravel|=R.FrontPatch.Kind==Kind::Gravel;
			Return|=Grass && R.FrontPatch.Kind==Kind::Asphalt && R.RearPatch.Kind==Kind::Asphalt;
			const auto& Now=R.CountyPose;
			Unloaded=R.Wheels().Front.bContact && R.Wheels().Rear.bContact ? 0 : Unloaded+1;
			MaxUnloaded=FMath::Max(MaxUnloaded,Unloaded);
			Worst=FMath::Max(Worst,FMath::Abs(Now.Offset-1.75*Sign));
			// Load can momentarily reach zero without the road leaving wheel
			// reach. Test both geometric contacts and the live flight decision.
			if (R.IsFallen() || R.IsBlocked() || R.IsAirborne() || R.IsStranded() ||
				Unloaded>12 || !R.Manual.Contact.Front || !R.Manual.Contact.Rear ||
				(!Verge && (!Now.bValid || Now.Edge!=FireTower::Edge() || FMath::Abs(Now.D-S)>.6 || Worst>1.7)))
			{
				UE_LOG(LogTemp,Display,TEXT("FireTowerTest loss D=%.2f delta=%.3f tires=%d/%d airborne=%d valid=%d offset=%.2f"),
					Now.D,Now.D-S,int32(R.Wheels().Front.bContact),int32(R.Wheels().Rear.bContact),int32(R.IsAirborne()),int32(Now.bValid),Now.Offset);
				break;
			}
			if (Brake && V<.12) { Stopped=true; break; }
			if (T>6. && V<.1) break;
		}
		UE_LOG(LogTemp,Display,TEXT("FireTowerTest drive dir=%d verge=%d station=%.2f speed=%.2f peak=%.2f worst=%.2f gravel=%d grass=%d rejoin=%d stop=%d fallen=%d blocked=%d"),
			Sign,int32(Verge),S,Speed,Peak,Worst,int32(Gravel),int32(Grass),int32(Return),int32(Stopped),int32(R.IsFallen()),int32(R.IsBlocked()));
		UE_LOG(LogTemp,Display,TEXT("FireTowerTest longest transient unload %d frames at 60 Hz"),MaxUnloaded);
		Check(Stopped && Peak>2. && (!Verge || (Gravel && Grass && Return)),TEXT("ride and brake"),S);
	}

	void Tick(UWorld& World)
	{
		if (Phase<0 || ++Frame<8) return;
		auto* Bike=Cast<AMotorcyclePawn>(World.GetFirstPlayerController()->GetPawn());
		if (!Bike) { Check(false,TEXT("no bike")); Finish(); return; }
		auto& R=Bike->TestRide();
		if (Phase==0)
		{
			Survey(*Bike);
			if (!FParse::Param(FCommandLine::Get(),TEXT("FireTowerViewsOnly")))
			{
				Drive(*Bike,true);
				Drive(*Bike,false);
			}
			FTransform Pose;
			Check(FireTower::Spawn(3611.,Dir,Pose),TEXT("recovery spawn"));
			R.Park(Pose);
			Phase=1; Frame=0;
			return;
		}
		if (Phase==1)
		{
			Safe=Bike->GetSafePose().GetLocation();
			Check(FMath::Abs(R.CountyPose.D-3611.)<1. && FVector::Dist(Safe,Bike->GetActorLocation())<100.,TEXT("track lane"),R.CountyPose.D);
			R.Transfer(Bike->GetActorTransform(),true,TEXT("FireTowerTest"));
			Phase=2; Frame=0;
			return;
		}
		if (Phase==2)
		{
			Check(R.IsCrashed() && !R.IsStranded() && Safe.Equals(Bike->GetSafePose().GetLocation(),.1),TEXT("crash contact and safe lane"));
			Bike->RequestRecovery();
			Phase=3; Frame=0;
			return;
		}
		if (Phase==3)
		{
			Check(!R.IsFallen() && !R.Shaft().bRunning && FVector::Dist(Safe,Bike->GetActorLocation())<50.,TEXT("recovery"));
			Bike->RequestStation(false);
			Check(Bike->PendingStation==INDEX_NONE && !Bike->RequestTravel(TEXT("valley-store")),TEXT("no travel"));
			Bike->RequestStation(true);
			Phase=4; Frame=0;
			return;
		}
		if (Phase==4)
		{
			Check(FVector::Dist(FireTower::Start().GetLocation(),Bike->GetActorLocation())<50.,TEXT("home"));
			if (!FParse::Param(FCommandLine::Get(),TEXT("FireTowerViews"))) { Finish(); return; }
			Phase=5; Frame=0;
			return;
		}
		static constexpr double Stations[]={12.,987.,1047.,1910.,1933.,1951.,2639.,3611.,4975.,5027.,5038.,5049.};
		if (Frame==8)
		{
			if (View>=UE_ARRAY_COUNT(Stations)) { Finish(); return; }
			FTransform Pose;
			if (FireTower::Spawn(Stations[View],Dir,Pose)) R.Park(Pose);
			else Check(false,TEXT("view spawn"),Stations[View]);
		}
		// Include the view over the downhill shoulder and the tower catwalk.
		if (Stations[View]==1047.) Bike->HeadYaw=Dir*65.f;
		if (Stations[View]==5049. || (Stations[View]==5027. && Dir>0))
		{
			const auto& EndPoint=FireTower::Data().Samples.back();
			const FVector Cabin(EndPoint.X,EndPoint.Y-25.,EndPoint.Z+15.);
			const auto Aim=(Cabin-Bike->GetActorLocation()*.01).Rotation();
			Bike->HeadYaw=FMath::Clamp(float(FRotator::NormalizeAxis(Aim.Yaw-Bike->GetActorRotation().Yaw)),-90.f,90.f);
			Bike->HeadPitch=Stations[View]==5049. ? 29.f : 19.f;
		}
		if (Frame==39)
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("FireTower_%s_%04d"),Dir==1 ? TEXT("Up"):TEXT("Down"),int32(Stations[View])),false,true);
		if (Frame>43 && !FScreenshotRequest::IsScreenshotRequested()) { ++View; Frame=0; }
	}

	void Finish()
	{
		UE_LOG(LogTemp,Display,TEXT("FireTowerTest %s checks=%d failures=%d"),Failures ? TEXT("FAILED") : TEXT("PASSED"),Checks,Failures);
		Phase=-1;
		FPlatformMisc::RequestExit(false);
	}
};

void StartFireTowerVerification(APracticeGameMode* Mode)
{
	auto Test=MakeShared<FFireTowerVerification>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float)
	{
		if (World==Mode->GetWorld()) Test->Tick(*World);
	});
}
#endif
