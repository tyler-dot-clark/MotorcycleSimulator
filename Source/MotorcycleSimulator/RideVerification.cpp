#include "PracticeGameMode.h"
#include "FireTower.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineBench.h"
#include "EngineUtils.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "PracticeLot.h"
#include "RiderController.h"
#include "UnrealClient.h"

namespace
{
	// Exercise all reductions beyond the length of the lot, independent of rendering and input sampling.
	bool CheckMT07Drive()
	{
		FMT07Drive Drive;
		constexpr double Ratios[] = {2.846154, 2.125, 1.631579, 1.3, 1.090909, .964286};
		FEngineModel Idle;
		for (int32 I = 0; I < 600; ++I)
		{
			Idle.Step(0.,0.);
			if (Drive.Step(0.f,0.f,0.f,0.f,9.f,63.f) != 0.f ||
				FMath::Abs(Drive.GetRpm() - Idle.Read().Rpm) > .001) return false;
		}
		Drive.Reset();
		int32 LockedMask = 0;
		float Speed = 0.f;
		double WorstError = 0.;
		float Top = 0.f;
		int32 LastGear = 1;
		for (int32 Step = 0; Step < 90 * 120; ++Step)
		{
			const bool bBrake = Step >= 60 * 120;
			const float Before = Speed;
			Speed = Drive.Step(Speed, 1.f, bBrake ? 9.4f : 0.f, 0.f, 9.f, 63.f);
			const int32 Gear = Drive.GetGear();
			Top = FMath::Max(Speed, Top);
			if (Gear < 1 || Gear > 6 || FMath::Abs(Gear - LastGear) > 1 || !FMath::IsFinite(Speed)
				|| Speed < 0.f || (bBrake && Speed > Before) || FMath::Abs(Speed - Before) > .2f) return false;
			LastGear = Gear;
			if (!Drive.IsShifting() && Drive.GetRpm() > 3000.f)
			{
				const double Expected = Speed * 60. / (2. * UE_DOUBLE_PI * .31) * 1.925 * 2.6875 * Ratios[Gear-1];
				WorstError = FMath::Max(WorstError, FMath::Abs(Drive.GetRpm() / Expected - 1.));
				LockedMask |= 1 << (Gear - 1);
			}
		}
		UE_LOG(LogTemp, Display, TEXT("RideTest model lockedMask=%d worstRatioError=%.8f maxMph=%.2f stoppedMps=%.3f gear=%d"),
			LockedMask, WorstError, Top * 3.6 * RideUnits::MphPerKmh, Speed, LastGear);
		return LockedMask == 63 && WorstError < .01 && Speed == 0.f && LastGear == 1 && FMath::Abs(Drive.GetRpm() - 1350.f) <= 67.5f;
	}

	// Compare the same input at fixed road speeds, independent of the lot and engine.
	bool CheckAssistedSteering()
	{
		constexpr double Dt = FEngineModel::StepSeconds;
		constexpr double Limit = 48. * UE_DOUBLE_PI / 180.;
		double PreviousYaw = 0.;
		int32 PreviousRise = 0;
		for (const int32 Mph : {5, 30, 60})
		{
			const double Speed = Mph * .44704;
			FAssistedSteering Right, Left;
			double Yaw = 0.;
			int32 Rise = 0, Return = 0;
			double Samples[120];
			for (int32 I = 0; I < 120; ++I)
			{
				Yaw = Right.Step(1., Speed, 6., Limit);
				if (Left.Step(-1., Speed, 6., Limit) != -Yaw || Yaw < 0. || Yaw > Limit) return false;
				Samples[I] = Right.GetTravel();
			}
			const double Lock = Right.GetTravel();
			for (double Sample : Samples) if (Sample < Lock * .95) ++Rise;
			++Rise;
			double Last = Lock;
			for (int32 I = 1; I <= 120; ++I)
			{
				Right.Step(0., Speed, 6., Limit);
				const double Value = Right.GetTravel();
				if (Value > Last || Value < 0. || (I == 1 && Value < .98 * Lock)) return false;
				if (!Return && Value <= .050001 * Lock) Return = I;
				Last = Value;
			}
			UE_LOG(LogTemp, Display, TEXT("RideTest steering mph=%d bars=%.4f yawDegSec=%.3f radiusM=%.3f rise95=%.4f return95=%.4f"),
				Mph, Lock, FMath::RadiansToDegrees(Yaw), Speed / Yaw, Rise * Dt, Return * Dt);
			if (Last != 0. || Return < 30 || Return > 32 || Rise <= PreviousRise
				|| (Mph == 5 && FMath::Abs(Speed / Yaw - 4.8) > .01)
				|| (Mph == 30 && (FMath::Abs(Lock - .4541) > .001 || FMath::Abs(Speed / Yaw - 35.26) > .05))
				|| (Mph == 60 && (FMath::Abs(Lock - .2105) > .001 || FMath::Abs(Speed / Yaw - 152.11) > .05 || Yaw >= PreviousYaw))) return false;
			PreviousRise = Rise;
			PreviousYaw = Yaw;
		}

		FAssistedSteering Tap;
		Tap.Step(1., 3., 6., Limit);
		const float Start = Tap.GetTravel();
		Tap.Step(0., 3., 6., Limit);
		if (Start <= 0.f || Tap.GetTravel() >= Start) return false;
		for (int32 I = 0; I < 120; ++I) Tap.Step(-.5, 3., 6., Limit);
		if (Tap.GetTravel() != -.5f) return false;
		Tap.Reset();
		return Tap.GetTravel() == 0.f && Tap.Step(0., 3., 6., Limit) == 0.;
	}

	// Standalone, opt-in test. Observe after pawn movement, inject keys for the following tick.
	struct FRideVerification
	{
		enum class EPhase { Settle, Views, Rest, Straight, BrakeLaunch, Brake, Reset, Course, Rolling, FullLock, Center, FastStop, Flush };
		EPhase Phase = EPhase::Settle;
		bool bViews = false;
		bool bDone = false;
		int32 Run = 0;
		int32 Resets = 0;
		int32 Turn = 0;
		int32 Failures = 0;
		double Time = 0;
		double Peak = 0;
		double Distance = 0;
		double First15 = 0;
		double First60Mph = 0;
		double PeakRpm = 0;
		int32 HighestGear = 1;
		bool bHitWall = false;
		double FlushSpeed = 0;
		double BrakeAt = 0;
		double StopAt = 0;
		double MinSpeed = 0;
		double MaxLean = 0;
		double MinLean = 0;
		double MaxRoll = 0;
		double MaxOffset = 0;
		double Below = 0;
		double PreviousYaw = 0;
		double PeakYawRate = 0;
		double Radius = 0;
		double LastTravel = 0.;
		FVector PreviousPosition = FVector::ZeroVector;
		bool bTurning = false;
		bool bThrottle = false;
		bool bRecovery = false;
		const FVector Start{-5000, -1200, 96};

		void Check(bool bOk, const TCHAR* What)
		{
			if (!bOk && ++Failures <= 8)
			{
				UE_LOG(LogTemp, Error, TEXT("RideTest FAIL %s phase=%d t=%.3f"), What, int32(Phase), Time);
			}
		}

		void Finish()
		{
			bDone = true;
			UE_LOG(LogTemp, Display, TEXT("RideTest %s failures=%d resets=%d"), Failures ? TEXT("FAILED") : TEXT("PASSED"), Failures, Resets);
			FPlatformMisc::RequestExitWithStatus(false, Failures ? 1 : 0);
		}

		void Next(EPhase NewPhase)
		{
			Time = Peak = Distance = First15 = MaxOffset = Below = MaxLean = MinLean = MaxRoll = 0.;
			Phase = NewPhase;
		}

		void Tick(UWorld* World, float Dt)
		{
			if (bDone) return;
			Time += Dt;
			auto* PC = Cast<ARiderController>(World->GetFirstPlayerController());
			auto* Bike = PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
			if (!Bike || Time > 50 || Failures > 8)
			{
				Check(false, TEXT("missing possession, timeout or repeated failure"));
				Finish();
				return;
			}

			auto Key = [PC](FKey K, bool bDown)
			{
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(K, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f));
			};
			auto Reset = [&]()
			{
				Key(EKeys::W, false);
				Key(EKeys::S, false);
				Key(EKeys::SpaceBar, false);
				Key(EKeys::A, false);
				Key(EKeys::D, false);
				Key(EKeys::R, true);
				++Resets;
				Next(EPhase::Reset);
			};

			const auto& Ride = Bike->GetRide();
			const auto& Input = Ride.GetCommands();
			const bool bMT07 = Ride.IsMT07();
			const int32 Gear = Ride.GetGear();
			const double Rpm = Ride.GetRpm();
			const double Speed = Ride.GetSpeedKmh();
			const FVector P = Bike->GetActorLocation();
			const double Lean = Ride.GetLeanDegrees();
			Peak = FMath::Max(Peak, Speed);
			MaxLean = FMath::Max(MaxLean, Lean);
			MinLean = FMath::Min(MinLean, Lean);
			MaxRoll = FMath::Max(MaxRoll, FMath::Abs(Bike->GetActorRotation().Roll));
			MaxOffset = FMath::Max(MaxOffset, FMath::Abs(P.Y - Start.Y));
			Check(!P.ContainsNaN() && FMath::IsFinite(Speed) && Speed >= 0 && FMath::Abs(Lean) <= 18.01, TEXT("invalid motion"));
			if (bMT07)
			{
				Check(Gear >= 1 && Gear <= 6 && FMath::IsFinite(Rpm) && Rpm >= 0. && Rpm <= 10100., TEXT("invalid driveline"));
			}

			switch (Phase)
			{
			case EPhase::Settle:
				if (Time >= 2)
				{
					int32 Bikes = 0, Lots = 0;
					for (TActorIterator<AMotorcyclePawn> It(World); It; ++It) ++Bikes;
					for (TActorIterator<APracticeLot> It(World); It; ++It) ++Lots;
					const auto* Camera = Bike->FindComponentByClass<UCameraComponent>();
					UE_LOG(LogTemp, Display, TEXT("RideTest map=%s bikes=%d lots=%d pawn=%s position=%s dt=%.6f"),
						*World->GetMapName(), Bikes, Lots, *Bike->GetName(), *P.ToString(), Dt);
					Check(World->GetMapName() == TEXT("PracticeLot") && Bikes == 1 && Lots == 1 && P.Equals(Start, 1), TEXT("map, actors or spawn"));
					Check(Camera && Camera->IsActive() && PC->GetViewTarget() == Bike && !PC->IsAwaitingNeutral(), TEXT("camera or input unavailable"));
					Check(bMT07 == !FParse::Param(FCommandLine::Get(), TEXT("LegacyRide")), TEXT("wrong ride model"));
					UE_LOG(LogTemp, Display, TEXT("RideTest mt07=%d idleRpm=%.1f gear=%d"), bMT07, Rpm, Gear);
					if (bMT07)
					{
						Check(Gear == 1 && FMath::Abs(Rpm - 1350.) <= 67.5, TEXT("launch state"));
						Check(CheckAssistedSteering(), TEXT("speed scaling, centering and tap response"));
						Check(CheckMT07Drive(), TEXT("six reductions, downshift and brake override"));
						// Lost throttle before a simulation tick must never move the parked bike.
						if (!bViews)
						{
							Key(EKeys::W, true);
							PC->FlushPressedKeys();
						}
					}
					if (bViews) FScreenshotRequest::RequestScreenshot(TEXT("HelmetCenter"), false, true);
					Next(bViews ? EPhase::Views : EPhase::Rest);
				}
				break;
			case EPhase::Views:
				if (Run == 0 && Time > .3)
				{
					Key(EKeys::Left, true);
					++Run;
				}
				else if (Run == 1 && Time > 1.3)
				{
					Check(Input.LookYaw < -.95f, TEXT("left look"));
					FScreenshotRequest::RequestScreenshot(TEXT("HelmetLeft"), false, true);
					Key(EKeys::Left, false);
					Key(EKeys::Right, true);
					++Run;
				}
				else if (Run == 2 && Time > 2.3)
				{
					Check(Input.LookYaw > .95f, TEXT("right look"));
					FScreenshotRequest::RequestScreenshot(TEXT("HelmetRight"), false, true);
					++Run;
				}
				else if (Run == 3 && Time > 2.6)
				{
					Key(EKeys::Right, false);
					Key(EKeys::W, true);
					++Run;
				}
				else if (Run == 4 && Time > 5.6)
				{
					Check(bMT07 ? Speed > 55 && Speed < 100 && Rpm > 4000 : Speed > 36 && Speed < 40, TEXT("rendered throttle"));
					UE_LOG(LogTemp, Display, TEXT("RideTest moving screenshot speedKmh=%.2f mph=%d gear=%d rpm=%.1f"),
						Speed, Ride.GetDisplaySpeedMph(), Gear, Rpm);
					FScreenshotRequest::RequestScreenshot(TEXT("HelmetMoving"), false, true);
					++Run;
				}
				else if (Run == 5 && Time > 5.9)
				{
					Key(EKeys::W, false);
					Key(EKeys::R, true);
					PC->GetHUD()->bShowHUD = false;
					++Run;
				}
				else if (Run == 6 && Time > 6.1)
				{
					Key(EKeys::R, false);
					Key(EKeys::V, true);
					Key(EKeys::V, false);
					++Run;
				}
				else if (Run == 7 && Time > 6.7)
				{
					Check(Bike->IsInspecting() && Speed == 0., TEXT("side view"));
					FScreenshotRequest::RequestScreenshot(TEXT("BikeProfile"), false, true);
					++Run;
				}
				else if (Run == 8 && Time > 7.)
				{
					Key(EKeys::V, true);
					Key(EKeys::V, false);
					++Run;
				}
				else if (Run == 9 && Time > 7.6)
				{
					FScreenshotRequest::RequestScreenshot(TEXT("BikeFront"), false, true);
					++Run;
				}
				else if (Run == 10 && Time > 7.9)
				{
					Key(EKeys::V, true);
					Key(EKeys::V, false);
					++Run;
				}
				else if (Run == 11 && Time > 8.5)
				{
					FScreenshotRequest::RequestScreenshot(TEXT("BikeRear"), false, true);
					++Run;
				}
				else if (Time > 8.9)
				{
					Key(EKeys::V, true);
					Key(EKeys::V, false);
					Check(!Bike->IsInspecting(), TEXT("return to helmet"));
					Finish();
				}
				break;
			case EPhase::Rest:
				// A key held across an input flush must be released before the next intentional press.
				if (bMT07 && Time >= .25 && Time - Dt < .25) Key(EKeys::W, false);
				if (bMT07 && Time >= .5 && Time - Dt < .5)
				{
					Check(PC->Events.NeedsArm(), TEXT("flush inhibits until explicit start"));
					Key(EKeys::I, true);
					Key(EKeys::I, false);
				}
				if (Time >= 1.) Check(!PC->IsAwaitingNeutral(), TEXT("rearm after release"));
				if (bMT07) Check(Input.Throttle == 0.f && Speed == 0. && Gear == 1 && FMath::Abs(Rpm - 1350.) <= 67.5, TEXT("parked idle"));
				Distance = FMath::Max(Distance, FVector::Dist(P, Start));
				if (Time >= 30.)
				{
					UE_LOG(LogTemp, Display, TEXT("RideTest rest displacementCm=%.3f peakKmh=%.3f rollDeg=%.3f"), Distance, Peak, MaxRoll);
					Check(Distance < 25 && Peak < .72 && MaxRoll < 3, TEXT("rest stability"));
					Key(EKeys::W, true);
					Next(EPhase::Straight);
				}
				break;
			case EPhase::Straight:
				if (Time > .5) Check(Input.Throttle > .95f, TEXT("W throttle"));
				if (bMT07)
				{
					bHitWall |= Ride.IsBlocked();
					if (bHitWall) Check(Ride.IsBlocked() && Speed == 0. && Gear == 1 && Rpm == 1350.,
						TEXT("held throttle after wall impact"));
				}
				if (!First15 && Speed >= 15) First15 = Time;
				if (bMT07 && !Ride.IsBlocked())
				{
					if (!First60Mph && Speed >= 60. * 1.609344) First60Mph = Time;
					PeakRpm = FMath::Max(PeakRpm, Rpm);
					if (Gear != HighestGear)
					{
						Check(Gear == HighestGear + 1, TEXT("upshift sequence"));
						UE_LOG(LogTemp, Display, TEXT("RideTest shift gear=%d t=%.3f speedKmh=%.2f rpm=%.1f"), Gear, Time, Speed, Rpm);
						HighestGear = Gear;
					}
				}
				if (Time > 11.)
				{
					UE_LOG(LogTemp, Display, TEXT("RideTest straight to15=%.3fs peakKmh=%.3f lateralCm=%.3f wallX=%.2f blocked=%d"), First15, Peak, MaxOffset, P.X, Ride.IsBlocked());
					if (bMT07)
					{
						UE_LOG(LogTemp, Display, TEXT("RideTest to60Mph=%.3fs peakRpm=%.1f highestGear=%d"), First60Mph, PeakRpm, HighestGear);
						Check(First15 > 0. && First15 <= 1. && First60Mph > First15 && First60Mph <= 6.
							&& Peak >= 100. && Peak <= 160. && MaxOffset < 200., TEXT("MT-07 straight"));
						Check(PeakRpm >= 8500. && HighestGear >= 3, TEXT("MT-07 upshifts"));
					}
					else Check(First15 > 0 && First15 <= 1.35 && Peak >= 49 && Peak <= 50.5 && MaxOffset < 200, TEXT("straight"));
					Check(Ride.IsBlocked() && Speed == 0 && P.X > 5800 && P.X < 6000, TEXT("wall collision"));
					Reset();
				}
				break;
			case EPhase::Reset:
				if (Time > .12) Key(EKeys::R, false);
				if (Time >= .3)
				{
					int32 Count = 0;
					for (TActorIterator<AMotorcyclePawn> It(World); It; ++It) ++Count;
					Check(Count == 1 && P.Equals(Start, .1) && Speed == 0 && Lean == 0 && !Ride.IsBlocked() &&
						Bike->GetResetCount() == Resets && !PC->IsAwaitingNeutral() && Bike->GetStage() == ECourseStage::RightGate &&
						Input.Throttle == 0 && Input.FrontBrake == 0 && Input.RearBrake == 0 && Input.Steer == 0 && Ride.GetAppliedSteer() == 0, TEXT("reset"));
					if (bMT07) Check(Gear == 1 && FMath::Abs(Rpm - 1350.) <= 67.5, TEXT("driveline reset"));
					Key(EKeys::W, true);
					bThrottle = true;
					Turn = 0;
					if (Run < 9) Next(EPhase::BrakeLaunch);
					else if (Run < 12) Next(EPhase::Course);
					else if (Run < 17) Next(EPhase::Rolling);
					else if (Run == 17)
					{
						Key(EKeys::D, true);
						PreviousPosition = P;
						PreviousYaw = Bike->GetActorRotation().Yaw;
						Next(EPhase::FullLock);
					}
					else if (Run == 18) Next(EPhase::FastStop);
					else
					{
						if (bMT07) Key(EKeys::A, true);
						Next(EPhase::Flush);
					}
				}
				break;
			case EPhase::BrakeLaunch:
				if (Speed >= (bMT07 ? 14.5 : 15.))
				{
					MinSpeed = Speed;
					BrakeAt = P.X;
					Key(EKeys::W, false);
					if (Run % 3 != 1) Key(EKeys::SpaceBar, true);
					if (Run % 3 != 0) Key(EKeys::S, true);
					Next(EPhase::Brake);
					First15 = Speed;
				}
				break;
			case EPhase::Brake:
				Check(Input.FrontBrake == (Run % 3 != 1 ? 1.f : 0.f) && Input.RearBrake == (Run % 3 != 0 ? 1.f : 0.f), TEXT("brake independence"));
				MinSpeed = FMath::Min(MinSpeed, Speed);
				if (Speed < .72)
				{
					if (Below == 0) StopAt = P.X;
					Below += Dt;
					if (Below >= .5)
					{
						Distance = (StopAt - BrakeAt) * .01;
						UE_LOG(LogTemp, Display, TEXT("RideTest brakes F=%.0f R=%.0f entryKmh=%.3f stopM=%.3f minKmh=%.3f"),
							Input.FrontBrake, Input.RearBrake, First15, Distance, MinSpeed);
						const double Limit = Run % 3 == 0 ? 2.2 : (Run % 3 == 1 ? 3.5 : 1.4);
						Check(First15 >= 14 && First15 <= 16 && Distance > 0 && Distance <= Limit && !Ride.IsBlocked(), TEXT("brake stop"));
						++Run;
						Reset();
					}
				}
				else Below = 0;
				break;
			case EPhase::Course:
				// Pulse W and tap the direction keys to follow the painted 12 m arcs.
				if (Turn < 3 && ((Speed > (bMT07 ? 12. : 13.) && bThrottle) || (Speed < 11 && !bThrottle)))
				{
					bThrottle = !bThrottle;
					Key(EKeys::W, bThrottle);
				}
				if (Turn == 0 && P.X >= 1000)
				{
					MinSpeed = Speed;
					++Turn;
				}
				if (Turn == 1 || Turn == 2)
				{
					const bool bRight = Turn == 1;
					const FKey Direction = bRight ? EKeys::D : EKeys::A;
					const double Tangent = bRight ? FMath::Atan2(P.X - 1000., -P.Y) : FMath::Atan2(3400. - P.X, P.Y);
					const double Error = (FMath::RadiansToDegrees(Tangent) - Bike->GetActorRotation().Yaw) * (bRight ? 1. : -1.);
					const bool bExit = bRight ? P.Y >= 0 : P.X >= 3400;
					const bool bPress = !bExit && Error > (bTurning ? -1. : 1.);
					if (bPress != bTurning)
					{
						Key(Direction, bPress);
						bTurning = bPress;
					}
					if (bExit) ++Turn;
				}
				else if (Turn == 3 && P.X >= (Run == 11 ? 3550 : 4250))
				{
					Key(EKeys::W, false);
					Key(EKeys::SpaceBar, true);
					++Turn;
				}
				if (Turn == 1 || Turn == 2) MinSpeed = FMath::Min(MinSpeed, Speed);
				if (Ride.IsBlocked() || Bike->GetStage() == ECourseStage::Hit || Bike->GetStage() == ECourseStage::Miss || Time > 42)
				{
					UE_LOG(LogTemp, Display, TEXT("RideTest course stage=%d at=%s leanDeg=[%.2f,%.2f] turnMinKmh=%.2f peakKmh=%.2f blocked=%d"),
						int32(Bike->GetStage()), *P.ToString(), MinLean, MaxLean, MinSpeed, Peak, Ride.IsBlocked());
					Check(Bike->GetStage() == (Run == 11 ? ECourseStage::Miss : ECourseStage::Hit) &&
						MinLean < -1 && MaxLean > 1 && Peak <= 15 && MinSpeed >= 5 && !Ride.IsBlocked(), TEXT("course"));
					++Run;
					Reset();
				}
				break;
			case EPhase::Rolling:
				if (Time >= 1)
				{
					Check(Speed > 2, TEXT("moving before reset"));
					++Run;
					Reset();
				}
				break;
			case EPhase::FullLock:
			{
				const double Heading = Bike->GetActorRotation().Yaw;
				const double Delta = FMath::FindDeltaAngleDegrees(PreviousYaw, Heading);
				PeakYawRate = FMath::Max(PeakYawRate, Delta / Dt);
				if (Speed >= 12 && !Radius && Delta > 0)
				{
					// Independent radius estimate from chord length and measured change in heading.
					Radius = FVector::Dist2D(P, PreviousPosition) * .01 / (2. * FMath::Sin(FMath::DegreesToRadians(Delta * .5)));
				}
				PreviousYaw = Heading;
				PreviousPosition = P;
				if (Speed >= 40 || Ride.IsBlocked())
				{
					UE_LOG(LogTemp, Display, TEXT("RideTest fullLock radiusM=%.3f peakDegSec=%.2f speedKmh=%.2f"), Radius, PeakYawRate, Speed);
					const double ExpectedRadius = bMT07 ? 4.8 : 6.;
					// MT-07 authority starts fading at 3.6 m/s, before the yaw limit at ~4.03 m/s.
					// The 47.83 deg/s theoretical peak is averaged over up to four simulation steps.
					const bool bPeakOk = bMT07 ? (PeakYawRate >= 47.4 && PeakYawRate <= 47.85)
						: (PeakYawRate >= 47.9 && PeakYawRate <= 48.1);
					Check(FMath::Abs(Radius - ExpectedRadius) <= .05 && bPeakOk && !Ride.IsBlocked(), TEXT("steering response"));
					if (bMT07)
					{
						LastTravel = Ride.GetAppliedSteer();
						Check(LastTravel > .5 && LastTravel < .6, TEXT("reduced bar travel at speed"));
						Key(EKeys::D, false);
						Next(EPhase::Center);
						break;
					}
					++Run;
					Reset();
				}
				break;
			}
			case EPhase::Center:
				Check(Ride.GetAppliedSteer() >= 0. && Ride.GetAppliedSteer() <= LastTravel && Input.Steer == 0.,
					TEXT("monotone D release"));
				LastTravel = Ride.GetAppliedSteer();
				if (Time >= .8)
				{
					Check(LastTravel == 0. && !Ride.IsBlocked(), TEXT("return to center"));
					++Run;
					Reset();
				}
				break;
			case EPhase::FastStop:
				if (!Turn && Speed >= 49)
				{
					BrakeAt = P.X;
					Key(EKeys::W, false);
					Key(EKeys::SpaceBar, true);
					Key(EKeys::S, true);
					++Turn;
				}
				else if (Turn && Speed == 0)
				{
					Distance = (P.X - BrakeAt) * .01;
					UE_LOG(LogTemp, Display, TEXT("RideTest fastStop entryKmh=%.2f stopM=%.3f"), Peak, Distance);
					Check(Distance > 0 && Distance < 14 && !Ride.IsBlocked(), TEXT("fast combined stop"));
					++Run;
					Reset();
				}
				break;
			case EPhase::Flush:
				if (!bRecovery && Time > .5)
				{
					FlushSpeed = Speed;
					if (bMT07) Check(Ride.GetAppliedSteer() < -.8, TEXT("steer before flush"));
					PC->FlushPressedKeys();
					bRecovery = true;
				}
				if (bRecovery && Time > .55) Check(Ride.GetAppliedSteer() == 0., TEXT("steering cleared on input loss"));
				if (bRecovery && Time >= .6 && Time - Dt < .6)
				{
					Key(EKeys::W, false);
					Key(EKeys::A, false);
				}
				if (bRecovery && Time >= .7 && Time - Dt < .7)
				{
					Key(EKeys::I, true);
					Key(EKeys::I, false);
				}
				if (Time > .8)
				{
					Check(Input.Throttle == 0 && !PC->IsAwaitingNeutral(), TEXT("flush recovery"));
					UE_LOG(LogTemp, Display, TEXT("RideTest flush initialKmh=%.3f coastKmh=%.3f"), FlushSpeed, Speed);
					Check(Speed > 0 && Speed < FlushSpeed, TEXT("coasting after input loss"));
					Check(Ride.GetDroppedFrames() == 0, TEXT("lost simulation time"));
					Finish();
				}
				break;
			}
		}
	};
}
#endif

void APracticeGameMode::StartPlay()
{
	if (FireTower::Enabled() && !FireTower::Ready()) return;
	Super::StartPlay();
#if WITH_DEV_AUTOMATION_TESTS
	// This parked startup check owns its screenshots and exit, with no route driver.
	if (FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
		FParse::Param(FCommandLine::Get(),TEXT("CockpitLoadingCheck"))) return;
	// Run the real settings menu on the Saddle launch without a second route driver.
	const bool bFinishMenu=FParse::Param(FCommandLine::Get(),TEXT("FinishTest")) &&
		FParse::Param(FCommandLine::Get(),TEXT("ExperienceTest"));
	if (!bFinishMenu && FireTower::Enabled() && GetWorld()->WorldType==EWorldType::Game && FParse::Param(FCommandLine::Get(),TEXT("CountyTest")))
	{
		extern void StartFireTowerVerification(APracticeGameMode*);
		StartFireTowerVerification(this);
		return;
	}
	if (GetWorld()->WorldType==EWorldType::Game && FParse::Param(FCommandLine::Get(),TEXT("ExperienceTest")) &&
		FParse::Param(FCommandLine::Get(),TEXT("CountyTest")))
	{
		extern void StartExperienceVerification(APracticeGameMode* Mode);
		StartExperienceVerification(this);
		return;
	}
	if (GetWorld()->WorldType==EWorldType::Game && FParse::Param(FCommandLine::Get(),TEXT("CountyTest")))
	{
		if (FParse::Param(FCommandLine::Get(),TEXT("CrashReview")))
		{
			extern void StartCrashReview(APracticeGameMode*);
			StartCrashReview(this);
			return;
		}
		if (FParse::Param(FCommandLine::Get(),TEXT("RiderReview")))
		{
			extern void StartRiderReview(APracticeGameMode*);
			StartRiderReview(this);
			return;
		}
		if (FParse::Param(FCommandLine::Get(),TEXT("WorksTest")))
		{
			extern void StartWorksVerification(APracticeGameMode*);
			StartWorksVerification(this);
			return;
		}
		if (FParse::Param(FCommandLine::Get(),TEXT("SoundReview")))
		{
			extern void StartSoundReview(APracticeGameMode*);
			StartSoundReview(this);
			return;
		}
#if WITH_EDITOR
		if (FParse::Param(FCommandLine::Get(),TEXT("AtlasSurvey")))
		{
			extern void StartAtlasPostcards(APracticeGameMode*);
			StartAtlasPostcards(this);
			return;
		}
#endif
		if (FParse::Param(FCommandLine::Get(),TEXT("TravelTest")))
		{
			extern void StartTravelVerification(APracticeGameMode*);
			StartTravelVerification(this);
			return;
		}
		if (FParse::Param(FCommandLine::Get(),TEXT("LiveTest")))
		{
			extern void StartLiveVerification(APracticeGameMode*);
			StartLiveVerification(this);
			return;
		}
		if (FParse::Param(FCommandLine::Get(),TEXT("AtlasTest")))
		{
			extern void StartAtlasVerification(APracticeGameMode*);
			StartAtlasVerification(this);
			return;
		}
		if (FParse::Param(FCommandLine::Get(),TEXT("BeamTest")))
		{
			extern void StartBeamVerification(APracticeGameMode* Mode);
			StartBeamVerification(this);
			return;
		}
		extern void StartCountyVerification(APracticeGameMode* Mode);
		StartCountyVerification(this);
		return;
	}
	if (GetWorld()->WorldType == EWorldType::Game && FParse::Param(FCommandLine::Get(), TEXT("ManualTest")))
	{
		extern void StartManualVerification(APracticeGameMode* Mode);
		StartManualVerification(this);
		return;
	}
	if (GetWorld()->WorldType == EWorldType::Game && FParse::Param(FCommandLine::Get(), TEXT("FlintTest")))
	{
		extern void StartFlintVerification(APracticeGameMode* Mode);
		StartFlintVerification(this);
		return;
	}
	if (GetWorld()->WorldType == EWorldType::Game && FParse::Param(FCommandLine::Get(), TEXT("InputTest")))
	{
		extern void StartInputVerification(APracticeGameMode* Mode);
		StartInputVerification(this);
		return;
	}
	if (GetWorld()->WorldType == EWorldType::Game && FParse::Param(FCommandLine::Get(), TEXT("EngineTest")))
	{
		StartEngineVerification(this);
		return;
	}
	if (GetWorld()->WorldType == EWorldType::Game && FParse::Param(FCommandLine::Get(), TEXT("TuningTest")))
	{
		extern void StartTuningVerification(APracticeGameMode* Mode);
		StartTuningVerification(this);
		return;
	}
	const bool bViews = FParse::Param(FCommandLine::Get(), TEXT("RideViews"));
	if (GetWorld()->WorldType == EWorldType::Game && (bViews || FParse::Param(FCommandLine::Get(), TEXT("RideTest"))))
	{
		const TSharedRef<FRideVerification> Test = MakeShared<FRideVerification>();
		Test->bViews = bViews;
		FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(this, [this, Test](UWorld* World, ELevelTick, float Dt)
		{
			if (World == GetWorld()) Test->Tick(World, Dt);
		});
	}
#endif
}
