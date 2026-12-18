#include "PracticeGameMode.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "EngineVoice.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "FlintScene.h"
#include "MT07Reference.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "MotorcyclePawn.h"
#include "RiderController.h"
#include "RideTuning.h"
#include "UnrealClient.h"

bool VerifyManualDrive();
bool VerifyWheelDynamics();
bool VerifyBalanceDynamics();

namespace ManualTest
{
	struct FRow
	{
		FManualState State;
		FWheelState Wheels;
		FBalanceState Balance;
		float Aid;
		float Grip;
		FRiderCommands Input;
		double Speed;
		int32 Reset;
		bool bContact;
		int32 Count;
		ERiderEvent Edges[FRiderBuffer::Capacity];
	};

	static double Coast(double Sin)
	{
		FManualDrive Model;
		Model.bUseWheels=true;
		Model.Contact.SlopeSin=Sin;
		double V=14.;
		Model.Wheels.Front.Omega=V/WheelDynamics::FrontRadiusM;
		Model.Wheels.Rear.Omega=V/MT07::RadiusM;
		FRiderCommands Input;
		Input.bValid=true;
		for (int32 I=0;I<240;++I) V=Model.Step(V,Input);
		return V;
	}

	struct FRun
	{
		enum class EPhase { Init, Off, Release, Crank, Ready, Pull, First, Feed, Feather, Open, Up, Second, Turn, BrakeView, Stop, Stalled, Start, Reset, Kill, Arm, Restart, Settle, Drop, Down, Upright, Lap, Done, Complete,
			Apply, Trail, EaseOut, RearLight, RearRelease, Trigger, TriggerOff };
		EPhase Phase = EPhase::Init;
		int32 Loops = 0;
		double Time = 0.;
		bool bSlip = false;
		float HeldPull = 0.f;
		float FirstPull = 0.f;
		float PeakPressure = 0.f;
		bool bEasing = false;
		const bool bLive = FParse::Param(FCommandLine::Get(), TEXT("ManualViews"));
		const bool bWheels = FParse::Param(FCommandLine::Get(), TEXT("WheelRide"));
		const bool bBalance = FParse::Param(FCommandLine::Get(), TEXT("BalanceRide"));
		const bool bLap = FParse::Param(FCommandLine::Get(), TEXT("BalanceLap"));
		int32 Stop=0, Frames=0, RetryCount=0;
		TArray<float> MovingFrames;
		double FrameTime=0., PeakHeight=0., MinGrade=0., MaxGrade=0.;
		double LaneError = 0., PeakRoll = 0., PeakSpeed = 0.;
		enum class EBrake { Approach, Squeeze, Trail, Release, Complete };
		EBrake Brake = EBrake::Approach;
		double EntryMps = 0., TrailLean = 0.;
		const bool bCapture = !FParse::Param(FCommandLine::Get(), TEXT("NoCaptures"));
		int32 InitialHitches = 0;
		TArray<FRow> Rows;
		int32 Lost = 0;
		void Next(EPhase P) { Phase = P; Time = 0.; }

		bool Save()
		{
			FString Csv = TEXT("config,step,time_s,reset,sequence,valid,events,throttle,pull,front,rear,gear,ratio,running,rpm,rad_s,cut,drive_Nm,idle_Nm,starter_Nm,drag_Nm,capacity_Nm,clutch_Nm,slip_rad_s,slip_J,locked,front_Nm,rear_Nm,road_N,brake_J,stored_J,limit_J,speed_m_s,contact\n");
			if (bWheels)
			{
				Csv.RemoveFromEnd(TEXT("\n"));
				for (const TCHAR* Side : {TEXT("front"),TEXT("rear")})
					for (const TCHAR* Field : {TEXT("rad_s"),TEXT("angle"),TEXT("load_N"),TEXT("travel_m"),TEXT("slip"),TEXT("fx_N"),
						TEXT("fy_N"),TEXT("usage"),TEXT("supported"),TEXT("lock"),TEXT("spin")})
						Csv += FString::Printf(TEXT(",%s_%s"),Side,Field);
				Csv += TEXT(",accel_m_s2,yaw_rad_s,tire_loss_J,mu\n");
			}
			if (bBalance)
			{
				Csv.RemoveFromEnd(TEXT("\n"));
				Csv += TEXT(",steer,intent,bar_rad,bar_rad_s,roll_rad,roll_rad_s,target_rad,side_m_s,front_slip_rad,rear_slip_rad,rider_Nm,assist_Nm,support_Nm,assist,measured,fallen\n");
			}
			int32 I = 0;
			for (const auto& Row : Rows)
			{
				const auto& S = Row.State;
				const auto& U = Row.Input;
				FString Events;
				for (int32 J=0; J<Row.Count; ++J) Events.AppendChar(TEXT("UDIK")[int32(Row.Edges[J])]);
				++I;
				Csv += FString::Printf(TEXT("%s,%d,%.8f,%d,%llu,%d,%s,%.6f,%.6f,%.6f,%.6f,%d,%.8f,%d,%.6f,%.8f,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.8f,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.8f,%d\n"),
					bBalance ? TEXT("mt07-balance-1") : bWheels ? TEXT("mt07-wheel-1") : TEXT("mt07-manual-2"), I, I/120., Row.Reset, U.Sequence, U.bValid, *Events, U.Throttle, U.Clutch, U.FrontBrake, U.RearBrake,
					S.Gear, S.Ratio, S.bRunning, S.Rpm, S.Omega, S.bCut, S.DriveNm, S.IdleNm, S.StarterNm,
					S.DragNm, S.CapacityNm, S.ClutchNm, S.SlipRadSec, S.SlipJ, S.bLocked, S.FrontNm, S.RearNm,
					S.RoadForceN, S.BrakeJ, S.StoredJ, S.LimitJ, Row.Speed, Row.bContact);
				if (bWheels)
				{
					Csv.RemoveFromEnd(TEXT("\n"));
					const auto& W = Row.Wheels;
					for (const auto* End : {&W.Front,&W.Rear})
						Csv += FString::Printf(TEXT(",%.8f,%.6f,%.5f,%.7f,%.6f,%.5f,%.5f,%.6f,%d,%d,%d"),
							End->Omega,End->Angle,End->LoadN,End->CompressionM,End->Slip,End->LongN,End->LateralN,
							End->Usage,End->bContact,End->bLocked,End->bSpinning);
					Csv += FString::Printf(TEXT(",%.6f,%.6f,%.6f,%.5f\n"),W.AccelMps2,W.YawRate,W.TireLossJ,Row.Grip);
				}
				if (bBalance)
				{
					Csv.RemoveFromEnd(TEXT("\n"));
					const auto& B = Row.Balance;
					Csv += FString::Printf(TEXT(",%.5f,%.6f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.6f,%.6f,%.6f,%.3f,%d,%d\n"),
						U.Steer,B.Intent,B.BarRad,B.BarRate,B.RollRad,B.RollRate,B.TargetRollRad,B.SideMps,B.FrontSlipRad,
						B.RearSlipRad,B.RiderNm,B.AssistNm,B.SupportNm,Row.Aid,B.bMeasured,B.bFallen);
				}
			}
			return FFileHelper::SaveStringToFile(Csv, *(FPaths::ProjectSavedDir()/(bBalance ? TEXT("Automation/BalanceRide.csv") : bWheels ? TEXT("Automation/WheelRide.csv") : TEXT("Automation/ManualRide.csv"))), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		}

		void Finish(const TCHAR* Reason = nullptr)
		{
			if (Rows.Num() && !Save()) Reason = TEXT("trace write");
			if (Reason)
			{
				UE_LOG(LogTemp, Error, TEXT("ManualTest FAILED phase=%d time=%.3f %s"), int32(Phase), Time, Reason);
			}
			else
			{
				UE_LOG(LogTemp, Display, TEXT("ManualTest PASSED failures=0 loops=%d samples=%d lost=%d"), Loops, Rows.Num(), Lost);
			}
			Phase = EPhase::Complete;
			FPlatformMisc::RequestExitWithStatus(false, Reason ? 1 : 0);
		}

		void Tick(UWorld* World, float Dt)
		{
			// Screenshot readback can stall a frame. Count only the time the
			// capped digital brake ramp actually advances when timing its release.
			Time += Phase == EPhase::EaseOut ? FMath::Min(Dt,8.f/120.f) : Dt;
			if (Phase == EPhase::Complete || (Phase == EPhase::Init && Time < 2. && !(bLive && FFlintRoute::Get().bValley))) return;
			auto* PC = Cast<ARiderController>(World->GetFirstPlayerController());
			auto* Bike = PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
			if (!Bike || !Bike->GetRide().IsManual() || !Bike->IsFlint()) return Finish(TEXT("map, mode or possession"));
			auto& Ride = Bike->TestRide();
			const auto& S = Ride.Shaft();
			const auto& U = Ride.GetCommands();
			const double V = Ride.GetSpeedKmh()/3.6;
			if (Time > (Phase == EPhase::Lap ? 820. : 7.) || Ride.IsBlocked() || Bike->OffRoute() || Lost)
			{
				UE_LOG(LogTemp, Display, TEXT("ManualTest gear=%d rpm=%.1f v=%.3f pull=%.3f throttle=%.3f valid=%d locked=%d callbacks=%d"),
					S.Gear, S.Rpm, V, U.Clutch, U.Throttle, U.bValid, S.bLocked, Bike->VoiceCallbacks());
				return Finish(TEXT("timeout, collision or trace overflow"));
			}
			auto Key = [&](FKey K, bool Down)
			{
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(K, Down ? IE_Pressed : IE_Released, Down ? 1.f : 0.f));
			};
			auto Tap = [&](FKey K){ Key(K,true); Key(K,false); };
			auto Capture = [&](const TCHAR* Name)
			{
				if (bLive && bCapture && Loops == 0) FScreenshotRequest::RequestScreenshot(Name, false, true);
			};
			const auto& Course=FFlintRoute::Get();
			if (Course.bValley && bLive && bLap && Phase==EPhase::Init)
			{
				if (Time<1.) return;
				if (Stop<2) { Tap(EKeys::N); ++Stop; Time=0.; return; }
				if (FMath::Abs(Bike->RouteMetres()-Course.Stations[2])>.1) return Finish(TEXT("bridge approach"));
				MovingFrames.Reserve(6000);
			}
			if (Course.bValley && bLive && !bLap)
			{
				const int32 Count=Course.Stations.Num();
				if (Stop==4 && !RetryCount && Time>.32)
				{
					RetryCount=Bike->GetResetCount()+1;
					Tap(EKeys::R);
					Time=0.;
					return;
				}
				if (Stop==1 && !PC->HidePanels()) Tap(EKeys::H);
				if (Stop==Count && PC->HidePanels()) Tap(EKeys::H);
				if (Time<.45) return;
				if (Time<1.35) { ++Frames; FrameTime+=Dt; return; }
				const int32 Station=Stop%Count;
				const double D=Course.Stations[Station];
				const auto Pose=Course.Spawn(D);
				if (PC->HidePanels()!=(Stop>0 && Stop<Count)) return Finish(TEXT("demo overlays"));
				if (Frames<1 || (Stop==4 && Bike->GetResetCount()!=RetryCount) || !Pose.Equals(Bike->GetActorTransform(),.02) || V || Ride.IsFallen() || !Ride.UsesBalance() ||
					!Ride.Wheels().Front.bContact || !Ride.Wheels().Rear.bContact) return Finish(TEXT("station pose or support"));
				UE_LOG(LogTemp,Display,TEXT("ValleyTest station=%d height=%.2f grade=%.2f%% frames=%d meanMs=%.2f"),
					Station,Course.At(D).P.Z,Course.Grade(D)*100.,Frames,FrameTime*1000./FMath::Max(1,Frames));
				if (Stop==Count) return Finish();
				Capture(*FString::Printf(TEXT("Valley%02d_"),Stop));
				++Stop;
				if (Stop==Count) Tap(EKeys::Home);
				else Tap(EKeys::N);
				Frames=0; Time=FrameTime=0.;
				return;
			}
			switch (Phase)
			{
			case EPhase::Init:
				if (S.Gear || V || S.bRunning || S.bKilled || S.bStalled || S.CrankSteps || S.Rpm || S.Omega ||
					!U.bValid || PC->Events.NeedsArm() || !PC->GetTuning()) return Finish(TEXT("initial off neutral"));
				if (bLive)
				{
					auto* View = World->GetGameViewport();
					if (!View) return Finish(TEXT("missing viewport"));
					View->SetViewMode(VMI_Wireframe);
					if (View->ViewModeIndex != VMI_Wireframe) return Finish(TEXT("wireframe setup"));
					Tap(EKeys::F1);
					if (View->ViewModeIndex != VMI_Lit) return Finish(TEXT("F1 did not restore lighting"));
					Tap(EKeys::F1);
					Tap(EKeys::F5);
					if (View->ViewModeIndex != VMI_Lit) return Finish(TEXT("debug shortcut changed view"));
					UE_LOG(LogTemp, Display, TEXT("ManualTest wireframe to lit via F1, F1 and F5 retained lit"));
				}
				Tap(EKeys::X);
				if (!PC->ShowClutchHint() || PC->IsHoldingClutchRelease()) return Finish(TEXT("X tap hint"));
				if (Ride.UsesBalance() != bBalance || Ride.UsesWheels() != bWheels) return Finish(TEXT("wheel selection"));
				if (!bLive && (!VerifyManualDrive() || (bWheels && !VerifyWheelDynamics()) || (bBalance && !VerifyBalanceDynamics()) || !VerifyEngineVoice())) return Finish(TEXT("model checks"));
				Rows.Reserve(7200);
				InitialHitches = Ride.GetDroppedFrames();
				Ride.ManualRecorder = [this,Bike](const UAssistedRide& R, TConstArrayView<ERiderEvent> Edges)
				{
					if (Rows.Num() == 7200) { ++Lost; return; }
					auto& Row = Rows.AddDefaulted_GetRef();
					Row.State = R.Shaft();
					Row.Wheels = R.Wheels();
					Row.Balance = R.Balance();
					Row.Aid = R.BalanceSetup().BalanceAssist;
					Row.Grip = R.WheelSetup().Grip;
					Row.Input = R.GetCommands();
					Row.Speed = R.GetSpeedKmh()/3.6;
					Row.Reset = Bike->GetResetCount();
					Row.bContact = R.IsBlocked();
					Row.Count = Edges.Num();
					for (int32 I=0; I<Row.Count; ++I) Row.Edges[I] = Edges[I];
				};
				UE_LOG(LogTemp, Display, TEXT("ManualTest manual FlintBend dynamicBalance=%d dt=%.5f callbacks=%d"), bBalance, Dt, Bike->VoiceCallbacks());
				Capture(TEXT("ManualOff"));
				if (bLive) { Next(EPhase::Release); break; }
				Key(EKeys::W,true); Next(EPhase::Off); break;
			case EPhase::Off:
				if (S.Rpm || S.bRunning || S.CrankSteps || S.DriveNm || S.IdleNm || S.StarterNm || V)
					return Finish(TEXT("throttle started parked bike"));
				if (U.Throttle > .5f)
				{
					Key(EKeys::W,false);
					Key(EKeys::R,true); Next(EPhase::Release);
				}
				break;
			case EPhase::Release:
				if (!bLive && !Bike->GetResetCount()) break;
				if (!bLive) Key(EKeys::R,false);
				if (S.bRunning || S.Rpm || S.Gear || S.CrankSteps || V) return Finish(TEXT("reset started parked bike"));
				if (U.bValid && !U.Throttle && Time > .3)
				{
					Tap(EKeys::I); Next(EPhase::Crank);
				}
				break;
			case EPhase::Crank:
				if (S.Gear || V || S.bKilled || S.bStalled) return Finish(TEXT("neutral start disturbed parked bike"));
				if (S.bRunning)
				{
					int32 Starts = 0, Powered = 0;
					for (const auto& Row : Rows)
					{
						if (Row.State.StarterNm > 0.) ++Powered;
						for (int32 J=0; J<Row.Count; ++J) if (Row.Edges[J] == ERiderEvent::Start) ++Starts;
					}
					UE_LOG(LogTemp,Display,TEXT("ManualTest off preStartResets=%d I events=%d starterSteps=%d rpm=%.1f"),Bike->GetResetCount(),Starts,Powered,S.Rpm);
					if (Starts != 1 || Powered != 36 || S.CrankSteps || S.Rpm < 1200.) return Finish(TEXT("single press start"));
					Next(EPhase::Ready);
				}
				break;
			case EPhase::Ready:
				if (Time > .6)
				{
					Tap(EKeys::X);
					Capture(TEXT("ManualReady"));
					if (bBalance && !bLive)
					{
						Key(EKeys::LeftShift,true);
						Key(EKeys::S,true);
						Next(EPhase::RearLight);
						break;
					}
					Key(EKeys::C,true); Next(EPhase::Pull);
				}
				break;
			case EPhase::RearLight:
				if (U.FrontBrake || U.RearBrake > .251f) return Finish(TEXT("rear pressure isolation"));
				if (Time > .18)
				{
					if (U.RearBrake != .25f || S.RearNm <= 0.) return Finish(TEXT("light rear pressure"));
					Key(EKeys::S,false);
					Key(EKeys::LeftShift,false);
					Next(EPhase::RearRelease);
				}
				break;
			case EPhase::RearRelease:
				if (U.RearBrake > 0.f && U.RearBrake < .25f) bEasing = true;
				if (Time > .15)
				{
					if (U.RearBrake || !bEasing) return Finish(TEXT("rear pressure release"));
					bEasing = false;
					PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_LeftTriggerAxis,IE_Axis,.525f));
					Next(EPhase::Trigger);
				}
				break;
			case EPhase::Trigger:
				if (U.FrontBrake < .49f || U.FrontBrake > .51f || U.RearBrake) return Finish(TEXT("analog pressure bypass"));
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_LeftTriggerAxis,IE_Axis,0.f));
				Next(EPhase::TriggerOff);
				break;
			case EPhase::TriggerOff:
				if (U.FrontBrake) return Finish(TEXT("analog release"));
				Key(EKeys::C,true); Next(EPhase::Pull);
				break;
			case EPhase::Pull:
				if (FirstPull == 0.f && U.Clutch > 0.f) FirstPull = U.Clutch;
				if (U.Clutch == 1.f)
				{
					UE_LOG(LogTemp, Display, TEXT("ManualTest C cycle=%d firstPull=%.4f fullSeconds=%.5f"), Loops+1, FirstPull, Time);
					if (FirstPull >= 1.f || (!bLive && (Time < .0749 || Time > .0751 + Dt)))
						return Finish(TEXT("digital clutch pull timing"));
					FirstPull = 0.f;
					Tap(EKeys::Q); Next(EPhase::First);
				}
				break;
			case EPhase::First:
				if (S.Gear == 1 && !S.ShiftSteps && Time>.18)
				{
					Key(EKeys::T,true); Key(EKeys::C,false); Next(Loops ? EPhase::Open : EPhase::Feed);
				}
				break;
			case EPhase::Feed:
				if (U.Clutch < .59f && S.ClutchNm > 0. && U.Throttle > .1f)
				{
					HeldPull = U.Clutch;
					Key(EKeys::X,true); Next(EPhase::Feather);
				}
				break;
			case EPhase::Feather:
				if (!PC->IsHoldingClutchRelease() || U.Clutch != HeldPull) return Finish(TEXT("clutch moved during X hold"));
				if (Time > .2)
				{
					UE_LOG(LogTemp, Display, TEXT("ManualTest X held pull=%.4f duration=%.3f"), HeldPull,Time);
					if (U.Clutch < .45f || S.SlipJ <= 0. || !S.bRunning) return Finish(TEXT("hold friction zone"));
					Capture(TEXT("ManualBite"));
					Key(EKeys::X,false); Next(EPhase::Open);
				}
				break;
			case EPhase::Open:
				bSlip |= S.SlipJ > 0.;
				if (!S.bRunning) return Finish(TEXT("unexpected launch stall"));
				if (S.bLocked && U.Clutch == 0.f && U.Throttle < .3f)
				{
					if (PC->IsHoldingClutchRelease()) return Finish(TEXT("X did not resume"));
					UE_LOG(LogTemp,Display,TEXT("ManualTest gentleLaunch held=%d rpm=%.1f mps=%.3f"), Loops==0,S.Rpm,V);
					Key(EKeys::T,false); Key(EKeys::W,true);
				}
				if (S.bLocked && V > 11. && U.Throttle > .9f)
				{
					Key(EKeys::W,false); Key(EKeys::C,true);
					if (Loops == 2)
					{
						PC->GetTuning()->Set(TEXT("BalanceAssist"), 0.f);
						Key(EKeys::D,true);
						Next(EPhase::Drop);
					}
					else Next(EPhase::Up);
				}
				break;
			case EPhase::Up:
				if (Time > .13 && U.Clutch == 1.f)
				{
					Tap(EKeys::E); Next(EPhase::Second);
				}
				break;
			case EPhase::Second:
				if (U.Clutch == 1.f && Time > .12) { Key(EKeys::C,false); Key(EKeys::T,true); }
				if (S.Gear == 2 && S.bLocked && U.Clutch == 0.f)
				{
					const double WheelOmega = bWheels ? Ride.Wheels().Rear.Omega : V/.31;
					if (!bSlip || FMath::Abs(WheelOmega*S.Ratio - S.Omega) > .01) return Finish(TEXT("second gear shaft"));
					UE_LOG(LogTemp, Display, TEXT("ManualTest cycle=%d second rpm=%.1f mps=%.3f pos=%.3fm"), Loops+1, S.Rpm, V, Bike->RouteMetres());
					if (bBalance && bLap)
					{
						Key(EKeys::T,false);
						Ride.ManualRecorder = {};
						Rows.Reset();
						Next(EPhase::Lap);
						break;
					}
					Tap(EKeys::F3);
					if (!PC->ShowTelemetry()) return Finish(TEXT("telemetry toggle"));
					Capture(TEXT("ManualSecond"));
					if (bBalance && Loops == 0)
					{
						Key(EKeys::T,false); Key(EKeys::SpaceBar,true);
						Next(EPhase::Apply);
						break;
					}
					if (bWheels && Loops == 1)
					{
						PC->GetTuning()->Set(TEXT("Grip"), .35f);
						Key(EKeys::T,false);
						Key(EKeys::D,true);
						Next(EPhase::Turn);
						break;
					}
					Key(EKeys::T,false); Key(EKeys::SpaceBar,true); Key(EKeys::S,true); Next(bWheels ? EPhase::BrakeView : EPhase::Stop);
				}
				break;
			case EPhase::Apply:
				if (U.RearBrake || U.FrontBrake >= .90f) return Finish(TEXT("front pressure step"));
				if (U.FrontBrake >= .6f)
				{
					PeakPressure = U.FrontBrake;
					Key(EKeys::LeftShift,true); Key(EKeys::D,true);
					Next(EPhase::Trail);
				}
				break;
			case EPhase::Trail:
				if (U.FrontBrake > PeakPressure || U.FrontBrake < .249f || U.RearBrake || !U.bValid)
					return Finish(TEXT("trail pressure isolation"));
				if (U.FrontBrake < PeakPressure && U.FrontBrake > .251f && U.Steer > .9f) bEasing = true;
				if (Time > .52)
				{
					UE_LOG(LogTemp,Display,TEXT("BalanceTest trail peak=%.3f hold=%.3f lean=%.2f yaw=%.3f v=%.2f"),
						PeakPressure,U.FrontBrake,Ride.GetLeanDegrees(),Ride.Wheels().YawRate,V);
					if (!bEasing || U.FrontBrake != .25f || S.FrontNm <= 0. || U.Steer < .9f ||
						Ride.GetLeanDegrees() < 5.f || Ride.Wheels().YawRate <= .01 || Ride.IsFallen())
						return Finish(TEXT("trail entry"));
					const auto& Recent = Ride.BrakeHistory().At(FBrakeHistory::Intervals);
					if (Recent.Front != .25f || Recent.Rear || Recent.LeanDeg < 3.f)
						return Finish(TEXT("brake history"));
					Capture(TEXT("ManualTrail"));
					Key(EKeys::SpaceBar,false); Key(EKeys::LeftShift,false);
					Next(EPhase::EaseOut);
				}
				break;
			case EPhase::EaseOut:
				if (Time > .15)
				{
					if (U.FrontBrake || S.FrontNm || Ride.GetLeanDegrees() < 8.f || Ride.Wheels().YawRate < .05)
						return Finish(TEXT("trail exit"));
					Key(EKeys::D,false);
					Next(EPhase::Settle);
				}
				break;
			case EPhase::Turn:
				if (Time > (bBalance ? .65 : .25))
				{
					const auto& W = Ride.Wheels();
					UE_LOG(LogTemp, Display, TEXT("WheelTest turn mps=%.2f yaw=%.3f lateralN=%.1f,%.1f"),
						V,W.YawRate,W.Front.LateralN,W.Rear.LateralN);
					if (U.Steer <= 0. || W.YawRate <= .01 || (bBalance ? Ride.GetLeanDegrees() < 2.f : W.YawRate * V > .35*9.81+.01))
						return Finish(TEXT("low grip steering"));
					Key(EKeys::D,false);
					if (bBalance)
					{
						if (bLive && bCapture) FScreenshotRequest::RequestScreenshot(TEXT("ManualLean"),false,true);
						Next(EPhase::Settle);
						break;
					}
					Next(EPhase::Settle);
				}
				break;
			case EPhase::Settle:
				if (!bBalance || Time > 1.35)
				{
					Key(EKeys::SpaceBar,true); Key(EKeys::S,true);
					if (Loops && bLive && bCapture) Tap(EKeys::V);
					Next(EPhase::BrakeView);
				}
				break;
			case EPhase::BrakeView:
				if (Time > (bBalance ? .65 : .35))
				{
					if (Ride.Wheels().Front.CompressionM <= .001 || Ride.Wheels().AccelMps2 >= 0.)
						return Finish(TEXT("missing front dive"));
					Capture(TEXT("ManualBrake"));
					if (Loops == 1)
					{
						const auto& W = Ride.Wheels();
						if (!W.Front.bLocked) return Finish(TEXT("low grip front lock"));
						if (bLive && bCapture) FScreenshotRequest::RequestScreenshot(TEXT("ManualSkid"),false,true);
					}
					Next(EPhase::Stop);
				}
				break;
			case EPhase::Stop:
				if (!S.bRunning && V==0. && S.FrontNm>0. && S.RearNm>0.)
				{
					Capture(TEXT("ManualStall"));
					Tap(EKeys::F3);
					Key(EKeys::C,true); Next(EPhase::Stalled);
				}
				break;
			case EPhase::Stalled:
				if (Time>.25 && U.Clutch == 1.f) { Tap(EKeys::I); Next(EPhase::Start); }
				break;
			case EPhase::Start:
				if (S.bRunning && S.Rpm>1200. && V==0.)
				{
					Key(EKeys::C,false); Key(EKeys::SpaceBar,false); Key(EKeys::S,false); Key(EKeys::R,true);
					Next(EPhase::Reset);
				}
				break;
			case EPhase::Reset:
				if (Bike->GetResetCount()>Loops+(bLive ? 0 : 1))
				{
					Key(EKeys::R,false);
					if (U.bValid && !S.Gear && !V && FMath::Abs(S.Rpm - 1350.) <= 67.5)
					{
						if (bBalance)
							for (const auto& Point : Ride.BrakeHistory().Samples)
								if (Point.Front || Point.Rear || Point.LeanDeg) return Finish(TEXT("pressure after reset"));
						if (++Loops<2) { bSlip=false; Key(EKeys::C,true); Next(EPhase::Pull); break; }
						Tap(EKeys::K);
						Next(EPhase::Kill);
					}
				}
				break;
			case EPhase::Kill:
				if (Time>.15)
				{
					if (S.bRunning || !S.bKilled || !PC->Events.NeedsArm()) return Finish(TEXT("kill latch"));
					Tap(EKeys::I); Next(EPhase::Arm);
				}
				break;
			case EPhase::Arm:
				if (Time>.15)
				{
					if (S.bRunning || S.CrankSteps || !U.bValid) return Finish(TEXT("rearm cannot start"));
					Tap(EKeys::I); Next(EPhase::Restart);
				}
				break;
			case EPhase::Restart:
				if (Time>.45 && S.bRunning && FMath::Abs(S.Rpm - 1350.) <= 67.5 && !V)
				{
					if (!bBalance) { Next(EPhase::Done); break; }
					PC->GetTuning()->Set(TEXT("Grip"), 1.05f);
					Key(EKeys::C,true); Next(EPhase::Pull);
				}
				break;
			case EPhase::Drop:
				if (Ride.IsFallen())
				{
					UE_LOG(LogTemp, Display, TEXT("BalanceTest fall t=%.3f leanDeg=%.2f"),Time,Ride.GetLeanDegrees());
					Key(EKeys::D,false); Key(EKeys::C,false);
					// Screenshot readback can exceed the input freshness window. Keep the
					// deliberate starter attempt in runs without readback.
					if (bLive && bCapture) FScreenshotRequest::RequestScreenshot(TEXT("ManualFall"),false,true);
					else Tap(EKeys::I);
					Next(EPhase::Down);
				}
				break;
			case EPhase::Down:
				if (!Ride.IsFallen() || S.bRunning || S.CrankSteps || V) return Finish(TEXT("fall latch"));
				if (Time > .35)
				{
					Key(EKeys::R,true); Next(EPhase::Upright);
				}
				break;
			case EPhase::Upright:
				if (!Ride.IsFallen())
				{
					Key(EKeys::R,false);
					if (S.bRunning || S.Gear || V || Ride.GetLeanDegrees() || Ride.Balance().BarRad || Ride.Balance().YawRate)
						return Finish(TEXT("fall recovery"));
					if (U.bValid) Next(EPhase::Done);
				}
				break;
			case EPhase::Lap:
			{
				// Preview curvature and supply continuous intent. Exercise the actual brake
				// key ramp into the first orchard bend without correcting the bike's pose.
				const auto& Road = FFlintRoute::Get();
				const double D = Bike->RouteMetres();
				const auto Here = Road.At(D);
				const double Offset = (Bike->GetActorLocation()*.01-Here.P).Dot(Here.R)-1.95;
				const FVector Velocity = Bike->GetActorForwardVector()*V + Bike->GetActorRightVector()*Ride.Balance().SideMps;
				const double Curvature = (Road.At(D+V*.8+6.).T-Road.At(D+V*.8-6.).T).Dot(Here.R)/12.;
				const double Acceleration = V*V*Curvature - .55*Offset - 1.14*Velocity.Dot(Here.R);
				const double Intent = FMath::Atan(Acceleration/9.81)/FMath::DegreesToRadians(double(Ride.BalanceSetup().LeanDeg));
				const double ToBend = Road.Stations[2]-D;
				if (Road.bValley)
				{
					Brake=EBrake::Complete;
					const double Grade=Road.Grade(D);
					PeakHeight=FMath::Max(PeakHeight,Here.P.Z);
					MinGrade=FMath::Min(MinGrade,Grade);
					MaxGrade=FMath::Max(MaxGrade,Grade);
					if (FMath::Abs(Bike->GetActorLocation().Z-Here.P.Z*100.-96.)>.1 ||
						!Ride.Wheels().Front.bContact || !Ride.Wheels().Rear.bContact) return Finish(TEXT("valley support"));
				}
				switch (Brake)
				{
				case EBrake::Approach:
					if (ToBend < 5.)
					{
						EntryMps = V;
						Key(EKeys::SpaceBar,true);
						Brake = EBrake::Squeeze;
					}
					break;
				case EBrake::Squeeze:
					if (U.FrontBrake >= .5f)
					{
						PeakPressure = U.FrontBrake;
						Key(EKeys::LeftShift,true);
						Brake = EBrake::Trail;
					}
					break;
				case EBrake::Trail:
					if (U.FrontBrake == .25f && Ride.Wheels().YawRate < -.01)
						TrailLean = FMath::Max(TrailLean,-double(Ride.GetLeanDegrees()));
					if (ToBend < -5.)
					{
						Key(EKeys::SpaceBar,false);
						Key(EKeys::LeftShift,false);
						Brake = EBrake::Release;
					}
					break;
				case EBrake::Release:
					if (U.FrontBrake == 0.)
					{
						UE_LOG(LogTemp,Display,TEXT("BalanceTest orchard pressure=%.3f->0.250->0 leanDeg=%.2f mps=%.2f->%.2f offset=%.3f"),
							PeakPressure,TrailLean,EntryMps,V,Offset);
						if (V > EntryMps-.5 || TrailLean < 2. || S.FrontNm || U.RearBrake)
							return Finish(TEXT("orchard brake overlap"));
						Brake = EBrake::Complete;
					}
					break;
				case EBrake::Complete: break;
				}
				if (ToBend < -12. && Brake != EBrake::Complete) return Finish(TEXT("missed orchard release"));
				const bool bDrive = Brake == EBrake::Approach || Brake == EBrake::Complete;
				Bike->RoadTestInput = FVector2D(bDrive ? FMath::Clamp(.15+(14.-V)*.25,0.,.6) : 0.,FMath::Clamp(Intent,-1.,1.));
				LaneError = FMath::Max(LaneError,FMath::Abs(Offset));
				PeakRoll = FMath::Max(PeakRoll,FMath::Abs(double(Ride.GetLeanDegrees())));
				PeakSpeed = FMath::Max(PeakSpeed,V);
				const bool bFail = Ride.IsFallen() || Ride.GetDroppedFrames()>(bLive ? InitialHitches : 0) || LaneError > 1.75 || S.Gear != 2 || !S.bRunning;
				if (bLive && Road.bValley && !bFail)
				{
					MovingFrames.Add(1000.f*Dt);
					if (D>Road.Stations[2]+205.)
					{
						MovingFrames.Sort();
						const int32 N=MovingFrames.Num();
						UE_LOG(LogTemp,Display,TEXT("ValleyTest bridge frames=%d meanMs=%.2f p95Ms=%.2f maxMs=%.2f initialCapped=%d laneErrorM=%.3f"),
							N,Time*1000./N,MovingFrames[(N-1)*95/100],MovingFrames.Last(),InitialHitches,LaneError);
						return Finish(Bike->VoiceCallbacks()>0 ? nullptr : TEXT("mixer silent"));
					}
				}
				if (bFail || Bike->Laps() == 1)
				{
					UE_LOG(LogTemp,Display,TEXT("BalanceTest lap=%d D=%.1f elapsed=%.2f peakMps=%.3f peakRollDeg=%.3f laneErrorM=%.3f dropped=%d"),
						Bike->Laps(),D,Time,PeakSpeed,PeakRoll,LaneError,Ride.GetDroppedFrames());
					if (Road.bValley)
					{
						const double Down=Coast(-.06), Level=Coast(0.), Up=Coast(.06);
						UE_LOG(LogTemp,Display,TEXT("ValleyTest elevation=%.2f slope=%.4f..%.4f coast=%.3f/%.3f/%.3f"),
							PeakHeight,MinGrade,MaxGrade,Down,Level,Up);
						if (!bFail && (MinGrade>-.04 || MaxGrade<.04 || Down<Level+.9 || Up>Level-.9))
							return Finish(TEXT("grades or coast"));
					}
					Finish(bFail ? TEXT("balance lap") : nullptr);
				}
				break;
			}
			case EPhase::Done:
				{
					Ride.ManualRecorder = {};
					UE_LOG(LogTemp,Display,TEXT("ManualTest callbacks=%d cappedFrames=%d startup=%d"),Bike->VoiceCallbacks(), Ride.GetDroppedFrames(), InitialHitches);
					Finish(bLive ? (Bike->VoiceCallbacks() > 0 ? nullptr : TEXT("audio mixer silent")) :
						(Ride.GetDroppedFrames() ? TEXT("fixed steps lost") : nullptr));
				}
				break;
			default: break;
			}
		}
	};
}

void StartManualVerification(APracticeGameMode* Mode)
{
	auto Test = MakeShared<ManualTest::FRun>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float Dt)
	{
		if (World == Mode->GetWorld()) Test->Tick(World,Dt);
	});
}
#endif
