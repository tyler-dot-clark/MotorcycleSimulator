#include "ExpansionBridge.h"
#include "FlintFramePace.h"
#include "PracticeGameMode.h"
#include "Waterfront.h"
#include "Materials/Material.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "ProfilingDebugging/TraceAuxiliary.h"
#include "AssistedRide.h"
#include "BikeVisuals.h"
#include "CountyGraphics.h"
#include "Components/SpotLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "EngineUtils.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture.h"
#include "ContentStreaming.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "UObject/UObjectIterator.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "CountyClock.h"
#include "CountySky.h"
#include "RHIStats.h"
#include "RenderingThread.h"
#include "RenderTimer.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "ImageUtils.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "FireTower.h"
#include "Saddle.h"
#include "RiderController.h"
#include "PlayerExperience.h"
#include "InputKeyEventArgs.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "FireTowerCuts.h"
#include "Misc/FileHelper.h"
#include "MotorcyclePawn.h"
#include "RideSupport.h"
#include "UnrealClient.h"
#include "MotionFrames.inl"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
namespace SaddleWoods
{
	void Advance(FVector PositionM);
	bool TreeStop06(int32 Step,FVector& Eye,bool Inspect,int32& Errors);
}
#endif
struct FFireTowerVerification
{
	using Kind=CountySurface::EKind;
	int32 Checks=0, Failures=0, Frame=0, Phase=0, View=0;
	int32 Dir=FireTower::Direction();
	double End=FireTower::Data().Samples.back().S;
	FVector Safe;
	bool bEdgeCrash=false;
	bool bSeamCrash=false;
	const bool bBoundaries=FParse::Param(FCommandLine::Get(),TEXT("FireTowerM2Check"));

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
					FHitResult DeckTrace;
					const auto A=P*100.;
					const bool OK=World.LineTraceSingleByChannel(DeckTrace,A+FVector(0,0,30),A-FVector(0,0,30),ECC_Visibility,Sign>0 ? DeckParams : Params);
					const double Error=FMath::Abs(DeckTrace.ImpactPoint.Z-A.Z);
					if (OK) { ++Traces; Worst=FMath::Max(Worst,Error); }
					Check(OK && Error<=2. && DeckTrace.ImpactNormal.Z>.9,TEXT("support trace"),S,L);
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
		if (RideSupport::Enabled()) CheckPitch(Bike);
		if (bBoundaries) CheckBoundaries(Bike);
	}

#include "FireTowerBoundaryChecks.inl"

	void CheckPitch(AMotorcyclePawn& Bike)
	{
		// Sweep the inside lanes by centimetres even where a rider cannot
		// maintain the lane at speed. Compare to independent mesh queries.
		const auto& Tile=FireTower::Data();
		// Halfway between two surveyed sections the unbanked pavement
		// should still be level across its width. Measure absolute height,
		// independently of the triangle hit used by the pitch solver.
		double Warp=0.;
		for (uint32 I=1;I<Tile.Samples.size();++I)
		{
			const auto& A=Tile.Samples[I-1];
			const auto& B=Tile.Samples[I];
			for (double L:{-3.42,-3.25,-2.5,-1.75,-.5,-.1,.1,.5,1.75,2.5,3.25,3.42})
			{
				FireTowerData::Hit H;
				const bool OK=Tile.Query(.5*(A.X+B.X-L*(A.TY+B.TY)),.5*(A.Y+B.Y+L*(A.TX+B.TX)),H);
				if (!OK || H.Kind!=1) { Check(false,TEXT("lane cross section"),A.S,L); break; }
				Warp=FMath::Max(Warp,FMath::Abs(H.Z-.5*(A.Z+B.Z)));
			}
		}
		UE_LOG(LogTemp,Display,TEXT("FireTowerTest cross sections maxWarpMm=%.5f"),1000.*Warp);
		if (!FParse::Param(FCommandLine::Get(),TEXT("FireTowerCoarseDeck")))
			Check(Warp<.00025,TEXT("pavement diagonal ripple"));
		for (double S:{1937.135,5028.065,3611.})
		for (int32 Sign:{1,-1})
		{
			double Worst=0.,Jump=0.,Last=0.;
			for (int32 I=-400;I<=400;++I)
			{
				const auto K=Tile.At(S+.01*I*Sign);
				const FVector P(K.X-Sign*1.75*K.TY,K.Y+Sign*1.75*K.TX,K.Z);
				FRotator Heading=FVector(Sign*K.TX,Sign*K.TY,0.).Rotation();
				Heading.Pitch=Last;
				FireTowerData::Hit A,B;
				const bool OK=RideSupport::GroundPitch(P,Heading,{});
				const FVector D=Heading.Vector()*(.5*WheelDynamics::WheelbaseM);
				if (!OK || !Tile.Query(P.X+D.X,P.Y+D.Y,A) || !Tile.Query(P.X-D.X,P.Y-D.Y,B))
				{
					Check(false,TEXT("chord sweep"),K.S); break;
				}
				const double Ref=FMath::RadiansToDegrees(FMath::Atan2(A.Z-B.Z,D.Size2D()*2.));
				Worst=FMath::Max(Worst,FMath::Abs(Ref-Heading.Pitch));
				if (I>-400) Jump=FMath::Max(Jump,FMath::Abs(Heading.Pitch-Last));
				Last=Heading.Pitch;
			}
			Check(Worst<.003 && Jump<(Tile.Deck.empty() && Tile.Tiles.empty() ? .04 : .01),TEXT("signed span continuity"),S,Sign);
			UE_LOG(LogTemp,Display,TEXT("FireTowerTest sweep S=%.3f dir=%d error=%.6f step=%.6f"),S,Sign,Worst,Jump);
		}
		const auto K=Tile.At(3611.);
		const FVector P(K.X,K.Y,K.Z);
		for (double Height:{.25,1.})
		{
			auto H=FVector(K.TX,K.TY,0.).Rotation();
			const auto Raised=P+FVector(0,0,Height);
			FWheelContact Pair;
			CountySurface::FHit A,B;
			CountySurface::Sample(Raised,H.Vector(),{},Pair,A,B);
			Check(Pair.Front==(Height<.5) && !Pair.Rear && !RideSupport::GroundPitch(Raised,H,{}) &&
				H.Pitch==0.,TEXT("single or unreachable support"));
		}
		// Start beyond probe reach. There must be real flight before a
		// recoverable two-wheel landing restores the signed deck reference.
		Landing(Bike,Dir>0 ? 1937.135 : 5028.065);
		if (bBoundaries) Landing(Bike,FireTowerData::Crossings[7][Dir+1],true);
	}

	void Landing(AMotorcyclePawn& Bike,double Station,bool bAcross=false)
	{
		auto& R=Bike.TestRide();
		FTransform Pose;
		if (!FireTower::Spawn(Station,Dir,Pose))
		{
			Check(false,TEXT("landing start")); return;
		}
		Pose.AddToTranslation(FVector(0.,0.,32.));
		R.Park(Pose);
		int32 Air=0;
		for (int32 I=0;I<90;++I)
		{
			R.Advance(1.f/120,FRiderCommands{},nullptr);
			if (!R.IsAirborne()) break;
			++Air;
		}
		const auto Heading=Bike.GetActorRotation();
		FWheelContact Landed;
		CountySurface::FHit Front,Rear;
		CountySurface::Sample(Bike.GetActorLocation()*.01-FVector(0.,0.,.96),Heading.Vector(),R.CountyPose,Landed,Front,Rear);
		const double Error=FMath::Abs(Heading.Pitch-FMath::RadiansToDegrees(FMath::Asin(Landed.SlopeSin)));
		Check(Air>10 && !R.IsAirborne() && !R.IsFallen() && R.CountyPose.bValid &&
			Landed.Front && Landed.Rear && Error<.003,TEXT("landing on span"));
		UE_LOG(LogTemp,Display,TEXT("FireTowerTest airborne steps=%d landingErrorDeg=%.6f"),Air,Error);
		if (bAcross)
		{
			Check(Straddles(Bike.GetActorLocation()*.01,Heading.Vector(),7),TEXT("landing straddles boundary"),Station);
			UE_LOG(LogTemp,Display,TEXT("FireTowerM2 landing boundary=8 dir=%d station=%.5f"),Dir,R.CountyPose.D);
		}
		R.Park(FireTower::Start());
	}

	// Drive with measured bar inputs and a forward look point. Never constrain
	// the pose or velocity during a run, even when both wheels leave the road.
	void Drive(AMotorcyclePawn& Bike,bool Verge,bool bAcross=false)
	{
		auto& R=Bike.TestRide();
		const auto& Tile=FireTower::Data();
		const int32 Sign=Verge ? 1 : Dir;
		// Surveyed open shoulder, clear of both cut faces and drop barriers.
		const double Start=bAcross ? 91. : Verge ? 1203. : Sign==1 ? 12. : End-12.;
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
		bool bGrassCrossing=false;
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
			if (bAcross && R.FrontPatch.Kind==Kind::Grass && R.RearPatch.Kind==Kind::Grass &&
				Straddles(Bike.GetActorLocation()*.01,Bike.GetActorForwardVector(),0)) bGrassCrossing=true;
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
		if (bAcross)
		{
			Check(bGrassCrossing,TEXT("crossed seam on grass"),S);
			UE_LOG(LogTemp,Display,TEXT("FireTowerM2 verge boundary=1 grass=%d rejoin=%d"),int32(bGrassCrossing),int32(Return));
		}
	}

	// Real frame deltas, one Advance per rendered frame. Enter each run rolling
	// in neutral. Use measured bars at walking speed and ordinary rider
	// steering at road speeds where a bar angle alone cannot balance the bike.
	struct FPass { double Station; int32 Sign; double EntryMps; };
	inline static constexpr FPass Passes[]={
		{1937.135,1,5.2},{5028.065,-1,4.5},{3611.,1,9.},{3611.,-1,14.},
		{4444.50,1,9.},{1754.80,-1,9.},{4506.49,1,8.},{4506.49,-1,8.}
	};
	static constexpr int32 BasePasses=UE_ARRAY_COUNT(Passes);
	// The first eight remain the M1 comparison. Follow with the two actual
	// lane crossings of each boundary in survey order, uphill then downhill.
	FPass CurrentPass() const
	{
		if (Run<BasePasses) return Passes[Run];
		const int32 Index=(Run-BasePasses)/2;
		const int32 Sign=(Run%2) ? -1 : 1;
		constexpr double Speed[]={9.,9.,9.,5.2,9.,9.,8.,7.,7.};
		return {FireTowerData::Crossings[Index][Sign+1],Sign,Speed[Index]};
	}
	FString Trace;
	int32 Run=0, Steps=0;
	double LastFrame=0., WorstError=0.;
	bool bMoving=false;
	bool bStraddled=false;
	const bool bMotion=FParse::Param(FCommandLine::Get(),TEXT("FireTowerMotion"));
	const bool bCapture=FParse::Param(FCommandLine::Get(),TEXT("FireTowerSequence"));
	const bool bProfile=FParse::Param(FCommandLine::Get(),TEXT("FireTowerM1Profile"));
	int32 Round=0;

	void RecordStep(const UAssistedRide& R)
	{
		const auto& W=R.Wheels();
		const auto& C=R.GetCommands();
		const auto& Contact=R.Manual.Contact;
		const FVector P=R.GetOwner()->GetActorLocation()*.01-FVector(0,0,.96);
		const auto Heading=R.GetOwner()->GetActorRotation();
		const auto F=Heading.Vector();
		if (bBoundaries && Run>=BasePasses)
			bStraddled|=Straddles(P,F,(Run-BasePasses)/2);
		FireTowerData::Hit H;
		const bool Found=FireTower::Data().Query(P.X,P.Y,H);
		const double Face=FMath::RadiansToDegrees(FMath::Atan2(-F.GetSafeNormal2D().Dot(FVector(H.NX,H.NY,0.)),H.NZ));
		FWheelContact Pair;
		CountySurface::FHit Front,Rear;
		CountySurface::Sample(P,F,R.CountyPose,Pair,Front,Rear);
		const double Angle=FMath::RadiansToDegrees(FMath::Asin(Pair.SlopeSin));
		WorstError=FMath::Max(WorstError,FMath::Abs(Angle-Heading.Pitch));
		Check(Found && H.Kind==1 && Contact.Front && Contact.Rear && Pair.Front && Pair.Rear &&
			W.Front.bContact && W.Rear.bContact && W.Front.SurfaceGrip==1. && W.Rear.SurfaceGrip==1. &&
			!R.IsAirborne() && !R.IsFallen() && !R.IsBlocked(),TEXT("moving pavement support"),H.S);
		++Steps;
		Trace.Appendf(TEXT("step,%d,%d,%d,%.8f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.5f,%.4f,%.4f,%.4f,%.4f,%u,%.6f,%.6f,%.6f,%d,%d,%.6f,%.5f,%.5f,%.7f,%.7f,%.4f,%.4f,%.6f,,,,,,%.6f\n"),
			Run,Frame,Steps,FEngineModel::StepSeconds,H.S,P.X,P.Y,P.Z,Heading.Yaw,R.GetSignedSpeedKmh()/3.6,
			FMath::RadiansToDegrees(R.Balance().BarRad),C.Throttle,C.Clutch,C.FrontBrake,C.RearBrake,H.FaceIndex,Face,Front.Z,Rear.Z,
			int32(Pair.Front),int32(Pair.Rear),Angle,W.Front.LoadN,W.Rear.LoadN,W.Front.CompressionM,W.Rear.CompressionM,
			W.Front.SurfaceGrip,W.Rear.SurfaceGrip,Heading.Pitch,C.Steer);
	}

	void Motion(AMotorcyclePawn& Bike,float Dt)
	{
		auto& R=Bike.TestRide();
		if (Trace.IsEmpty())
		{
			Bike.SetActorTickEnabled(false);
			CountyClock::Seek(Bike.GetWorld(),12.);
			if (bProfile)
			{
				const auto* Window=Bike.GetWorld()->GetGameViewport();
				const FIntPoint Size=Window && Window->Viewport ? Window->Viewport->GetSizeXY() : FIntPoint::ZeroValue;
				auto Setting=[](const TCHAR* Name)
				{
					const auto* Value=IConsoleManager::Get().FindConsoleVariable(Name);
					return Value ? Value->GetFloat() : -1.f;
				};
				UE_LOG(LogTemp,Display,TEXT("FireTowerM1 helmet noon size=%dx%d cap=%.2f vsync=%.0f smooth=%d"),
					Size.X,Size.Y,Setting(TEXT("t.MaxFPS")),Setting(TEXT("r.VSync")),int32(GEngine->bSmoothFrameRate));
			}
			Trace.Reserve((bBoundaries ? 4 : 1)*1024*1024);
			Trace=TEXT("type,run,frame,step,dt,s,x,y,z,yaw,mps,bar,gas,clutch,frontBrake,rearBrake,face,facePitch,frontZ,rearZ,frontReach,rearReach,chord,frontN,rearN,frontStroke,rearStroke,frontGrip,rearGrip,actorPitch,chassisPitch,helmetPitch,helmetZ,wallDt,dropped,steer\n");
		}
		if (!bMoving)
		{
			if (FScreenshotRequest::IsScreenshotRequested()) return;
			if (Run>=BasePasses+(bBoundaries ? 18 : 0))
			{
				const FString File=Round ? FString::Printf(TEXT("TowerMotion%d.csv"),Round) : TEXT("TowerMotion.csv");
				Check(FFileHelper::SaveStringToFile(Trace,*(FPaths::ProjectSavedDir()/File),
					FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("write motion trace"));
				if (bProfile)
				{
					const auto Memory=FPlatformMemory::GetStats();
					UE_LOG(LogTemp,Display,TEXT("FireTowerM1 pass=%d residentMiB=%.1f peakMiB=%.1f"),
						Round,Memory.UsedPhysical/1048576.,Memory.PeakUsedPhysical/1048576.);
					if (++Round<=3)
					{
						// One cold route, then three measured repeats. No CSV
						// write or reset is inside a measured frame interval.
						Trace.Reset();
						Run=0;
						return;
					}
				}
				Finish();
				return;
			}
			const auto Pass=CurrentPass();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
			if (FireTower::Streaming())
			{
				const auto K=FireTower::Data().At(Pass.Station-Pass.Sign*Pass.EntryMps*.82);
				const FVector Destination(K.X,K.Y,K.Z);
				if (!FireTower::AdvanceStream(Bike.GetActorLocation()*.01,FVector::ZeroVector,R.CountyPose.D,&Destination))
					return; // reset and prefetch are outside the measured window
			}
#endif
			FTransform Pose;
			if (!FireTower::Spawn(Pass.Station-Pass.Sign*Pass.EntryMps*.82,Pass.Sign,Pose))
			{
				Check(false,TEXT("motion start")); Finish(); return;
			}
			R.Reset(Pose);
			R.Manual.Reset();
			R.Manual.bParked=false;
			R.Speed=float(Pass.EntryMps);
			R.Manual.Wheels.Front.Omega=Pass.EntryMps/WheelDynamics::FrontRadiusM;
			R.Manual.Wheels.Rear.Omega=Pass.EntryMps/.31;
			Bike.UpdateView(0.f,0.f);
			LastFrame=FPlatformTime::Seconds();
			Steps=0; WorstError=0.; bMoving=true; bStraddled=false;
			return;
		}
		const auto Pass=CurrentPass();
		const double Wall=FPlatformTime::Seconds();
		const auto Here=Bike.GetActorLocation()*.01;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (FireTower::Streaming() && !FireTower::AdvanceStream(Here,Bike.GetActorForwardVector()*(R.GetSignedSpeedKmh()/3.6),
			R.CountyPose.D,nullptr))
		{
			Check(false,TEXT("hold in motion sample"));
			Finish();
			return;
		}
#endif
		const double Lookahead=Pass.EntryMps<6. ? 2.8 : 6.;
		const auto K=FireTower::Data().At(R.CountyPose.D+Pass.Sign*Lookahead);
		const double Lane=Pass.Sign*1.75;
		const FVector Look=FVector(K.X-K.TY*Lane,K.Y+K.TX*Lane,K.Z)-Here;
		const double Curve=2.*Look.Dot(Bike.GetActorRightVector())/FMath::Max(2.,Look.SizeSquared2D());
		FRiderCommands C;
		C.bValid=C.bSteeringValid=true;
		C.bMeasuredBars=Pass.EntryMps<6.;
		C.Clutch=1.f;
		if (C.bMeasuredBars) C.BarDegrees=float(FMath::RadiansToDegrees(FMath::Atan(Curve*WheelDynamics::WheelbaseM)));
		else C.Steer=float(FMath::Clamp(FMath::Atan(Curve*FMath::Square(Pass.EntryMps)/9.81)/.59,-.35,.35));
		R.ManualRecorder=[this](const UAssistedRide& Live,TConstArrayView<ERiderEvent>){RecordStep(Live);};
		const float Distance=R.Advance(Dt,C,nullptr);
		R.ManualRecorder=nullptr;
		Bike.TrackRecovery();
		Bike.UpdateView(Dt,Distance);
		Bike.UpdateEnvironment();
		Trace.Appendf(TEXT("frame,%d,%d,%d,%.8f,%.6f,,,,,,,,,,,,,,,,,,,,,,,,%.6f,%.6f,%.6f,%.7f,%.8f,%d,\n"),
			Run,Frame,Steps,Dt,R.CountyPose.D,Bike.GetActorRotation().Pitch,Bike.Bike->GetComponentRotation().Pitch,
			Bike.Helmet->GetComponentRotation().Pitch,Bike.Helmet->GetComponentLocation().Z*.01,Wall-LastFrame,R.Clock.DroppedSteps());
		LastFrame=Wall;
		if (bCapture && Steps>=42 && Steps<=174 && !FScreenshotRequest::IsScreenshotRequested())
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Pass%d_%04d"),Run,Steps),false,false);
		if (Steps>=198 || R.IsFallen() || R.IsStranded())
		{
			UE_LOG(LogTemp,Display,TEXT("FireTowerTest moving run=%d station=%.3f entry=%.2f end=%.3f errorDeg=%.6f"),
				Run,Pass.Station,Pass.EntryMps,R.CountyPose.D,WorstError);
			Check(R.CountyPose.bValid && (R.CountyPose.D-Pass.Station)*Pass.Sign>0.,TEXT("cross station"),Pass.Station);
			if (RideSupport::Enabled()) Check(WorstError<.003,TEXT("actor follows proposed patches"),Pass.Station);
			if (bBoundaries && Run>=BasePasses)
			{
				Check(bStraddled,TEXT("moving tire pair straddled boundary"),Pass.Station,Pass.Sign);
				if (bStraddled)
				{
					const int32 Number=(Run-BasePasses)/2+1;
					UE_LOG(LogTemp,Display,TEXT("FireTowerM2 crossed run=%d boundary=%d round=%d"),Run,Number,Round);
				}
			}
			++Run; bMoving=false;
		}
	}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "FireTowerStreamDrive.inl"
#include "FireTowerStreamScenarios.inl"
#include "FireTowerStreamChecks.inl"
#include "FireTowerM5Test.inl"
#include "SaddleChecks.inl"
#include "SaddleSweep.inl"
#include "SaddleContinuity.inl"
#include "SaddleRenderChecks.inl"
#include "SaddleNight.inl"
#include "MapCChecks.inl"
#include "MapCDrive.inl"
#endif
	void Tick(UWorld& World,float Dt)
	{
		if (Phase<0 || ++Frame<8) return;
		auto* Bike=Cast<AMotorcyclePawn>(World.GetFirstPlayerController()->GetPawn());
		if (!Bike) { Check(false,TEXT("no bike")); Finish(); return; }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (Saddle::Enabled())
		{
			if (bNightAudit) { NightAudit(*Bike); return; }
			if (Saddle::IsNetwork())
			{
				const auto Args=FCommandLine::Get();
				if (FParse::Param(Args,TEXT("CountyTest")) && FParse::Param(Args,TEXT("SaddleViews"))) { MapCViews(*Bike); return; }
				if (FParse::Param(Args,TEXT("CountyTest")) && FParse::Param(Args,TEXT("SaddleCheck")))
				{
					if (FParse::Param(Args,TEXT("MapCCheck"))) { MapCCheck(*Bike,Dt); return; }
					if (FParse::Param(Args,TEXT("MapCDrive"))) { MapCLap(*Bike,Dt); return; }
				}
				Check(false,TEXT("unsupported Map C test")); Finish(); return;
			}
			if (bSweep) { Sweep(*Bike,Dt); return; }
			if (SaddleRenderTest(*Bike)) return;
			if (SaddleTick(*Bike,Dt)) return;
		}
		if (M5TestTick(*Bike,Dt)) return;
		if (FParse::Param(FCommandLine::Get(),TEXT("FireTowerM3Fault")) && FireTower::Streaming())
		{
			if (Frame>=60) StreamFault(*Bike);
			return;
		}
		if (FParse::Param(FCommandLine::Get(),TEXT("FireTowerM3Pace")))
		{
			if (Frame>=60) StreamPace(*Bike,Dt);
			return;
		}
		if (FireTower::Streaming() && FParse::Param(FCommandLine::Get(),TEXT("FireTowerM3Drive")))
		{
			if (Frame<60) return;
			if (!bDriveComplete)
			{
				if (Frame==60 && Dir<0)
				{
					Check(FireTower::Spawn(4600.,Dir,Remote),TEXT("cache remote lane"));
					if (FireTower::M5())
					{
						RemoteLane=FireTower::Locate(Remote.GetLocation()*.01,Remote.GetRotation().GetForwardVector(),{},true);
						Check(RemoteLane.bValid && RemoteLane.Edge==FireTower::Edge(),TEXT("cache M5 lane identity"));
					}
				}
				StreamDrive(*Bike,Dt);
			}
			else ExerciseStream(*Bike);
			return;
		}
#endif
		if (bMotion)
		{
			if (Frame>=60) Motion(*Bike,Dt);
			return;
		}
		auto& R=Bike->TestRide();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (Phase==6)
		{
			const int32 Result=FireTower::CycleTest();
			if (!Result) return;
			Check(Result==1 && R.Wheels().Front.bContact && R.Wheels().Rear.bContact,TEXT("stream cycle or home support"));
			UE_LOG(LogTemp,Display,TEXT("TowerStream cycles=%d failures=%d"),Result==1 ? 11 : 0,Failures);
			Finish();
			return;
		}
#endif
		if (Phase==0)
		{
			Survey(*Bike);
			if (!FParse::Param(FCommandLine::Get(),TEXT("FireTowerViewsOnly")))
			{
				Drive(*Bike,true);
				if (bBoundaries) Drive(*Bike,true,true);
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
			const double Expected=bSeamCrash ? FireTowerData::Crossings[6][Dir+1] : bEdgeCrash ? 4506.49 : 3611.;
			Check(FMath::Abs(R.CountyPose.D-Expected)<1. && FVector::Dist(Safe,Bike->GetActorLocation())<100.,TEXT("track lane"),R.CountyPose.D);
			if (bSeamCrash)
			{
				Check(Straddles(Bike->GetActorLocation()*.01,Bike->GetActorForwardVector(),6),TEXT("crash straddles boundary"),R.CountyPose.D);
				R.Transfer(Bike->GetActorTransform(),true,TEXT("FireTowerSeam"));
			}
			else if (bEdgeCrash)
			{
				// Drop onto the fill at the changed cross section and let the
				// rigid body resolve the terrain before requesting rider recovery.
				const auto K=FireTower::Data().At(4506.49);
				FVector P(K.X-5.35*K.TY,K.Y+5.35*K.TX,K.Z);
				const FVector F(Dir*K.TX,Dir*K.TY,0.);
				const auto H=CountySurface::Query(P,F,{});
				Check(H.bValid && H.Kind==Kind::Grass,TEXT("fill at crash site"));
				P.Z=H.Z+1.08;
				R.Transfer(FTransform(F.Rotation(),P*100.),true,TEXT("FireTowerEdge"));
				bool Grass=false;
				for (int32 I=0;I<90 && !R.IsStranded();++I)
				{
					R.Advance(1.f/120,FRiderCommands{},nullptr);
					Grass|=R.BodyState().GrassShare>0.;
				}
				Check(Grass && !R.IsStranded(),TEXT("edge crash ground reaction"));
				UE_LOG(LogTemp,Display,TEXT("FireTowerTest edge Z=%.3f grass=%d"),H.Z,int32(Grass));
			}
			else R.Transfer(Bike->GetActorTransform(),true,TEXT("FireTowerTest"));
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
			if (!bEdgeCrash)
			{
				bEdgeCrash=true;
				FTransform Pose;
				Check(FireTower::Spawn(4506.49,Dir,Pose),TEXT("edge approach"));
				R.Park(Pose);
				Phase=1; Frame=0;
				return;
			}
			if (bBoundaries && !bSeamCrash)
			{
				bSeamCrash=true;
				FTransform Pose;
				Check(FireTower::Spawn(FireTowerData::Crossings[6][Dir+1],Dir,Pose),TEXT("boundary approach"));
				R.Park(Pose);
				Phase=1; Frame=0;
				return;
			}
			if (bSeamCrash)
			{
				Check(R.CountyPose.bValid && R.Wheels().Front.bContact && R.Wheels().Rear.bContact &&
					Straddles(Bike->GetActorLocation()*.01,Bike->GetActorForwardVector(),6),TEXT("two-patch seam recovery"),R.CountyPose.D);
				UE_LOG(LogTemp,Display,TEXT("FireTowerM2 recovered boundary=7 dir=%d station=%.5f"),Dir,R.CountyPose.D);
			}
			Bike->RequestStation(false);
			Check(Bike->PendingStation==INDEX_NONE && !Bike->RequestTravel(TEXT("valley-store")),TEXT("no travel"));
			Bike->RequestStation(true);
			Phase=4; Frame=0;
			return;
		}
		if (Phase==4)
		{
			Check(FVector::Dist(FireTower::Start().GetLocation(),Bike->GetActorLocation())<50.,TEXT("home"));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
			if (FireTower::Streaming() && Dir==1 && FParse::Param(FCommandLine::Get(),TEXT("FireTowerM3Cycle")))
			{
				Phase=6;
				return;
			}
#endif
			if (!FParse::Param(FCommandLine::Get(),TEXT("FireTowerViews"))) { Finish(); return; }
			Phase=5; Frame=0;
			return;
		}
		static constexpr double Stations[]={12.,987.,1047.,1910.,1933.,1951.,2639.,3611.,4975.,5027.,5038.,5049.,
			4444.50,1754.80,4506.49,4506.49,1921.,1928.,1963.,2651.,1250.};
		constexpr float Yaw[]={-63.f,62.f,-62.f,62.f,-30.f,-28.f,28.f,35.f,28.f};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (Phase==7) { StreamViews(*Bike,World); return; }
#endif
		if (Frame==8)
		{
			if (View>=UE_ARRAY_COUNT(Stations))
			{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
				if (FireTower::Streaming() && FParse::Param(FCommandLine::Get(),TEXT("FireTowerM3Views")))
				{
					Phase=7;
					View=0;
					return;
				}
#endif
				Finish(); return;
			}
			FTransform Pose;
			if (FireTower::Spawn(Stations[View],Dir,Pose)) R.Park(Pose);
			else Check(false,TEXT("view spawn"),Stations[View]);
			CountyClock::Seek(&World,12.);
		}
		if (View>=12) { Bike->HeadYaw=Yaw[View-12]; Bike->HeadPitch=0.f; }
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
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	// Parked recording observes the normal pawn, never a second test driver.
	const TCHAR* Args=FCommandLine::Get();
	const bool ShadeCheck=FParse::Param(Args,TEXT("CountyTest")) && FParse::Param(Args,TEXT("P021ShadeCheck"));
	if (Saddle::Performance02() && (ShadeCheck || FParse::Param(Args,TEXT("P021Capture"))) &&
		!FParse::Param(FCommandLine::Get(),TEXT("SaddleCheck"))) return;
#endif
	auto Test=MakeShared<FFireTowerVerification>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float Dt)
	{
		if (World==Mode->GetWorld()) Test->Tick(*World,Dt);
	});
}
#endif
