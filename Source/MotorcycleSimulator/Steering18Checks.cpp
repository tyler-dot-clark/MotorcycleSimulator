#include "ManualDrive.h"
#include "MT07Reference.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace Steering18Checks
{
	constexpr double Mph = .44704, Mass = 265., Deg = UE_DOUBLE_PI / 180.;

	struct FCheck
	{
		int32 Samples = 0, Failures = 0;

		void Require(bool bOk, const TCHAR* Why)
		{
			if (!bOk && ++Failures <= 8)
				UE_LOG(LogTemp, Error, TEXT("Steering18 sample=%d %s"), Samples, Why);
		}

		void Inspect(const FBalanceState& S, const FWheelState& W)
		{
			++Samples;
			Require(W.bRoadModel && !S.bFallen && FMath::Abs(S.TrailNm)<=15. &&
				FMath::Abs(S.BarRad)<=35.*Deg+.00001 && FMath::IsFinite(S.RollRad) &&
				FMath::IsFinite(S.YawRate), TEXT("unstable or inactive road model"));
			for (const auto* End : {&W.Front,&W.Rear})
				Require(FMath::Square(End->LongUsedN())+End->LateralN*End->LateralN <=
					End->BudgetN*End->BudgetN+.001, TEXT("combined grip bound"));
		}
	};

	// Fixed speed, static loads. Isolate tire memory and steering-axis response.
	struct FRig
	{
		FWheelState W;
		FWheelSettings Setup;
		FRiderBalance Rider;
		FRiderCommands Input;

		FRig()
		{
			Input.bValid = Input.bSteeringValid = W.bRoadModel = true;
			W.Front.bContact = W.Rear.bContact = true;
			W.Front.LoadN = Mass*9.81*Setup.FrontFraction;
			W.Rear.LoadN = Mass*9.81-W.Front.LoadN;
			W.Front.BudgetN = W.Front.LoadN*Setup.Grip;
			W.Rear.BudgetN = W.Rear.LoadN*Setup.Grip;
		}

		void Step(FCheck& Test, double V)
		{
			Rider.Step(V,Mass,Setup,W,Input);
			Test.Inspect(Rider.State,W);
		}
	};

	void Pulse(FCheck& Test, int32 SpeedMph)
	{
		FRig Left,Right;
		const auto& S = Right.Rider.State;
		const auto& L = Left.Rider.State;
		double EarlyBar = 0., PeakTrail = 0., HeldRoll = 0., HeldYaw = 0.;
		for (int32 Step=0; Step<600; ++Step)
		{
			Right.Input.Steer = Step<240 ? 1.f : 0.f;
			Left.Input.Steer = -Right.Input.Steer;
			Right.Step(Test,SpeedMph*Mph);
			Left.Step(Test,SpeedMph*Mph);
			Test.Require(FMath::Abs(S.TrailNm+L.TrailNm)<1.e-6 && FMath::Abs(S.RollRad+L.RollRad)<1.e-6 &&
				FMath::Abs(S.YawRate+L.YawRate)<1.e-6, TEXT("asymmetric road steering"));
			if (Step==11) EarlyBar = S.BarRad/Deg;
			PeakTrail = FMath::Max(PeakTrail,FMath::Abs(S.TrailNm));
			if (Step==239)
			{
				HeldRoll = S.RollRad/Deg;
				HeldYaw = S.YawRate;
			}
		}
		Test.Require((SpeedMph==5 ? EarlyBar>0. : EarlyBar<0.) && PeakTrail>.05 &&
			HeldRoll>2. && HeldYaw>.05, TEXT("steering entry and hold"));
		Test.Require(FMath::Abs(S.BarRad)<Deg && FMath::Abs(S.RollRad)<2.*Deg &&
			FMath::Abs(S.YawRate)<.03, TEXT("release recovery"));
		UE_LOG(LogTemp,Display,TEXT("Steering18 pulse mph=%d bar100msDeg=%.3f trailPeakNm=%.3f holdRollDeg=%.3f holdYaw=%.3f releasedRollDeg=%.4f"),
			SpeedMph,EarlyBar,PeakTrail,HeldRoll,HeldYaw,S.RollRad/Deg);
	}

	void Angle(FCheck& Test)
	{
		FRig Slow,Fast,Short;
		Short.Rider.Setup.RelaxationM = .03f;
		for (FRig* Rig : {&Slow,&Fast,&Short})
		{
			Rig->Input.BarDegrees = 1.f;
			Rig->Input.bMeasuredBars = true;
			Rig->Input.Steer = -1.f;
			Rig->Step(Test,Rig==&Fast ? 60.*Mph : 30.*Mph);
			const auto& S = Rig->Rider.State;
			Test.Require(S.bMeasured && FMath::Abs(S.BarRad-Deg)<1.e-8 && S.AssistNm==0. &&
				S.RiderNm==0. && S.TrailNm<0., TEXT("measured bars bypass torque"));
		}
		const double Initial = Slow.W.Front.LateralN;
		Test.Require(Initial>0. && Initial<Fast.W.Front.LateralN &&
			Initial<Short.W.Front.LateralN, TEXT("length and speed dependent relaxation"));
		UE_LOG(LogTemp,Display,TEXT("Steering18 angle1deg firstStepN 30mph=%.3f 60mph=%.3f short30mph=%.3f"),
			Initial,Fast.W.Front.LateralN,Short.W.Front.LateralN);

		auto& End = Slow.W.Front;
		End.LongN = -End.BudgetN;
		Slow.Step(Test,30.*Mph);
		Test.Require(End.LateralN==0., TEXT("stale force after full brake saturation"));
		End = {};
		Slow.Step(Test,30.*Mph);
		const auto& S = Slow.Rider.State;
		Test.Require(S.FrontSlipRad==0. && S.TrailNm==0. && End.LateralN==0., TEXT("contact memory after lift"));
		Slow.Input.bSteeringValid = false;
		Slow.Step(Test,30.*Mph);
		Test.Require(!S.bMeasured && S.Intent==0., TEXT("stale measured bar input"));
	}

	void Pressure(FCheck& Test, bool bFront, bool Coupled=false)
	{
		FManualDrive Bike;
		Bike.bCoupled=Coupled;
		Bike.bUseBalance = Bike.bUseWheels = Bike.bRoadModel = true;
		double V = 30.*Mph;
		Bike.Wheels.Front.Omega = V/WheelDynamics::FrontRadiusM;
		Bike.Wheels.Rear.Omega = V/MT07::RadiusM;
		FRiderCommands Input;
		Input.bValid = Input.bSteeringValid = true;
		Input.Steer = .72f;
		const auto& S = Bike.Balance.State;
		double Initial = 0., MinBar = 35., MinLean = 55., Heading = 0.;
		// Neutral roll isolates each service brake. Ramp, sustain and taper.
		for (int32 I=-240; I<180; ++I)
		{
			if (I==0) Initial = V;
			const float Level = FMath::Clamp(FMath::Min(I,150-I)/60.f,0.f,.45f);
			Input.FrontBrake = bFront ? Level : 0.f;
			Input.RearBrake = bFront ? 0.f : Level;
			V = Bike.Step(V,Input);
			Test.Inspect(S,Bike.Wheels);
			if (I<0) continue;
			Heading += S.YawRate*FEngineModel::StepSeconds;
			MinBar = FMath::Min(MinBar,S.BarRad/Deg);
			MinLean = FMath::Min(MinLean,S.RollRad/Deg);
		}
		Test.Require(Initial-V>.8 && MinBar>0. && MinLean>16. && Heading>20.*Deg &&
			S.YawRate>.1, TEXT("trail brake interrupted turn"));
		UE_LOG(LogTemp,Display,TEXT("%s sustained %s mph=%.2f->%.2f minBarDeg=%.3f minLeanDeg=%.2f headingDeg=%.2f"),
			Coupled ? TEXT("Steering19") : TEXT("Steering18"), bFront ? TEXT("front") : TEXT("rear"),Initial/Mph,V/Mph,MinBar,MinLean,Heading/Deg);
	}
}

bool VerifyTrail19()
{
	Steering18Checks::FCheck Test;
	Steering18Checks::Pressure(Test,true,true);
	Steering18Checks::Pressure(Test,false,true);
	return Test.Failures==0;
}

bool VerifySteering18()
{
	using namespace Steering18Checks;
	FCheck Test;
	for (int32 SpeedMph : {5,30,60}) Pulse(Test,SpeedMph);
	Angle(Test);
	Pressure(Test,true);
	Pressure(Test,false);
	UE_LOG(LogTemp,Display,TEXT("Steering18 samples=%d failures=%d"),Test.Samples,Test.Failures);
	return Test.Failures==0;
}
#endif
