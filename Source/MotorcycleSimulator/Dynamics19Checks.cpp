#include "ManualDrive.h"
#include "MT07Reference.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace Dynamics19
{
	constexpr double Mph=.44704, Dt=FEngineModel::StepSeconds;
	struct FChecks
	{
		int32 Failures=0, Steps=0;
		void Expect(bool Ok, const TCHAR* Name)
		{
			if (!Ok && ++Failures<=10) UE_LOG(LogTemp,Error,TEXT("Dynamics19 step=%d %s"),Steps,Name);
		}
	};

	struct FRig
	{
		FChecks& Test;
		FManualDrive Bike;
		FRiderCommands Input;
		double V, Distance=0., Pitch=0., FrontGap=0., RearGap=0., Slip=0.;
		int32 FrontAir=0, RearAir=0;
		FRig(FChecks& Checks, double MphStart=0.) : Test(Checks), V(MphStart*Mph)
		{
			Bike.bCoupled=Bike.bUseBalance=Bike.bUseWheels=Bike.bRoadModel=true;
			Bike.Wheels.Front.Omega=V/WheelDynamics::FrontRadiusM;
			Bike.Wheels.Rear.Omega=V/MT07::RadiusM;
			Input.bValid=Input.bSteeringValid=true;
		}
		void Grade(double Rise)
		{
			auto& Road=Bike.Contact;
			Road.SlopeSin=Rise/FMath::Sqrt(1.+Rise*Rise);
			Road.FrontZ=.5*WheelDynamics::WheelbaseM*Road.SlopeSin;
			Road.RearZ=-Road.FrontZ;
		}
		void Step(bool Steady=false)
		{
			const double Next=Bike.Step(V,Input);
			if (!Steady) V=Next;
			Distance+=V*Dt;
			Bike.Contact.CenterZ+=V*Dt*Bike.Contact.SlopeSin;
			const auto& W=Bike.Wheels;
			++Test.Steps;
			Test.Expect(!Bike.Balance.State.bFallen && W.bCoupled && FMath::IsFinite(V) &&
				FMath::IsFinite(W.PitchRad) && FMath::IsFinite(W.HeaveM) && Bike.State.BrakeJ>=0. &&
				W.TireLossJ>=-1.e-7,TEXT("pose or contact dissipation"));
			for (auto* End : {&W.Front,&W.Rear})
			{
				Test.Expect(End->LoadN>=0. && End->GapM>=0. && FMath::Abs(End->CompressionM)<=.065 &&
					FMath::Square(End->LongUsedN())+FMath::Square(End->LateralN)<=FMath::Square(End->BudgetN)+.001,
					TEXT("load or friction budget"));
				if (!End->bContact || End->GapM>0.)
					Test.Expect(End->LoadN==0. && End->LongN==0. && End->LateralN==0.,TEXT("airborne force"));
			}
			FrontAir+=W.Front.GapM>0.;
			RearAir+=W.Rear.GapM>0.;
			FrontGap=FMath::Max(FrontGap,W.Front.GapM);
			RearGap=FMath::Max(RearGap,W.Rear.GapM);
			Pitch=FMath::Max(Pitch,FMath::Abs(W.PitchRad));
			Slip=FMath::Max(Slip,W.Rear.Slip);
		}
		void Run(int32 Count) { for (int32 I=0;I<Count;++I) Step(); }
	};

	void Slopes(FChecks& Test)
	{
		for (int32 Sign : {-1,1})
		for (bool Front : {false,true})
		for (bool Neutral : {false,true})
		{
			FRig R(Test);
			R.Grade(Sign*.08);
			R.Run(60);
			Test.Expect(R.V==0. && R.Bike.bParked,TEXT("spawn parking"));
			R.Input.Clutch=Neutral ? 0.f : 1.f;
			R.Bike.State.Gear=Neutral ? 0 : 1;
			float& Brake=Front ? R.Input.FrontBrake : R.Input.RearBrake;
			Brake=.8f;
			R.Run(60);
			Test.Expect(R.V==0.,TEXT("stationary brake"));
			Brake=0.f;
			R.Run(240);
			const double Free=R.V;
			Test.Expect(Free*Sign< -1. && R.Bike.Wheels.Front.Omega*Sign<0. &&
				R.Bike.Wheels.Rear.Omega*Sign<0.,TEXT("signed free roll"));
			Brake=.8f;
			R.Run(180);
			Test.Expect(R.V==0. && R.Bike.Wheels.Front.Omega==0. && R.Bike.Wheels.Rear.Omega==0.,TEXT("catch and hold"));
			Brake=0.f;
			R.Run(120);
			Test.Expect(R.V*Sign<-.5,TEXT("roll after brake release"));
			UE_LOG(LogTemp,Display,TEXT("Dynamics19 slope=%d neutral=%d front=%d freeMph=%.3f releasedMph=%.3f"),
				Sign,int32(Neutral),int32(Front),Free/Mph,R.V/Mph);
		}
		FRig R(Test);
		R.Grade(.08);
		R.Bike.State.Gear=1;
		R.Input.Clutch=1.f;
		R.Run(120);
		Test.Expect(R.V<0.,TEXT("rollback before catch"));
		R.Input.Throttle=.50f;
		for (int32 I=1;I<=240;++I)
		{
			// Pause in the friction zone until there is enough road speed
			// to carry first gear. Releasing too early should stall.
			R.Input.Clutch=I<72 ? 1.f-.55f*I/72.f : I<168 ? .45f : .45f*(240-I)/72.f;
			R.Step();
		}
		UE_LOG(LogTemp,Display,TEXT("Dynamics19 hill restart mph=%.3f rpm=%.0f"),R.V/Mph,R.Bike.State.Rpm);
		Test.Expect(R.V>1. && R.Bike.State.bRunning,TEXT("clutch takeover across zero"));
		R.Bike.Recover();
		R.V=0.;
		R.Grade(-.08);
		R.Input={};
		R.Run(60);
		Test.Expect(R.V==0. && R.Bike.bParked,TEXT("recovery with lost input"));
	}

	void Equilibrium(FChecks& Test)
	{
		FRig R(Test);
		R.Input.Clutch=1.f;
		R.Run(120);
		const auto& W=R.Bike.Wheels;
		const double Weight=(MT07::CurbKg+R.Bike.Settings.RiderKg)*9.81;
		const double Moment=(W.Front.LoadN*(1.-W.FrontShare)-W.Rear.LoadN*W.FrontShare)*WheelDynamics::WheelbaseM;
		Test.Expect(R.V==0. && !R.Bike.bParked && FMath::Abs(W.PitchRad)<1.e-6 &&
			FMath::Abs(W.Front.LoadN+W.Rear.LoadN-Weight)<.01 && FMath::Abs(Moment)<.01,TEXT("level equilibrium"));
		R.Grade(.08);
		R.Run(60);
		R.Input={};
		R.Input.RearBrake=1.f;
		R.Run(120);
		Test.Expect(R.V==0. && R.Bike.bParked,TEXT("lost input braking during rollback"));
		R.Input={};
		R.Run(120);
		Test.Expect(R.V==0.,TEXT("park stays latched"));

		// Check the model boundary in both directions, then reset and
		// verify that no stored motion leaks into the next attempt.
		for (double Pitch : {-.72,.90})
		{
			R.Bike.Wheels.PitchRad=Pitch;
			Test.Expect(R.Bike.Step(0.,R.Input)==0. && W.bPitchFall && R.Bike.Balance.State.bFallen,
				TEXT("pitch limit latch"));
			R.Bike.Recover();
			Test.Expect(!W.bInitialized && !W.bPitchFall && !W.PitchRate && !W.RiderShift &&
				!R.Bike.Balance.State.bFallen && R.Bike.bParked,TEXT("pitch recovery"));
			R.Run(12);
		}
	}

	double Release(FChecks& Test, double Seconds, double Grip, float Shift)
	{
		FRig R(Test,30.);
		R.Bike.State.Gear=2;
		R.Bike.State.Rpm=9900.;
		R.Bike.State.Omega=9900.*UE_DOUBLE_PI/30.;
		R.Bike.Contact.RearGrip=R.Bike.Contact.FrontGrip=Grip;
		R.Input.RiderShift=Shift;
		R.Input.Throttle=R.Input.Clutch=1.f;
		for (int32 I=0;I<120;++I) R.Step(true);
		const double Rpm=R.Bike.State.Rpm;
		bool Released=false;
		double PeakNm=0., RearRpm=0., MinLoad=2000.;
		for (int32 I=1;I<=360;++I)
		{
			R.Input.Clutch=Seconds>0. ? FMath::Max(0.,1.-I*Dt/Seconds) : 0.;
			// Withdraw drive to exercise touchdown on a sustained lift.
			if (R.FrontGap>.15 || I>240) Released=true;
			if (Released) { R.Input.Clutch=1.f; R.Input.Throttle=0.f; }
			R.Step();
			PeakNm=FMath::Max(PeakNm,R.Bike.State.ClutchNm);
			RearRpm=FMath::Max(RearRpm,R.Bike.Wheels.Rear.Omega*30./UE_DOUBLE_PI);
			MinLoad=FMath::Min(MinLoad,R.Bike.Wheels.Front.LoadN);
		}
		Test.Expect(PeakNm>0. && PeakNm<=R.Bike.Settings.CapacityNm+.001,TEXT("clutch torque"));
		UE_LOG(LogTemp,Display,TEXT("Dynamics19 peakClutchNm=%.2f peakRearRpm=%.1f minFrontN=%.1f endFrontRpm=%.1f"),
			PeakNm,RearRpm,MinLoad,R.Bike.Wheels.Front.Omega*30./UE_DOUBLE_PI);
		Test.Expect(R.Bike.Wheels.Front.bContact && R.Bike.Wheels.Rear.bContact &&
			FMath::Abs(R.Bike.Wheels.PitchRad)<.02,TEXT("front landing"));
		UE_LOG(LogTemp,Display,TEXT("Dynamics19 clutchMs=%.0f grip=%.2f shift=%.0f rpm=%.0f maxSlip=%.3f liftMm=%.1f airMs=%.1f pitchDeg=%.2f"),
			Seconds*1000.,Grip,double(Shift),Rpm,R.Slip,R.FrontGap*1000.,R.FrontAir*Dt*1000.,R.Pitch*180./UE_DOUBLE_PI);
		return R.FrontGap;
	}

	void DriveGrip(FChecks& Test)
	{
		for (int32 Gear : {1,2})
		for (double Grip : {1.,.66})
		{
			const bool RollOn=Gear==1;
			FRig R(Test,RollOn ? 25. : 30.);
			const double Start=R.V;
			R.Bike.State.Gear=Gear;
			R.Bike.Contact.FrontGrip=R.Bike.Contact.RearGrip=Grip;
			R.Input.Clutch=1.f;
			for (int32 I=0;I<120;++I) R.Step(true);
			// Start with matching shafts for the roll-on, or an engine
			// below the limiter for a repeatable rapid clutch release.
			auto& State=R.Bike.State;
			State.Rpm=RollOn ? Start*MT07::RadPerMetre(Gear)*30./UE_DOUBLE_PI : 8000.;
			State.Omega=State.Rpm*UE_DOUBLE_PI/30.;
			int32 SpinSteps=0;
			R.Input.Throttle=1.f;
			for (int32 I=1;I<=240;++I)
			{
				R.Input.Clutch=RollOn ? 0.f : float(FMath::Max(0.,1.-I*Dt/.08));
				R.Step();
				SpinSteps+=R.Bike.Wheels.Rear.bSpinning;
			}
			UE_LOG(LogTemp,Display,TEXT("Dynamics19 drive gear=%d grip=%.2f maxSlip=%.4f spinSteps=%d liftMm=%.1f"),
				Gear,Grip,R.Slip,SpinSteps,1000.*R.FrontGap);
			Test.Expect(R.V>Start && R.Bike.Wheels.Front.bContact,TEXT("drive and settle"));
			if (Grip<1.)
				Test.Expect(R.FrontGap==0. && R.Slip>.30 && SpinSteps>120,TEXT("loose surface breakaway"));
			else if (RollOn)
				Test.Expect(R.FrontGap==0. && R.Slip<.10 && !SpinSteps,TEXT("dry roll-on without spin"));
			else
				Test.Expect(R.FrontGap>.04 && R.Slip<.60 && SpinSteps>0 && SpinSteps<120,
					TEXT("centered lift with transient spin"));
		}
	}

	void Braking(FChecks& Test, bool Stress)
	{
		FRig R(Test,45.);
		if (Stress)
		{
			R.Bike.Settings.FrontDecel=10.f;
			R.Bike.WheelSetup.HeightM=.70f;
			R.Bike.WheelSetup.Grip=1.3f;
			R.Input.RiderShift=1.f;
		}
		for (int32 I=0;I<120;++I) R.Step(true);
		R.Distance=0.;
		for (int32 I=1;I<=600;++I)
		{
			const float Brake=FMath::Min(1.f,I/30.f);
			R.Input.RearBrake=Stress ? 0.f : Brake;
			R.Input.FrontBrake=Stress && R.RearGap>.05 ? 0.f : Brake;
			R.Step();
		}
		UE_LOG(LogTemp,Display,TEXT("Dynamics19 braking stress=%d distanceM=%.3f endMps=%.5f rearMm=%.2f airMs=%.1f"),
			int32(Stress),R.Distance,R.V,R.RearGap*1000.,R.RearAir*1000.*Dt);
		Test.Expect(Stress ? R.RearGap>.005 && R.Bike.Wheels.Rear.bContact :
			R.V==0. && R.Distance>15. && R.Distance<40.,TEXT("braking or rear landing"));
	}
}

bool VerifyDynamics19()
{
	using namespace Dynamics19;
	FChecks Test;
	Equilibrium(Test);
	Slopes(Test);
	DriveGrip(Test);
	for (double Seconds : {1.20,.08,0.})
	{
		const double Dry=Release(Test,Seconds,1.,0.f);
		const double Loose=Release(Test,Seconds,.66,0.f);
		Test.Expect(Loose<.001 && (Seconds>.1 || Dry>.01),TEXT("dry versus loose traction"));
	}
	const double Back=Release(Test,.08,1.,-1.f);
	const double Forward=Release(Test,.08,1.,1.f);
	Test.Expect(Back>Forward+.05,TEXT("weight distribution"));
	Braking(Test,false);
	Braking(Test,true);
	UE_LOG(LogTemp,Display,TEXT("Dynamics19 steps=%d failures=%d"),Test.Steps,Test.Failures);
	return !Test.Failures;
}
#endif
