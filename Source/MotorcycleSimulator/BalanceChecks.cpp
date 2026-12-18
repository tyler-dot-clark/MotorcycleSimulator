#include "ManualDrive.h"
#include "MT07Reference.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace BalanceChecks
{
	// These fixtures test signs, phase, stability and force bounds in software.
	// The pulse times and tolerances are regression targets, not motorcycle data.
	constexpr double Mph = .44704, Mass = 265., Degree = UE_DOUBLE_PI / 180.;

	struct FBench
	{
		int32 Steps = 0, Failures = 0;

		void Expect(bool bOk, const TCHAR* Label)
		{
			if (!bOk && ++Failures <= 8)
				UE_LOG(LogTemp, Error, TEXT("BalanceTest step=%d %s"), Steps, Label);
		}

		void Inspect(const FBalanceState& S, const FWheelState& W)
		{
			++Steps;
			for (double Value : {S.BarRad, S.BarRate, S.RollRad, S.RollRate, S.SideMps, S.YawRate,
				S.FrontSlipRad, S.RearSlipRad, S.RiderNm, S.AssistNm, S.SupportNm, S.TargetRollRad})
				Expect(FMath::IsFinite(Value), TEXT("non-finite steering, chassis or torque"));
			Expect(W.YawRate == S.YawRate, TEXT("movement consumes completed yaw rate"));
			for (const auto* End : {&W.Front, &W.Rear})
			{
				const double Force = FMath::Sqrt(FMath::Square(End->LongN) + FMath::Square(End->LateralN));
				Expect(Force <= End->BudgetN + .001 && End->Usage >= 0. && End->Usage <= 1.00001,
					TEXT("combined tire force exceeds available grip"));
				if (!End->bContact) Expect(Force == 0., TEXT("force on unsupported tire"));
			}
		}
	};

	// Constant forward speed and static loads isolate the lateral subsystem.
	struct FRig
	{
		FRiderBalance Model;
		FWheelSettings Setup;
		FWheelState Wheels;
		FRiderCommands Input;

		FRig()
		{
			Input.bValid = Input.bSteeringValid = true;
			Wheels.Front.bContact = Wheels.Rear.bContact = true;
			Wheels.Front.LoadN = Mass * 9.81 * .48;
			Wheels.Rear.LoadN = Mass * 9.81 * .52;
			Wheels.Front.BudgetN = Wheels.Front.LoadN * Setup.Grip;
			Wheels.Rear.BudgetN = Wheels.Rear.LoadN * Setup.Grip;
		}

		void Run(FBench& Test, double Speed, int32 Count = 1)
		{
			for (int32 I = 0; I < Count; ++I)
			{
				Model.Step(Speed, Mass, Setup, Wheels, Input);
				Test.Inspect(Model.State, Wheels);
			}
		}
	};

	void Pulse(FBench& Test, int32 SpeedMph)
	{
		FRig Right, Left;
		const auto& R = Right.Model.State;
		const auto& L = Left.Model.State;
		constexpr int32 Hold = 90, Release = 360;
		double EarlyBar = 0., EarlyTorque = 0., Roll = 0., Target = 0., Yaw = 0., PeakAid = 0.;
		int32 TorqueStep = 0, BarStep = 0, RollStep = 0, TurnStep = 0;
		for (int32 I = 1; I <= Hold + Release; ++I)
		{
			Right.Input.Steer = I <= Hold ? 1.f : 0.f;
			Left.Input.Steer = -Right.Input.Steer;
			Right.Run(Test, SpeedMph * Mph);
			Left.Run(Test, SpeedMph * Mph);
			Test.Expect(!R.bFallen && !L.bFallen, TEXT("assisted pulse fell"));
			for (double Sum : {R.BarRad + L.BarRad, R.RollRad + L.RollRad, R.YawRate + L.YawRate,
				R.SideMps + L.SideMps, R.RiderNm + L.RiderNm, R.AssistNm + L.AssistNm, R.SupportNm + L.SupportNm})
				Test.Expect(FMath::Abs(Sum) < 1.e-7, TEXT("left/right asymmetry"));
			const double Torque = R.RiderNm + R.AssistNm;
			if (I <= 18)
			{
				EarlyBar = SpeedMph == 5 ? FMath::Max(EarlyBar, R.BarRad) : FMath::Min(EarlyBar, R.BarRad);
				EarlyTorque = SpeedMph == 5 ? FMath::Max(EarlyTorque, Torque) : FMath::Min(EarlyTorque, Torque);
			}
			PeakAid = FMath::Max(PeakAid, FMath::Abs(R.SupportNm));
			if (!TorqueStep && Torque < 0.) TorqueStep = I;
			if (!BarStep && R.BarRad < -.005 * Degree) BarStep = I;
			if (!RollStep && R.RollRad > Degree) RollStep = I;
			if (!TurnStep && R.YawRate > .02) TurnStep = I;
			if (I == Hold)
			{
				Roll = R.RollRad;
				Target = R.TargetRollRad;
				Yaw = R.YawRate;
			}
		}
		if (SpeedMph == 5)
			Test.Expect(EarlyBar > Degree && TurnStep > 0, TEXT("walking speed direct steering"));
		else
			Test.Expect(TorqueStep > 0 && TorqueStep <= BarStep && BarStep <= 18 && BarStep < RollStep && BarStep < TurnStep,
				TEXT("countersteer before lean and turn"));
		Test.Expect(Roll > Degree && Yaw > .02, TEXT("sustained right roll and yaw"));
		Test.Expect(FMath::Abs(R.RollRad) < 2.*Degree && FMath::Abs(R.BarRad) < Degree &&
			FMath::Abs(R.YawRate) < .03 && FMath::Abs(R.SideMps) < .2, TEXT("upright recovery"));
		UE_LOG(LogTemp, Display, TEXT("BalanceTest +/-pulse mph=%d earlyNm=%.3f earlyBarDeg=%.4f torqueBarRollTurnSteps=%d,%d,%d,%d holdRollDeg=%.3f holdYawRadSec=%.4f peakSupportNm=%.2f releasedRollDeg=%.4f releasedYawRadSec=%.5f"),
			SpeedMph, EarlyTorque, EarlyBar/Degree, TorqueStep, BarStep, RollStep, TurnStep,
			Roll/Degree, Yaw, PeakAid, R.RollRad/Degree, R.YawRate);
		if (SpeedMph == 60)
		{
			FRig Tap;
			double PeakTarget = 0., PeakRoll = 0.;
			for (int32 I = 0; I < 12 + Release; ++I)
			{
				Tap.Input.Steer = I < 12 ? 1.f : 0.f;
				Tap.Run(Test, SpeedMph * Mph);
				PeakTarget = FMath::Max(PeakTarget, Tap.Model.State.TargetRollRad);
				PeakRoll = FMath::Max(PeakRoll, Tap.Model.State.RollRad);
			}
			Test.Expect(PeakTarget > 0. && PeakTarget < Target && PeakRoll > 0. && PeakRoll < Roll &&
				!Tap.Model.State.bFallen, TEXT("short tap demands less lean than hold"));
			UE_LOG(LogTemp, Display, TEXT("BalanceTest tap100ms mph=60 peakTargetDeg=%.3f heldTargetDeg=%.3f peakRollDeg=%.3f"),
				PeakTarget/Degree, Target/Degree, PeakRoll/Degree);
		}
	}

	void DirectionChange(FBench& Test)
	{
		double LastTap = 2.;
		for (int32 SpeedMph : {5, 30, 60})
		{
			const double V = SpeedMph*Mph;
			FRig Rig;
			const auto& S = Rig.Model.State;
			Rig.Input.Steer = 1.f;
			Rig.Run(Test,V,12);
			Test.Expect(S.Intent > 0. && S.Intent < LastTap, TEXT("speed should soften a tap"));
			LastTap = S.Intent;
			Rig.Run(Test,V,348);
			const double Held = S.Intent, First = S.RollRad;
			Test.Expect(Held > .999 && S.YawRate > .1, TEXT("full intent retained at speed"));
			Rig.Input.Steer = -1.f;
			Rig.Run(Test,V,360);
			Test.Expect(S.Intent < -.999 && S.YawRate < -.1 && S.RollRad < -Degree && !S.bFallen,
				TEXT("assisted reversal"));
			UE_LOG(LogTemp, Display, TEXT("BalanceTest reversal mph=%d tapIntent=%.4f heldIntent=%.5f leanDeg=%.3f->%.3f"),
				SpeedMph,LastTap,Held,First/Degree,S.RollRad/Degree);
			Rig.Input.bValid = false;
			Rig.Run(Test,V);
			Test.Expect(S.Intent == 0. && S.RiderNm == 0. && FMath::Abs(S.RollRad) > Degree, TEXT("lost control preserves motion"));
			Rig.Run(Test,V,359);
			Test.Expect(!S.bFallen && FMath::Abs(S.RollRad) < 2.*Degree && FMath::Abs(S.YawRate) < .03,
				TEXT("assisted recovery on lost input"));
		}
	}

	void Controls(FBench& Test)
	{
		FRig Park;
		Park.Input.Steer = 1.f;
		Park.Run(Test, 0., 120);
		const auto& S = Park.Model.State;
		Test.Expect(S.BarRad > Degree && S.YawRate == 0. && S.SideMps == 0. && S.RollRad == 0.,
			TEXT("stationary bars cannot move chassis"));
		Park.Input.bSteeringValid = false;
		Park.Run(Test, 0.);
		Test.Expect(S.Intent == 0. && S.RiderNm == 0., TEXT("invalid steering flush"));

		FRig Slow, Fast;
		Slow.Model.Setup.Response = Slow.Model.Setup.Centering = 2.f;
		Fast.Model.Setup.Response = Fast.Model.Setup.Centering = 10.f;
		for (float Angle : {-2.f, .5f, 1.f, 0.f})
		{
			for (auto* Rig : {&Slow, &Fast})
			{
				Rig->Input.bMeasuredBars = true;
				Rig->Input.BarDegrees = Angle;
				Rig->Input.Steer = -1.f;
				Rig->Run(Test, 30.*Mph);
				const auto& State = Rig->Model.State;
				Test.Expect(State.bMeasured && FMath::Abs(State.BarRad - Angle*Degree) < 1.e-7,
					TEXT("measured angle bypasses intent filters"));
			}
			Test.Expect(Slow.Model.State.RollRad == Fast.Model.State.RollRad &&
				Slow.Model.State.YawRate == Fast.Model.State.YawRate, TEXT("keyboard settings affect measured trace"));
		}
		Slow.Input.BarDegrees = 3.f;
		Slow.Input.bValid = false;
		Slow.Run(Test, 30.*Mph);
		Test.Expect(!Slow.Model.State.bMeasured && Slow.Model.State.Intent == 0., TEXT("lost measured sample"));

		for (float Sign : {-1.f, 1.f})
		{
			FRig Raw;
			Raw.Model.Setup.BalanceAssist = 0.f;
			Raw.Input.Steer = Sign;
			const auto& R = Raw.Model.State;
			for (int32 I = 0; I < 12; ++I)
			{
				Raw.Run(Test, 30.*Mph);
				Test.Expect(R.AssistNm == 0. && R.SupportNm == 0., TEXT("unassisted torque leakage"));
			}
			Test.Expect(Sign * R.RiderNm < 0. && Sign * R.BarRad < 0. && Sign * R.RollRad > 0.,
				TEXT("raw countersteer initiates opposite roll"));
			UE_LOG(LogTemp, Display, TEXT("BalanceTest raw100ms sign=%.0f torqueNm=%.3f barDeg=%.3f rollDeg=%.3f"),
				Sign, R.RiderNm, R.BarRad/Degree, R.RollRad/Degree);
		}
	}

	void Recovery(FBench& Test)
	{
		FRig Feet, Free;
		Feet.Model.State.RollRad = Free.Model.State.RollRad = 6.*Degree;
		Free.Model.Setup.BalanceAssist = 0.f;
		Feet.Run(Test, 0., 360);
		const auto& S = Free.Model.State;
		int32 FallStep = 0;
		while (!S.bFallen && FallStep < 360)
		{
			Free.Run(Test, 0.);
			++FallStep;
		}
		Test.Expect(!Feet.Model.State.bFallen && FMath::Abs(Feet.Model.State.RollRad) < Degree,
			TEXT("assisted rest recovery from six degrees"));
		Test.Expect(S.bFallen && FallStep > 1, TEXT("unassisted rest tip"));
		Free.Input.Steer = -1.f;
		Free.Run(Test, 0., 30);
		Test.Expect(S.bFallen && S.YawRate == 0. && S.SideMps == 0., TEXT("fall remains latched"));
		Free.Model.Reset();
		Test.Expect(!S.bFallen && S.RollRad == 0. && S.RollRate == 0. && S.Intent == 0. && S.BarRad == 0. &&
			S.BarRate == 0. && S.YawRate == 0. && S.SideMps == 0., TEXT("balance reset"));

		FRig Gap;
		Gap.Wheels = {};
		Gap.Input.Steer = 1.f;
		Gap.Run(Test, 5.*Mph, 12);
		Test.Expect(!Gap.Model.State.bFallen && Gap.Model.State.SupportNm == 0., TEXT("brief unsupported gap"));
		Gap.Run(Test, 5.*Mph, 13);
		Test.Expect(Gap.Model.State.bFallen, TEXT("sustained loss of both contact patches"));
		UE_LOG(LogTemp, Display, TEXT("BalanceTest rest6deg assistedFinalDeg=%.4f unassistedFallStep=%d unsupportedFall=%d"),
			Feet.Model.State.RollRad/Degree, FallStep, Gap.Model.State.bFallen);
	}

	// Reproduce the reported turn before varying only the selected brake. Compare
	// actual travel direction as well as yaw, since the chassis can slide sideways.
	void CornerPressure(FBench& Test, float Sign)
	{
		FManualDrive Entry;
		Entry.bUseBalance = Entry.bUseWheels = true;
		double V = 30.*Mph;
		Entry.State.Gear = 2;
		Entry.State.Omega = MT07::RadPerMetre(2)*V;
		Entry.State.Rpm = Entry.State.Omega*30./UE_DOUBLE_PI;
		Entry.Wheels.Front.Omega = V/WheelDynamics::FrontRadiusM;
		Entry.Wheels.Rear.Omega = V/MT07::RadiusM;
		FRiderCommands Input;
		Input.bValid = Input.bSteeringValid = true;
		Input.Steer = Sign;
		for (int32 I=0; I<300; ++I)
		{
			Input.Throttle = FMath::Clamp(.17f+float(30.*Mph-V)*.3f,0.f,.6f);
			V = Entry.Step(V,Input);
			Test.Inspect(Entry.Balance.State,Entry.Wheels);
		}
		Test.Expect(Sign*Entry.Balance.State.RollRad > 30.*Degree && FMath::Abs(V/Mph-30.) < 1.,TEXT("second gear corner entry"));
		Input.Throttle = 0.f;
		for (bool bFront : {true,false})
		{
			double Coast = 0.;
			for (float Pressure : {0.f,.25f,.5f,1.f})
			{
				auto Bike = Entry;
				const auto& S = Bike.Balance.State;
				double Speed = V, Heading = -FMath::Atan(S.SideMps/V), MinBar = 90.;
				for (int32 I=1; I<=60; ++I)
				{
					const float Level = FMath::Min(Pressure,I/54.f);
					Input.FrontBrake = bFront ? Level : 0.f;
					Input.RearBrake = bFront ? 0.f : Level;
					Speed = Bike.Step(Speed,Input);
					Test.Inspect(S,Bike.Wheels);
					Heading += S.YawRate*FEngineModel::StepSeconds;
					MinBar = FMath::Min(MinBar,Sign*S.BarRad/Degree);
					Test.Expect(Sign*S.TargetRollRad > 33.*Degree && !S.bFallen, TEXT("brake erased corner request"));
					if (Pressure <= .5f)
						Test.Expect(Sign*S.RollRad > 28.*Degree && Sign*S.YawRate > .2, TEXT("moderate brake interrupted turn"));
				}
				const double Course = Sign*(Heading+FMath::Atan(S.SideMps/FMath::Max(.01,Speed)))/Degree;
				if (!Pressure) Coast = Speed;
				else Test.Expect(Speed < Coast-.1,TEXT("brake must reduce speed relative to coast"));
				Test.Expect(MinBar > 0. && Course > 8.,TEXT("unexpected bar reversal or loss of travel direction"));
				if (Sign > 0.f)
					UE_LOG(LogTemp,Display,TEXT("BalanceTest pressure %s=%.2f mph=%.2f bar=%.2f minBar=%.2f roll=%.2f course=%.2f"),
						bFront ? TEXT("front") : TEXT("rear"),Pressure,Speed/Mph,S.BarRad/Degree,MinBar,S.RollRad/Degree,Course);
				// Ease off over the full-stroke release interval while holding the same line request.
				for (int32 I=1; I<=96; ++I)
				{
					const float Level = FMath::Max(0.f,Pressure-I/48.f);
					Input.FrontBrake = bFront ? Level : 0.f;
					Input.RearBrake = bFront ? 0.f : Level;
					Speed = Bike.Step(Speed,Input);
					Test.Inspect(S,Bike.Wheels);
					Test.Expect(!S.bFallen && Sign*S.RollRad > 24.*Degree && Sign*S.YawRate > .1,
						TEXT("turn interrupted while easing off"));
				}
				Test.Expect(!Bike.State.FrontNm && !Bike.State.RearNm && Sign*S.BarRad > 0.,
					TEXT("settled turn after pressure release"));
			}
		}
	}

	// Exercise the actual D01 longitudinal solve and weight transfer while leaned over.
	double BrakeInTurn(FBench& Test, float Grip)
	{
		FManualDrive Bike;
		Bike.bUseWheels = Bike.bUseBalance = true;
		Bike.WheelSetup.Grip = Grip;
		double Speed = 30.*Mph;
		Bike.Wheels.Front.Omega = Speed / .295;
		Bike.Wheels.Rear.Omega = Speed / .31;
		FRiderCommands Input;
		Input.bValid = Input.bSteeringValid = true;
		Input.Steer = .5f;
		const auto& S = Bike.Balance.State;
		auto Step = [&]()
		{
			Speed = Bike.Step(Speed, Input);
			Test.Inspect(S, Bike.Wheels);
		};
		for (int32 I = 0; I < 120; ++I) Step();
		const double EntrySpeed = Speed, EntryRoll = S.RollRad, EntryYaw = S.YawRate;
		Test.Expect(EntryRoll > Degree && EntryYaw > .01 && !S.bFallen, TEXT("brake test corner entry"));
		Input.FrontBrake = Input.RearBrake = 1.f;
		double PeakFrontN = 0.;
		bool bBothLocked = false;
		for (int32 I = 0; I < 30; ++I)
		{
			Step();
			PeakFrontN = FMath::Max(PeakFrontN, Bike.Wheels.Front.LoadN);
			bBothLocked |= Bike.Wheels.Front.bLocked && Bike.Wheels.Rear.bLocked;
		}
		Test.Expect(Speed < EntrySpeed && Speed > 0. && PeakFrontN > .5*Mass*9.81, TEXT("braking with load transfer"));
		if (Grip < .4f) Test.Expect(bBothLocked && FMath::Abs(Bike.Wheels.Front.LateralN) < .1 &&
			FMath::Abs(Bike.Wheels.Rear.LateralN) < .1, TEXT("locked tires consume lateral budget"));
		UE_LOG(LogTemp, Display, TEXT("BalanceTest brake250ms mu=%.2f speedLossMps=%.3f peakFrontN=%.1f entryRollDeg=%.2f yawRadSec=%.4f->%.4f bothLocked=%d"),
			Grip, EntrySpeed-Speed, PeakFrontN, EntryRoll/Degree, EntryYaw, S.YawRate, bBothLocked);
		return EntrySpeed - Speed;
	}
}

bool VerifyBalanceDynamics()
{
	using namespace BalanceChecks;
	FBench Test;
	for (int32 SpeedMph : {5, 30, 60}) Pulse(Test, SpeedMph);
	DirectionChange(Test);
	Controls(Test);
	Recovery(Test);
	CornerPressure(Test,1.f);
	CornerPressure(Test,-1.f);
	const double Dry = BrakeInTurn(Test, 1.05f);
	const double Slick = BrakeInTurn(Test, .35f);
	Test.Expect(Dry > Slick, TEXT("grip-dependent braking while turning"));
	UE_LOG(LogTemp, Display, TEXT("BalanceTest steps=%d failures=%d"), Test.Steps, Test.Failures);
	return Test.Failures == 0;
}
#endif
