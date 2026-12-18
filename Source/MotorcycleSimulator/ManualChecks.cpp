#include "ManualDrive.h"

#if WITH_DEV_AUTOMATION_TESTS
#include <limits>

namespace ManualChecks
{
	// Independent fixtures from Docs/MT07_REFERENCE.md and the factory road-load assumptions.
	constexpr double Dt = 1. / 120.;
	constexpr double RadiusM = .31;
	constexpr double EffectiveKg = 277.;
	constexpr double RollingN = 265. * 9.81 * .015;
	constexpr double DragFactor = .5 * 1.225 * .48;
	constexpr double Gears[] = { 37./13., 34./16., 31./19., 26./20., 24./22., 27./28. };

	struct FBench
	{
		FManualDrive Model;
		FRiderCommands Input;
		double Speed = 0.;
		int32 Failures = 0;
		int32 Steps = 0;

		FBench() { Reset(); }

		void Reset()
		{
			Model.Reset();
			Input = {};
			Input.bValid = true;
			Speed = 0.;
		}

		void Expect(bool bPass, const TCHAR* Name)
		{
			if (bPass) return;
			if (++Failures > 8) return;
			const auto& S = Model.State;
			UE_LOG(LogTemp, Error, TEXT("ManualTest %s step=%d gear=%d rpm=%.4f speed=%.5f clutch=%.4f slip=%.5f"),
				Name, Steps, S.Gear, S.Rpm, Speed, S.ClutchNm, S.SlipRadSec);
		}

		void Tick(TConstArrayView<ERiderEvent> Events = {})
		{
			const double Before = Speed;
			Speed = Model.Step(Before, Input, Events);
			++Steps;
			const auto& S = Model.State;
			Expect(FMath::IsFinite(Speed) && Speed >= 0. && FMath::IsFinite(S.Rpm) && S.Rpm >= 0., TEXT("finite state"));
			Expect(S.Gear >= 0 && S.Gear <= 6, TEXT("gear range"));
			Expect(FMath::Abs(S.ClutchNm) <= S.CapacityNm + 1.e-6 && S.SlipJ >= 0., TEXT("clutch limits"));
			if (!Input.bValid || S.Gear == 0 || Input.Clutch == 1.f || S.ShiftSteps > 0)
			{
				Expect(S.ClutchNm == 0. && !S.bLocked, TEXT("disconnected"));
			}
			if (S.bLocked)
			{
				Expect(FMath::Abs(S.SlipRadSec) < 1.e-5 && FMath::Abs(S.Omega - S.Ratio * Speed / RadiusM) < 1.e-5,
					TEXT("locked shafts"));
			}
		}

		void Tap(ERiderEvent Event) { Tick(MakeArrayView(&Event, 1)); }
		void Hold(int32 Count) { for (int32 I = 0; I < Count; ++I) Tick(); }

		void FirstGear()
		{
			Reset();
			Input.Clutch = 1.f;
			Tap(ERiderEvent::Down);
			Hold(15);
			Expect(Model.State.Gear == 1 && !Model.State.ShiftSteps, TEXT("first gear"));
		}

		void CheckClutch()
		{
			const auto& S = Model.State;
			FirstGear();
			Input.Throttle = .50f;
			Hold(36);
			Expect(Speed == 0. && S.Rpm > 1500., TEXT("free rev in first"));
			Input.Clutch = Model.Settings.BitePull;
			Tick();
			Expect(Speed == 0. && S.CapacityNm == 0., TEXT("no torque at bite threshold"));
			Input.Clutch = .65f;
			Tick();
			Expect(S.ClutchNm > 0. && S.CapacityNm < 100. && S.SlipRadSec > 0. && S.SlipJ > 0.,
				TEXT("partial pull transfers and dissipates"));
			double SlipJ = S.SlipJ;
			for (int32 I = 1; I <= 120; ++I)
			{
				Input.Clutch = .65f * (120 - I) / 120.f;
				const double Before = Speed;
				Tick();
				Expect(FMath::Abs(Speed - Before) < .20, TEXT("continuous release"));
				SlipJ += S.SlipJ;
			}
			Hold(120);
			Expect(S.bRunning && S.bLocked && Speed > 5., TEXT("controlled launch"));
			const double LaunchMps = Speed;
			Input.Throttle = 0.f;
			Hold(30);
			Expect(S.bLocked && S.ClutchNm < 0. && Speed < LaunchMps, TEXT("in-gear overrun"));
			UE_LOG(LogTemp, Display, TEXT("ManualTest M05 launch=%.4fm/s releaseSlip=%.3fJ overrun=%.3fNm"),
				LaunchMps, SlipJ, S.ClutchNm);
			Input.bValid = false;
			Input.Throttle = 1.f;
			const double BeforeLoss = Speed;
			Hold(24);
			Expect(Speed < BeforeLoss && S.ClutchNm == 0., TEXT("lost input inhibits even with lever released"));
			Input.bValid = true;
			Tick();
			Expect(S.bNeedClutch && S.ClutchNm == 0., TEXT("inhibit retained after reconnect"));
			Input.Clutch = 1.f;
			Tick();
			Expect(!S.bNeedClutch, TEXT("deliberate pull restores clutch"));

			FirstGear();
			Input.FrontBrake = Input.RearBrake = 1.f;
			Input.Clutch = 0.f;
			int32 Low = 0;
			for (int32 I = 0; I < 120 && S.bRunning; ++I)
			{
				Tick();
				Low = S.Rpm < 700. ? Low + 1 : 0;
			}
			Expect(!S.bRunning && S.bStalled && Low == 12, TEXT("12-step stall dwell"));
			FManualDrive Recovery = Model;
			Recovery.Recover();
			Expect(Recovery.State.bRunning && !Recovery.State.bStalled && !Recovery.State.Gear, TEXT("quick recovery after stall"));
			Tap(ERiderEvent::Start);
			Hold(48);
			Expect(!S.bRunning && !S.CrankSteps, TEXT("reject in-gear starter"));
			Input.Clutch = 1.f;
			Tap(ERiderEvent::Start);
			Expect(S.CrankSteps > 0 && !S.bRunning && !S.bStalled, TEXT("cranking"));
			Hold(34);
			Expect(!S.bRunning && S.CrankSteps == 1, TEXT("35 steps into restart"));
			Tick();
			Expect(S.bRunning && !S.CrankSteps && S.Rpm > 700. && Speed == 0., TEXT("pulled restart"));
			UE_LOG(LogTemp, Display, TEXT("ManualTest M05 stallDwell=%d restartRpm=%.2f"), Low, S.Rpm);
			Reset();
			Expect(S.Gear == 0 && S.bRunning && S.Rpm == 1350. && !S.ShiftSteps && !S.CrankSteps &&
				!S.StallSteps && !S.bCut && !S.bLocked && S.ClutchNm == 0., TEXT("reset"));
		}

		void CheckInhibit()
		{
			const auto& S = Model.State;
			Reset();
			Model.ResetOff();
			Tap(ERiderEvent::Start);
			Hold(10);
			Expect(S.CrankSteps > 0 && S.Rpm > 0., TEXT("parked crank"));
			Model.Recover();
			Hold(40);
			Expect(!S.bRunning && !S.bStalled && !S.CrankSteps && S.Rpm == 0., TEXT("recovery cancels crank"));
			Tap(ERiderEvent::Kill);
			Model.Recover();
			Expect(S.bKilled && !S.bRunning && !S.bStalled && S.Rpm == 0., TEXT("recovery preserves kill"));
			FirstGear();
			Input.Throttle = std::numeric_limits<float>::quiet_NaN();
			Input.Clutch = 0.f;
			Tick();
			Expect(S.bNeedClutch && S.ClutchNm == 0. && Speed == 0., TEXT("malformed level"));

			Input.Throttle = 0.f;
			Input.Clutch = 1.f;
			Tap(ERiderEvent::Kill);
			Expect(S.bKilled && !S.bRunning && !S.CrankSteps, TEXT("kill"));
			Tap(ERiderEvent::Start);
			Input.Clutch = 0.f;
			Hold(48);
			Expect(!S.bRunning && !S.CrankSteps, TEXT("starter aborted on lever release"));

			Reset();
			Input.bValid = false;
			Input.Clutch = std::numeric_limits<float>::quiet_NaN();
			const ERiderEvent Batch[] = { ERiderEvent::Kill, ERiderEvent::Start };
			Tick(Batch);
			Expect(S.bKilled && !S.bRunning && !S.CrankSteps, TEXT("kill on invalid frame"));
			Input.bValid = true;
			Input.Clutch = 0.f;
			Tap(ERiderEvent::Start);
			Hold(36);
			Expect(S.bRunning && !S.bKilled && Speed == 0., TEXT("neutral restart"));

			Input.Throttle = 1.f;
			bool bCut = false, bResume = false;
			for (int32 I = 0; I < 240; ++I)
			{
				Tick();
				bCut |= S.bCut;
				bResume |= bCut && !S.bCut;
			}
			Expect(bResume && Speed == 0., TEXT("manual neutral cut and resume"));
		}

		void CheckIdleAndLimiter()
		{
			Reset();
			const auto& S = Model.State;
			double Low = S.Rpm, High = S.Rpm;
			FEngineModel Free;
			for (int32 I = 0; I < 600; ++I)
			{
				Tick();
				Free.Step(0., 0.);
				Expect(FMath::Abs(Free.Read().Rpm - S.Rpm) < .001 && !Speed, TEXT("shared idle torque"));
				Low = FMath::Min(Low, S.Rpm);
				High = FMath::Max(High, S.Rpm);
			}
			Expect(High - Low >= 50. && Low >= 1282.5 && High <= 1417.5, TEXT("bounded idle variation"));

			auto Measure = [&]()
			{
				const uint32 Start = S.CutSerial;
				for (int32 I = 0; I < 240; ++I)
				{
					const double Prior = S.Rpm;
					const bool bWasCut = S.bCut;
					const uint32 Previous = S.CutSerial;
					Tick();
					const double Resume = S.Gear ? 9900. : 9800.;
					Expect(!S.Gear || S.bLocked, TEXT("locked through loaded cut"));
					Expect(S.bCut == (bWasCut ? Prior > Resume : Prior >= 10000.), TEXT("cut thresholds"));
					Expect(S.CutSerial == Previous + uint32(S.bCut && !bWasCut), TEXT("single event per cut"));
					Expect(!S.bCut || (S.DriveNm == 0. && S.IdleNm == 0. && S.Rpm < Prior), TEXT("torque interruption"));
				}
				return (S.CutSerial - Start) / 2.;
			};
			Input.Throttle = 1.f;
			Hold(240);
			const double FreeHz = Measure();
			Expect(FreeHz >= 9.5 && FreeHz <= 12., TEXT("neutral cadence"));
			FirstGear();
			Expect(S.CutSerial == 0, TEXT("reset cut count"));
			// Begin just below redline, synchronized in first and with the lever released.
			Model.State.Rpm = 9800.;
			Model.State.Omega = S.Rpm * UE_DOUBLE_PI / 30.;
			Speed = S.Omega * RadiusM / (77./40. * Gears[0] * 43./16.);
			Input.Clutch = 0.f;
			Input.Throttle = 1.f;
			const double LoadedHz = Measure();
			Expect(LoadedHz >= 7. && LoadedHz <= 10., TEXT("first gear cadence"));
			UE_LOG(LogTemp, Display, TEXT("ManualTest idle min=%.2f max=%.2f cutHz neutral=%.2f first=%.2f"),
				Low, High, FreeHz, LoadedHz);
		}

		void CheckGears()
		{
			const auto& S = Model.State;
			FirstGear();
			auto Reject = [&](ERiderEvent Event, const TCHAR* Name)
			{
				const int32 Previous = S.Gear;
				const int32 Rejected = S.Rejected;
				Tap(Event);
				Expect(S.Gear == Previous && S.Rejected == Rejected + 1, Name);
			};
			Reject(ERiderEvent::Down, TEXT("first end stop"));
			Tap(ERiderEvent::Up);
			Hold(15);
			Expect(S.Gear == 0, TEXT("first to neutral at rest"));
			Tap(ERiderEvent::Up);
			Reject(ERiderEvent::Up, TEXT("shift in progress"));
			Hold(15);
			Expect(S.Gear == 2, TEXT("neutral to second"));
			Tap(ERiderEvent::Down);
			Hold(15);
			Expect(S.Gear == 0, TEXT("second to neutral at rest"));
			Input.Clutch = 0.f;
			Reject(ERiderEvent::Down, TEXT("released clutch"));

			// Start each shift at the same road speed, within the common range of all six ratios.
			// Release immediately after requesting to isolate torque interruption from lever input.
			double Worst = 0.;
			auto Select = [&](ERiderEvent Event, int32 Target)
			{
				Speed = 16.5;
				Input.Throttle = 0.f;
				Input.Clutch = 1.f;
				const double Expected = Speed - Dt * (RollingN + DragFactor * Speed * Speed) / EffectiveKg;
				Tap(Event);
				Expect(S.Gear == Target && S.ShiftSteps > 0 && FMath::Abs(Speed - Expected) < 1.e-6,
					TEXT("selection without impulse"));
				Input.Clutch = 0.f;
				Hold(11);
				Expect(S.ClutchNm == 0., TEXT("shift cut duration"));
				Input.Throttle = .25f;
				int32 Locked = 0;
				for (int32 I = 0; I < 180 && Locked < 24; ++I)
				{
					Tick();
					Locked = S.bLocked ? Locked + 1 : 0;
					if (!S.bLocked) continue;
					const double Total = 77./40. * Gears[Target-1] * 43./16.;
					const double WheelRpm = Speed * 30. / (RadiusM * UE_DOUBLE_PI);
					Worst = FMath::Max(Worst, FMath::Abs(S.Rpm / (WheelRpm * Total) - 1.));
				}
				Expect(Locked == 24 && S.bRunning && S.Gear == Target && Worst < .01, TEXT("locked stock reduction"));
			};
			Select(ERiderEvent::Down, 1);
			for (int32 Gear = 2; Gear <= 6; ++Gear) Select(ERiderEvent::Up, Gear);
			Input.Clutch = 1.f;
			Reject(ERiderEvent::Up, TEXT("sixth end stop"));
			for (int32 Gear = 5; Gear >= 2; --Gear) Select(ERiderEvent::Down, Gear);
			Speed = 25.;
			Input.Clutch = 1.f;
			Reject(ERiderEvent::Down, TEXT("overrev downshift"));
			Select(ERiderEvent::Down, 1);
			UE_LOG(LogTemp, Display, TEXT("ManualTest M06 maxRatioFractionError=%.9f rejected=%d"), Worst, S.Rejected);
		}

		double Stop(float Front, float Rear)
		{
			Reset();
			const auto& S = Model.State;
			Speed = 26.8224; // 60 mph, neutral
			Input.FrontBrake = Front;
			Input.RearBrake = Rear;
			const double BrakeN = EffectiveKg * (6.2 * Front + 3.2 * Rear);
			// Continuous level-road solution to m v dv/dx = -(F0 + k v²), independent of Step.
			const double Reference = EffectiveKg / (2. * DragFactor)
				* FMath::Loge(1. + DragFactor * Speed * Speed / (RollingN + BrakeN));
			double Distance = 0., TotalJ = 0.;
			bool bMonotonic = true, bChannels = true;
			for (int32 I = 0; I < 24000 && Speed > 0.; ++I)
			{
				const double Before = Speed;
				Tick();
				bMonotonic &= Speed <= Before && S.BrakeJ >= 0.;
				bChannels &= FMath::Abs(S.FrontNm - EffectiveKg * RadiusM * 6.2 * Front) < .001 &&
					FMath::Abs(S.RearNm - EffectiveKg * RadiusM * 3.2 * Rear) < .001;
				Distance += .5 * (Before + Speed) * Dt;
				TotalJ += S.BrakeJ;
			}
			Expect(Speed == 0. && bMonotonic && bChannels, TEXT("brake channels and coast to rest"));
			Expect(FMath::Abs(Distance - Reference) < .15, TEXT("continuous stopping distance"));
			Expect(FMath::Abs(TotalJ - BrakeN * Distance) < 1., TEXT("brake work"));
			Hold(24);
			Expect(Speed == 0. && S.BrakeJ == 0., TEXT("hold without reversal"));
			UE_LOG(LogTemp, Display, TEXT("ManualTest M07 front=%.1f rear=%.1f stopM=%.4f referenceM=%.4f brakeJ=%.2f"),
				Front, Rear, Distance, Reference, TotalJ);
			return Distance;
		}

		void CheckBrakes()
		{
			const double Coast = Stop(0.f, 0.f);
			const double Front = Stop(1.f, 0.f);
			const double Rear = Stop(0.f, 1.f);
			const double Both = Stop(1.f, 1.f);
			Expect(Both < Front && Front < Rear && Rear < Coast, TEXT("stop ranking"));

			FirstGear();
			Speed = 10.;
			Input.Clutch = 0.f;
			Input.Throttle = .4f;
			Hold(72);
			Expect(Model.State.bLocked, TEXT("braking precondition"));
			const double Before = Speed;
			Input.FrontBrake = Input.RearBrake = 1.f;
			Tick();
			const auto& S = Model.State;
			Expect(S.DriveNm > 0. && S.ClutchNm > 0. && S.FrontNm > 0. && S.RearNm > 0. && S.BrakeJ > 0. &&
				Speed < Before, TEXT("braking against throttle"));
		}
	};
}

bool VerifyManualDrive()
{
	ManualChecks::FBench Bench;
	Bench.CheckClutch();
	Bench.CheckInhibit();
	Bench.CheckIdleAndLimiter();
	Bench.CheckGears();
	Bench.CheckBrakes();
	UE_LOG(LogTemp, Display, TEXT("ManualTest model steps=%d failures=%d"), Bench.Steps, Bench.Failures);
	return Bench.Failures == 0;
}
#endif
