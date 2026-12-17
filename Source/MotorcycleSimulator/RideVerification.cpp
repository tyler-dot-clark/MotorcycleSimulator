#include "PracticeGameMode.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "Camera/CameraActor.h"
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
	// Standalone, opt-in test. Observe after pawn movement, inject keys for the following tick.
	struct FRideVerification
	{
		enum class EPhase { Settle, Views, Rest, Straight, BrakeLaunch, Brake, Reset, Course, Rolling, FullLock, FastStop, Flush };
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
			const double Speed = Ride.GetSpeedKmh();
			const FVector P = Bike->GetActorLocation();
			const double Lean = Ride.GetLeanDegrees();
			Peak = FMath::Max(Peak, Speed);
			MaxLean = FMath::Max(MaxLean, Lean);
			MinLean = FMath::Min(MinLean, Lean);
			MaxRoll = FMath::Max(MaxRoll, FMath::Abs(Bike->GetActorRotation().Roll));
			MaxOffset = FMath::Max(MaxOffset, FMath::Abs(P.Y - Start.Y));
			Check(!P.ContainsNaN() && FMath::IsFinite(Speed) && Speed >= 0 && FMath::Abs(Lean) <= 18.01, TEXT("invalid motion"));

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
					Check(Speed > 36 && Speed < 40, TEXT("rendered throttle"));
					UE_LOG(LogTemp, Display, TEXT("RideTest moving screenshot speedKmh=%.2f"), Speed);
					FScreenshotRequest::RequestScreenshot(TEXT("HelmetMoving"), false, true);
					++Run;
				}
				else if (Run == 5 && Time > 5.9)
				{
					Key(EKeys::W, false);
					Key(EKeys::R, true);
					const FVector Aim = Start - FVector(0, 0, 34);
					const FVector Eye = Aim + FVector(125, 270, 60);
					auto* Camera = World->SpawnActor<ACameraActor>(Eye, (Aim - Eye).Rotation());
					Camera->GetCameraComponent()->SetFieldOfView(52);
					PC->SetViewTarget(Camera);
					PC->GetHUD()->bShowHUD = false;
					++Run;
				}
				else if (Run == 6 && Time > 6.5)
				{
					FScreenshotRequest::RequestScreenshot(TEXT("BikeProfile"), false, true);
					++Run;
				}
				else if (Time > 6.9) Finish();
				break;
			case EPhase::Rest:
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
				if (!First15 && Speed >= 15) First15 = Time;
				if (Time > 11.)
				{
					UE_LOG(LogTemp, Display, TEXT("RideTest straight to15=%.3fs peakKmh=%.3f lateralCm=%.3f wallX=%.2f blocked=%d"), First15, Peak, MaxOffset, P.X, Ride.IsBlocked());
					Check(First15 > 0 && First15 <= 1.35 && Peak >= 49 && Peak <= 50.5 && MaxOffset < 200, TEXT("straight"));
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
						Input.Throttle == 0 && Input.FrontBrake == 0 && Input.RearBrake == 0 && Input.Steer == 0, TEXT("reset"));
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
					else Next(EPhase::Flush);
				}
				break;
			case EPhase::BrakeLaunch:
				if (Speed >= 15.)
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
				if (Turn < 3 && ((Speed > 13 && bThrottle) || (Speed < 11 && !bThrottle)))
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
					Check(Radius >= 5.95 && Radius <= 6.05 && PeakYawRate >= 47.9 && PeakYawRate <= 48.1 && !Ride.IsBlocked(), TEXT("steering response"));
					++Run;
					Reset();
				}
				break;
			}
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
					PC->FlushPressedKeys();
					bRecovery = true;
				}
				if (Time > .8)
				{
					Check(Input.Throttle == 0 && !PC->IsAwaitingNeutral(), TEXT("flush recovery"));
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
	Super::StartPlay();
#if WITH_DEV_AUTOMATION_TESTS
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
