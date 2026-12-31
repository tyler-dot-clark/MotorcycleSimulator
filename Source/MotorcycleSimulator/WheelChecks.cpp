#include "ManualDrive.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace WheelChecks
{
	// Independent D01 factory fixtures. These check the software contract, not measured tire data.
	constexpr double Dt = 1. / 120., Mass = 265., Weight = Mass * 9.81, StaticFront = .48 * Weight;
	constexpr double SixtyMph = 60. * .44704, FirstRatio = (77./40.) * (37./13.) * (43./16.);
	constexpr float Dry = 1.05f, Slick = .35f;

	struct FBench
	{
		FManualDrive Bike;
		FRiderCommands Input;
		double Speed = 0.;
		int32 Steps = 0, Failures = 0;

		void Reset(double Mps = 0., float Grip = Dry)
		{
			Bike.bUseWheels = true;
			Bike.Reset();
			Bike.WheelSetup.Grip = Grip;
			Speed = Mps;
			Bike.Wheels.Front.Omega = Mps / .295;
			Bike.Wheels.Rear.Omega = Mps / .31;
			Input = {};
			Input.bValid = true;
		}

		void Expect(bool bOk, const TCHAR* Label)
		{
			if (bOk || ++Failures > 8) return;
			const auto& W = Bike.Wheels;
			UE_LOG(LogTemp, Error, TEXT("WheelTest %s step=%d speed=%.5f rad/s=%.5f,%.5f load=%.2f,%.2f slip=%.4f,%.4f rpm=%.1f"),
				Label, Steps, Speed, W.Front.Omega, W.Rear.Omega, W.Front.LoadN, W.Rear.LoadN,
				W.Front.Slip, W.Rear.Slip, Bike.State.Rpm);
		}

		void CheckEnd(const FWheelEnd& End, bool bSupported)
		{
			Expect(FMath::IsFinite(End.Omega) && End.Omega >= 0. && FMath::IsFinite(End.Angle) &&
				FMath::IsFinite(End.Slip) && FMath::IsFinite(End.CompressionM), TEXT("finite forward wheel"));
			const double Force = FMath::Sqrt(End.LongN * End.LongN + End.LateralN * End.LateralN);
			Expect(End.LoadN >= 0. && Force <= Bike.WheelSetup.Grip * End.LoadN + .1 &&
				End.Usage >= 0. && End.Usage <= 1.00001, TEXT("friction circle"));
			if (!bSupported || !End.bContact)
				Expect(!End.bContact && End.LoadN == 0. && Force == 0., TEXT("unsupported wheel force"));
		}

		void Tick()
		{
			Speed = Bike.Step(Speed, Input);
			++Steps;
			const auto& W = Bike.Wheels;
			const auto& S = Bike.State;
			Expect(FMath::IsFinite(Speed) && Speed >= 0. && FMath::IsFinite(W.AccelMps2) &&
				FMath::IsFinite(W.YawRate) && FMath::IsFinite(S.Rpm) && S.Rpm >= 0., TEXT("finite chassis"));
			CheckEnd(W.Front, Bike.Contact.Front);
			CheckEnd(W.Rear, Bike.Contact.Rear);
			const double Supported = Bike.Contact.Front || Bike.Contact.Rear ? Weight : 0.;
			Expect(FMath::Abs(W.Front.LoadN + W.Rear.LoadN - Supported) <= 1., TEXT("supported weight"));
			Expect(FMath::IsFinite(W.TireLossJ) && W.TireLossJ >= 0., TEXT("passive tires"));
			Expect(FMath::Abs(S.ClutchNm) <= S.CapacityNm + .001 && S.SlipJ >= 0., TEXT("passive clutch"));
			if (!S.Gear || !Input.bValid || Input.Clutch == 1.f)
				Expect(S.ClutchNm == 0. && !S.bLocked, TEXT("open clutch"));
			if (S.bLocked)
				Expect(FMath::Abs(S.Omega - W.Rear.Omega * S.Ratio) < .001, TEXT("rear shaft lock"));
		}

		void Hold(int32 Count) { for (int32 I = 0; I < Count; ++I) Tick(); }

		// Neutral disconnects the idle helper. Reconstruct kinetic energy without using model work counters.
		double KineticJ() const
		{
			return .5 * (Mass * Speed * Speed + .55 * FMath::Square(Bike.Wheels.Front.Omega)
				+ .75 * FMath::Square(Bike.Wheels.Rear.Omega));
		}

		double Stop(float Grip, float Front, float Rear)
		{
			Reset(SixtyMph, Grip);
			Input.FrontBrake = Front;
			Input.RearBrake = Rear;
			const auto& W = Bike.Wheels;
			double Distance = 0., PeakN = 0., PeakDive = 0.;
			bool bFrontLock = false, bRearLock = false;
			for (int32 I = 0; I < 6000 && Speed > 1.e-5; ++I)
			{
				const double Before = Speed, Energy = KineticJ();
				Tick();
				Expect(KineticJ() <= Energy + .001 && Bike.State.BrakeJ >= 0., TEXT("braking energy"));
				Expect((Bike.State.FrontNm > 0.) == (Front > 0.f) && (Bike.State.RearNm > 0.) == (Rear > 0.f),
					TEXT("independent brake channels"));
				Distance += .5 * (Before + Speed) * Dt;
				PeakN = FMath::Max(PeakN, W.Front.LoadN);
				PeakDive = FMath::Max(PeakDive, W.Front.CompressionM);
				bFrontLock |= W.Front.bLocked && Speed > 3. && W.Front.Slip < -.5;
				bRearLock |= W.Rear.bLocked && Speed > 3. && W.Rear.Slip < -.5;
			}
			Expect(Speed < 1.e-5 && PeakN > StaticFront + 50. && PeakDive > .001, TEXT("stop and dive"));
			if (Grip == Slick)
				Expect((!Front || bFrontLock) && (!Rear || bRearLock), TEXT("low grip brake lock"));
			Hold(240);
			Expect(Speed < 1.e-5 && KineticJ() < .001 && FMath::Abs(W.Front.LoadN - StaticFront) < 1. &&
				FMath::Abs(W.Front.CompressionM) < .001 && FMath::Abs(W.Rear.CompressionM) < .001, TEXT("rest and settle"));
			UE_LOG(LogTemp, Display, TEXT("WheelTest stop60 mu=%.2f front=%.0f rear=%.0f distanceM=%.3f peakFrontN=%.1f diveMm=%.1f lock=%d,%d"),
				Grip, Front, Rear, Distance, PeakN, 1000.*PeakDive, bFrontLock, bRearLock);
			return Distance;
		}

		void CheckStops()
		{
			const double Front = Stop(Dry, 1.f, 0.f);
			const double Rear = Stop(Dry, 0.f, 1.f);
			const double Both = Stop(Dry, 1.f, 1.f);
			const double SlickFront = Stop(Slick, 1.f, 0.f);
			const double SlickRear = Stop(Slick, 0.f, 1.f);
			const double SlickBoth = Stop(Slick, 1.f, 1.f);
			Expect(Both < Front && Front < Rear && SlickFront > Front && SlickRear > Rear &&
				SlickBoth < SlickFront && SlickBoth < SlickRear && SlickBoth > Both * 1.5, TEXT("brake ranking"));
			// Even at sustained peak grip, drag and rolling resistance cannot exceed their entry values.
			const double MaxDecel = (Slick + .015) * 9.81 + .5 * 1.225 * .48 * SixtyMph * SixtyMph / Mass;
			Expect(SlickBoth >= SixtyMph * SixtyMph / (2. * MaxDecel) - .1, TEXT("low grip stopping bound"));
		}

		void CheckSteadyBraking()
		{
			// Half front brake avoids saturation. Compare against ideal rolling after the transient.
			Reset(10.);
			Input.FrontBrake = .5f;
			Hold(120);
			const double Before = Speed;
			Hold(60);
			const double Decel = (Before - Speed) / (60. * Dt);
			const double EffectiveKg = Mass + .55 / (.295*.295) + .75 / (.31*.31);
			const double Expected = (277.*3.1 + .015*Weight + .5*1.225*.48*FMath::Square(.5*(Before+Speed))) / EffectiveKg;
			const double Transfer = Mass * Decel * .60 / 1.375;
			const auto& W = Bike.Wheels;
			Expect(FMath::Abs(Decel - Expected) < .05 * Expected, TEXT("rolling inertia and road load"));
			Expect(FMath::Abs(W.Front.LoadN - StaticFront - Transfer) < 40., TEXT("steady load transfer"));
			Expect(FMath::Abs(W.Front.CompressionM - Transfer/25000.) < .003 &&
				FMath::Abs(W.Rear.CompressionM + Transfer/35000.) < .003, TEXT("steady suspension deflection"));
			UE_LOG(LogTemp, Display, TEXT("WheelTest steady decel=%.4f reference=%.4f transferN=%.2f referenceN=%.2f deflectionMm=%.2f,%.2f"),
				Decel, Expected, W.Front.LoadN - StaticFront, Transfer, W.Front.CompressionM*1000., W.Rear.CompressionM*1000.);
		}

		void CheckSupport()
		{
			Reset();
			Hold(60);
			const auto& W = Bike.Wheels;
			Expect(Speed == 0. && FMath::Abs(W.Front.LoadN - StaticFront) < 1., TEXT("static load"));
			Reset(12.);
			Bike.Contact.YawDemand = .3;
			Bike.Contact.Front = false;
			Input.FrontBrake = 1.f;
			Hold(30);
			Expect(W.Rear.bContact && W.Front.Omega < W.Rear.Omega, TEXT("brake airborne front independently"));
			Bike.Contact.Front = true;
			Bike.Contact.Rear = false;
			Input.FrontBrake = 0.f;
			Input.RearBrake = 1.f;
			Hold(30);
			Expect(W.Front.bContact && W.Rear.Omega < W.Front.Omega, TEXT("brake airborne rear independently"));

			Reset();
			Bike.State.Gear = 1;
			Bike.Contact.Front = Bike.Contact.Rear = false;
			Input.Throttle = 1.f;
			Input.Clutch = .55f;
			Hold(90);
			Expect(Speed == 0. && W.Rear.Omega > 1. && W.Front.Omega == 0., TEXT("airborne drive cannot propel body"));
			Bike.Recover();
			Expect(!Bike.State.Gear && !W.Front.Omega && !W.Rear.Omega && !W.Front.Angle && !W.Rear.Angle &&
				!W.Front.Slip && !W.Rear.Slip && !W.YawRate, TEXT("wheel recovery"));
		}

		double Launch(float Grip)
		{
			Reset(0., Grip);
			Bike.State.Gear = 1;
			Input.Throttle = Input.Clutch = 1.f;
			Hold(36);
			Expect(Speed == 0. && Bike.State.Rpm > 2000., TEXT("open launch clutch"));
			const auto& W = Bike.Wheels;
			double MinFrontN = Weight, PeakSlip = 0.;
			bool bSpin = false;
			for (int32 I = 0; I < 180; ++I)
			{
				Input.Clutch = FMath::Max(0.f, 1.f - (I+1) / 60.f);
				Tick();
				MinFrontN = FMath::Min(MinFrontN, W.Front.LoadN);
				PeakSlip = FMath::Max(PeakSlip, W.Rear.Slip);
				bSpin |= W.Rear.bSpinning && W.Rear.Omega * .31 > Speed + 1.;
			}
			Expect(MinFrontN < StaticFront - 50. && Speed > .5 && Bike.State.bRunning, TEXT("drive shifts load rearward"));
			if (Grip == Slick) Expect(bSpin && PeakSlip > .2, TEXT("wheelspin under power"));
			UE_LOG(LogTemp, Display, TEXT("WheelTest launch mu=%.2f speedMps=%.3f minFrontN=%.1f peakSlip=%.3f spin=%d"),
				Grip, Speed, MinFrontN, PeakSlip, bSpin);
			return Speed;
		}

		void CheckDrive()
		{
			Reset();
			Bike.State.Gear = 1;
			Input.Throttle = .25f;
			Input.Clutch = .65f;
			Input.FrontBrake = 1.f;
			Hold(120);
			Expect(Speed == 0. && Bike.Wheels.Rear.Omega == 0. && Bike.State.BrakeJ == 0. &&
				Bike.Wheels.Front.LongN < 0. && Bike.Wheels.Rear.LongN > 0., TEXT("static front brake against clutch"));
			Input.FrontBrake = 0.f;
			Hold(36);
			Expect(Speed > .1, TEXT("release static hold"));
			const double DrySpeed = Launch(Dry);
			const double SlickSpeed = Launch(Slick);
			Expect(DrySpeed > SlickSpeed && Launch(Slick) == SlickSpeed, TEXT("traction and repeatability"));
			Reset(10.);
			auto& S = Bike.State;
			S.Gear = 1;
			S.Omega = Bike.Wheels.Rear.Omega * FirstRatio;
			S.Rpm = S.Omega * 30. / UE_DOUBLE_PI;
			Input.Throttle = .4f;
			Hold(90);
			Expect(S.bLocked && FMath::Abs(S.Omega / Bike.Wheels.Rear.Omega - FirstRatio) < .01 * FirstRatio,
				TEXT("stock reduction"));
			const double Driven = Speed;
			Input.Throttle = 0.f;
			Hold(30);
			Expect(Speed < Driven && S.ClutchNm < 0., TEXT("back drive"));
			Input.bValid = false;
			Input.Throttle = 1.f;
			Hold(12);
			Input.bValid = true;
			Tick();
			Expect(S.bNeedClutch && S.ClutchNm == 0., TEXT("lost input inhibits drive"));
		}

		void CheckCorner()
		{
			Reset(20., Slick);
			Bike.Contact.YawDemand = .5;
			Hold(12);
			const auto& W = Bike.Wheels;
			const double Coasting = W.YawRate;
			Expect(Coasting > .05 && Coasting <= Slick * 9.81 / Speed + .001 &&
				W.Front.LateralN > 0. && W.Rear.LateralN > 0., TEXT("limited yaw"));
			Bike.Contact.YawDemand = -.5;
			Hold(12);
			Expect(W.YawRate < -.05 && W.Front.LateralN < 0. && W.Rear.LateralN < 0., TEXT("opposite yaw"));
			Input.FrontBrake = Input.RearBrake = 1.f;
			Hold(36);
			Expect(FMath::Abs(W.YawRate) < Coasting, TEXT("combined grip reduces yaw"));
			UE_LOG(LogTemp, Display, TEXT("WheelTest corner mu=%.2f coastRadSec=%.4f brakingRadSec=%.4f"),
				Slick, Coasting, FMath::Abs(W.YawRate));
			Hold(36);
			Expect(W.Front.bLocked && W.Rear.bLocked &&
				FMath::Abs(W.Front.LongN) < .9 * Slick * W.Front.LoadN, TEXT("sliding below peak grip"));
			Input.FrontBrake = Input.RearBrake = 0.f;
			Hold(96);
			Expect(!W.Front.bLocked && !W.Rear.bLocked && FMath::Abs(W.Rear.Slip) < .01 &&
				FMath::Abs(W.Front.Slip) < .01 && W.YawRate < -.05, TEXT("wheel and turn recovery"));
		}

		void CheckRatiosAndLimits()
		{
			constexpr double Ratios[] = {37./13.,34./16.,31./19.,26./20.,24./22.,27./28.};
			for (int32 Gear=1; Gear<=6; ++Gear)
			{
				Reset(16.);
				auto& S = Bike.State;
				const double Ratio = (77./40.) * Ratios[Gear-1] * (43./16.);
				S.Gear = Gear;
				S.Omega = Bike.Wheels.Rear.Omega * Ratio;
				S.Rpm = S.Omega * 30./UE_DOUBLE_PI;
				Input.Throttle = .45f;
				Hold(60);
				Expect(S.bLocked && FMath::Abs(S.Omega/Bike.Wheels.Rear.Omega - Ratio) < .001,
					TEXT("wheel transmission ratio"));
				Input.FrontBrake = Input.RearBrake = 1.f;
				Tick();
				Expect(S.DriveNm > 0. && S.BrakeJ > 0. && S.FrontNm > 0. && S.RearNm > 0.,
					TEXT("simultaneous drive and brakes"));
			}
			Reset(5.);
			Bike.State.Gear = 2;
			Bike.Wheels.Rear.Omega = 85.;
			Input.Clutch = 1.f;
			const ERiderEvent Down[] = {ERiderEvent::Down};
			Speed = Bike.Step(Speed, Input, Down);
			Expect(Bike.State.Gear == 2 && Bike.State.Rejected == 1, TEXT("spinning rear downshift guard"));

			// Exercise opposite ends of all eight F2 wheel controls. No motor
			// torque reaches the wheels in neutral, even during loss of support.
			for (bool High : {false,true})
			{
				Reset(35.,High ? 1.5f : .2f);
				auto& P = Bike.WheelSetup;
				P.FrontFraction = High ? .6f : .4f;
				P.HeightM = High ? .85f : .4f;
				P.FrontInertia = High ? 1.5f : .3f;
				P.RearInertia = High ? 2.f : .4f;
				P.FrontSpring = High ? 50000.f : 15000.f;
				P.RearSpring = High ? 70000.f : 20000.f;
				P.DampingRatio = High ? 1.3f : .45f;
				double Previous = TNumericLimits<double>::Max();
				for (int32 I=0; I<3600; ++I)
				{
					Bike.Contact.Front = I % 101 > 7;
					Bike.Contact.Rear = I % 139 > 5;
					Bike.Contact.YawDemand = I%60 < 30 ? 1. : -1.;
					Input.FrontBrake = I%70 < 58 ? 1.f : 0.f;
					Input.RearBrake = I%80 < 65 ? 1.f : 0.f;
					Tick();
					const auto& W = Bike.Wheels;
					const double Energy = .5*(Mass*Speed*Speed + P.FrontInertia*FMath::Square(W.Front.Omega)
						+ P.RearInertia*FMath::Square(W.Rear.Omega));
					Expect(Energy <= Previous+.001 && W.TireLossJ >= -1.e-7, TEXT("passive limit sweep"));
					Previous = Energy;
				}
				Expect(Speed == 0., TEXT("complete stop under extreme tune"));
			}
			Bike.WheelSetup = {};
		}
	};
}

bool VerifyWheelDynamics()
{
	WheelChecks::FBench Bench;
	Bench.CheckSupport();
	Bench.CheckSteadyBraking();
	Bench.CheckStops();
	Bench.CheckDrive();
	Bench.CheckCorner();
	Bench.CheckRatiosAndLimits();
	UE_LOG(LogTemp, Display, TEXT("WheelTest steps=%d failures=%d"), Bench.Steps, Bench.Failures);
	return Bench.Failures == 0;
}
#endif
