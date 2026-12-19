#include "ManualDrive.h"
#include "MT07Reference.h"
#include "RoadSuspension.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "County.h"
#include "CountyContact.h"

namespace RoadChecks
{
	constexpr double Mass=265., G=9.81, Dt=1./120., Mph=.44704;

	struct FSurvey
	{
		int32 Steps=0, Failures=0;
		void Expect(bool Good, const TCHAR* Why)
		{
			if (!Good && ++Failures<=8) UE_LOG(LogTemp,Error,TEXT("Road18 step=%d %s"),Steps,Why);
		}

		void Inspect(const FManualDrive& Bike, double V)
		{
			++Steps;
			Expect(FMath::IsFinite(V) && V>=0. && !Bike.Balance.State.bFallen && Bike.Wheels.bRoadModel &&
				Bike.Wheels.TireLossJ>=-1.e-7,TEXT("finite speed and passive tires"));
			for (auto* End : {&Bike.Wheels.Front,&Bike.Wheels.Rear})
			{
				const double Force=FMath::Sqrt(End->LongN*End->LongN+End->LateralN*End->LateralN);
				Expect(FMath::Abs(End->CompressionM)<=.065 && End->GapM>=0. && End->GapM<=.25 &&
					End->LoadN>=0. && End->Omega>=0. && FMath::IsFinite(End->VerticalMps) &&
					Force<=End->BudgetN+1.e-5,TEXT("travel or friction limit"));
				if (!End->bContact || End->GapM>0.)
					Expect(End->LoadN==0. && Force==0.,TEXT("airborne force"));
			}
		}

		FManualDrive Rolling(double Speed)
		{
			FManualDrive Bike;
			Bike.bUseBalance=Bike.bUseWheels=Bike.bRoadModel=true;
			Bike.Wheels.Front.Omega=Speed/WheelDynamics::FrontRadiusM;
			Bike.Wheels.Rear.Omega=Speed/MT07::RadiusM;
			return Bike;
		}

		double Stop(EWheelSurface Surface, double Factor)
		{
			double V=45.*Mph, Distance=0., Dive=0., RearExtension=0.;
			FManualDrive Bike=Rolling(V);
			Bike.Contact.FrontGrip=Bike.Contact.RearGrip=Factor;
			Bike.Contact.FrontSurface=Bike.Contact.RearSurface=Surface;
			FRiderCommands Input;
			Input.bValid=Input.bSteeringValid=true;
			int32 Locks=0;
			for (int32 I=0; I<1600 && V>0.; ++I)
			{
				Input.FrontBrake=Input.RearBrake=FMath::Min(1.f,(I+1)/30.f);
				const double NewV=Bike.Step(V,Input);
				Inspect(Bike,NewV);
				Expect(NewV<=V+1.e-5,TEXT("braking speed gain"));
				Distance+=NewV*Dt;
				V=NewV;
				const auto& W=Bike.Wheels;
				Dive=FMath::Max(Dive,W.Front.CompressionM);
				RearExtension=FMath::Max(RearExtension,-W.Rear.CompressionM);
				if (W.Front.bLocked || W.Rear.bLocked) ++Locks;
			}
			Expect(V==0. && Dive>.005 && RearExtension>.005 && Locks>0,TEXT("stop, lock and dive"));
			for (int32 I=0;I<240;++I) { V=Bike.Step(V,Input); Inspect(Bike,V); }
			Expect(V==0. && FMath::Abs(Bike.Wheels.Front.CompressionM)<.0001,TEXT("settle at rest"));
			UE_LOG(LogTemp,Display,TEXT("Road18 stop45 muScale=%.2f distanceM=%.3f diveMm=%.2f extensionMm=%.2f lockSteps=%d"),
				Factor,Distance,1000.*Dive,1000.*RearExtension,Locks);
			return Distance;
		}

		// Isolate curvature and spring response with prescribed, smooth vertical input.
		void Contour()
		{
			auto Bike=Rolling(20.);
			FRiderCommands Input;
			Input.bValid=Input.bSteeringValid=true;
			double V=20., Low=2., High=0., MinBump=1., FrontOnly=0.;
			for (int32 I=0;I<480;++I)
			{
				const double T=Dt*I;
				Bike.Contact.FrontZ=I<24 ? .01*FMath::Square(FMath::Sin(UE_DOUBLE_PI*T/.2)) : 0.;
				Bike.Contact.CenterZ=I>=120 && I<360 ? .35*(1.-FMath::Cos(UE_DOUBLE_PI*(T-1.))) : 0.;
				V=Bike.Step(V,Input);
				Inspect(Bike,V);
				const auto& W=Bike.Wheels;
				if (I==6)
				{
					FrontOnly=W.Front.CompressionM-W.Rear.CompressionM;
					Expect(FrontOnly>.001 && FMath::Abs(W.Rear.CompressionM)<.0005,TEXT("independent bump"));
				}
				const double Load=(W.Front.LoadN+W.Rear.LoadN)/(Mass*G);
				if (I>=120 && I<360)
				{
					Low=FMath::Min(Low,Load);
					High=FMath::Max(High,Load);
					MinBump=FMath::Min(MinBump,W.Front.CompressionM);
				}
			}
			Expect(Low<.80 && Low>.4 && High>1.2 && MinBump<-.005,TEXT("crest and compression load"));
			UE_LOG(LogTemp,Display,TEXT("Road18 frontBumpMm=%.3f crestWeight=%.3f dipWeight=%.3f"),FrontOnly*1000.,Low,High);
		}

		// Deliberate high-grip/high-CG stress setup within the F2 ranges.
		// Exercise the actual crank and contact impulses, then back off.
		void Lift(bool UnderPower)
		{
			double V=UnderPower ? 10. : 24.;
			auto Bike=Rolling(V);
			Bike.WheelSetup.HeightM=.85f;
			if (UnderPower) Bike.WheelSetup.FrontFraction=.40f;
			Bike.WheelSetup.Grip=1.5f;
			Bike.Settings.FrontDecel=10.f;
			FRiderCommands Input;
			Input.bValid=Input.bSteeringValid=true;
			if (UnderPower)
			{
				Bike.State.Gear=1;
				Bike.State.Omega=V*MT07::RadPerMetre(1);
				Bike.State.Rpm=Bike.State.Omega*30./UE_DOUBLE_PI;
			}
			double Peak=0., MaxLoad=0., Flight=0.;
			const auto& End=UnderPower ? Bike.Wheels.Front : Bike.Wheels.Rear;
			for (int32 I=0; I<480; ++I)
			{
				const bool Release=I>=95 || Peak>.018;
				const float Demand=Release ? 0.f : FMath::Min(1.f,I/40.f);
				Input.Throttle=UnderPower ? Demand : 0.f;
				Input.FrontBrake=UnderPower ? 0.f : Demand;
				Input.Clutch=Release ? 1.f : 0.f;
				V=Bike.Step(V,Input);
				Inspect(Bike,V);
				Peak=FMath::Max(Peak,End.GapM);
				if (End.GapM>0.) Flight+=Dt;
				if (Release) MaxLoad=FMath::Max(MaxLoad,End.LoadN);
			}
			UE_LOG(LogTemp,Display,TEXT("Road18 %s peakMm=%.2f airborneSec=%.3f returnN=%.1f settledMm=%.3f"),
				UnderPower ? TEXT("front") : TEXT("rear"),Peak*1000.,Flight,MaxLoad,End.CompressionM*1000.);
			Expect(Peak>.001 && Peak<.25 && MaxLoad>Mass*G*.55 && End.bContact && FMath::Abs(End.CompressionM)<.002,
				TEXT("lift and recontact"));
			Bike.Recover();
			Expect(!Bike.Wheels.bInitialized && !Bike.Wheels.Front.GapM && !Bike.Wheels.Rear.GapM &&
				!Bike.Balance.State.TrailNm && Bike.bRoadModel,TEXT("clear vertical state"));
		}

		// Prescribe station travel, independent of steering and motor power.
		// This checks surface regularity at speed, not cornering ability.
		void Sweep()
		{
			const auto& Graph=FCounty::Get();
			constexpr double V=60.*Mph;
			double MinLoad=10., MaxLoad=0., MaxTravel=0.;
			int32 Count=0, Unloaded=0;
			const FWheelSettings Settings;
			for (int32 Index=0;Index<Graph.Edges.Num();++Index)
			for (int32 Direction : {-1,1})
			{
				const auto& Road=Graph.Edges[Index];
				FWheelState Wheels;
				FWheelContact C;
				FCountyPosition Center;
				Center.bValid=true;
				Center.Edge=Index;
				for (double S=County::Cut; S<Road.Length-County::Cut; S+=V*Dt)
				{
					Center.D=Direction>0 ? S : Road.Length-S;
					const auto A=Road.At(Center.D);
					const FVector Forward=(A.T+FVector(0.,0.,Road.Grade(Center.D))).GetSafeNormal()*Direction;
					C.SlopeSin=Forward.Z;
					CountyContact::Sample(Center,A.P+A.R*(1.95*Direction),Forward,C);
					RoadSuspension::Step(Wheels,Settings,C,Mass,V);
					const double Load=(Wheels.Front.LoadN+Wheels.Rear.LoadN)/(Mass*G);
					MinLoad=FMath::Min(MinLoad,Load);
					MaxLoad=FMath::Max(MaxLoad,Load);
					if (!Wheels.Front.bContact || !Wheels.Rear.bContact) ++Unloaded;
					MaxTravel=FMath::Max3(MaxTravel,FMath::Abs(Wheels.Front.CompressionM),FMath::Abs(Wheels.Rear.CompressionM));
					++Count;
				}
			}
			UE_LOG(LogTemp,Display,TEXT("Road18 verticalSweep60mph samples=%d normalWeight=%.3f..%.3f travelMm=%.3f unloaded=%d"),
				Count,MinLoad,MaxLoad,1000.*MaxTravel,Unloaded);
			Expect(Count>400000 && MinLoad>0. && MaxLoad<2. && MaxTravel<.065 && !Unloaded,TEXT("lane support at speed"));
		}

		void Hill()
		{
			FRiderCommands Input;
			Input.bValid=Input.bSteeringValid=true;
			for (bool FrontBrake : {false,true})
			{
				double V=6., Distance=0.;
				auto Bike=Rolling(V);
				Bike.Contact.SlopeSin=-.08;
				Bike.Contact.FrontZ=-.056;
				Bike.Contact.RearZ=.056;
				Input.FrontBrake=FrontBrake ? .45f : 0.f;
				Input.RearBrake=FrontBrake ? 0.f : .6f;
				for (int32 I=0;I<960;++I)
				{
					V=Bike.Step(V,Input);
					Inspect(Bike,V);
					Distance+=V*Dt;
					Bike.Contact.CenterZ=Distance*Bike.Contact.SlopeSin;
				}
				UE_LOG(LogTemp,Display,TEXT("Road18 downhill %s distanceM=%.3f finalMps=%.6f"),
					FrontBrake ? TEXT("front") : TEXT("rear"),Distance,V);
				Expect(V==0. && Distance>1. && !Bike.Wheels.Front.Omega && !Bike.Wheels.Rear.Omega,
					TEXT("single-brake downhill creep"));
			}
			auto Bike=Rolling(0.);
			Bike.State.Gear=1;
			Bike.Contact.SlopeSin=.10;
			Bike.Contact.FrontZ=.07;
			Bike.Contact.RearZ=-.07;
			Input.FrontBrake=Input.RearBrake=0.;
			Input.Clutch=.70f;
			double V=0.;
			for (int32 I=0;I<60;++I) V=Bike.Step(V,Input);
			Expect(!V && Bike.State.bRunning && !Bike.Wheels.Rear.Omega && Bike.Wheels.Rear.LongN>0. &&
				!Bike.Wheels.Front.LongN,TEXT("stationary uphill clutch bite"));
			Input.FrontBrake=Input.RearBrake=1.f;
			Input.Clutch=0.;
			for (int32 I=0;I<120;++I) V=Bike.Step(V,Input);
			Expect(Bike.State.bStalled && !V,TEXT("stall on hill"));
			Input.Clutch=1.f;
			const ERiderEvent Restart[]={ERiderEvent::Start};
			V=Bike.Step(V,Input,Restart);
			for (int32 I=0;I<90;++I) V=Bike.Step(V,Input);
			Expect(Bike.State.bRunning && !V && Bike.State.Gear==1,TEXT("restart in first on hill"));
			UE_LOG(LogTemp,Display,TEXT("Road18 uphill restartRPM=%.1f finalMps=%.5f"),Bike.State.Rpm,V);
		}

		void Split()
		{
			double V=13.;
			auto Bike=Rolling(V);
			FRiderCommands Input;
			Input.bValid=Input.bSteeringValid=true;
			Input.RearBrake=1.f;
			Bike.Contact.RearSurface=EWheelSurface::Grass;
			Bike.Contact.RearGrip=.40;
			bool Locked=false;
			for (int32 I=0;I<240;++I)
			{
				if (I==90) Input.RearBrake=0.;
				if (I==130) Bike.Contact.Front=false;
				if (I==135) Bike.Contact.Front=true;
				V=Bike.Step(V,Input);
				Inspect(Bike,V);
				auto& W=Bike.Wheels;
				Locked|=W.Rear.bLocked;
				Expect(W.Front.SurfaceGrip>W.Rear.SurfaceGrip && (Bike.Contact.Front ||
					(!W.Front.LoadN && W.Front.Omega>0.)),TEXT("surface or detached rolling wheel"));
			}
			Expect(Locked && FMath::Abs(Bike.Wheels.Rear.Slip)<.01 && Bike.Wheels.Front.bContact,
				TEXT("rear slide recovery"));
			UE_LOG(LogTemp,Display,TEXT("Road18 split locked=%d recoveredSlip=%.5f"),int32(Locked),Bike.Wheels.Rear.Slip);
		}
	};
}

bool VerifyRoad18()
{
	RoadChecks::FSurvey T;
	T.Contour();
	T.Sweep();
	const double Dry=T.Stop(EWheelSurface::Asphalt,1.);
	const double Loose=T.Stop(EWheelSurface::Gravel,.66);
	const double Grass=T.Stop(EWheelSurface::Grass,.4);
	T.Expect(Dry<Loose && Loose<Grass,TEXT("surface ordering"));
	T.Lift(true);
	T.Lift(false);
	T.Hill();
	T.Split();
	UE_LOG(LogTemp,Display,TEXT("Road18 steps=%d failures=%d"),T.Steps,T.Failures);
	return T.Failures==0;
}
#endif
