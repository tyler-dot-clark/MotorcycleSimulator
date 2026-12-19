#include "EngineBench.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MotorcyclePawn.h"
#include "PracticeGameMode.h"
#include "RiderController.h"
#include "UnrealClient.h"
#include <limits>

namespace EngineVerification
{
	constexpr int32 Hz = 120;
	static_assert(FEngineModel::StepSeconds == 1. / Hz);
	constexpr int32 StepCount = 24 * Hz;
	constexpr int32 Mutation = 6 * Hz;

	struct FCommand
	{
		double Throttle;
		double LoadNm;
		int32 Event;
		bool operator==(const FCommand&) const = default;
	};

	FCommand CommandAt(int32 Index)
	{
		if (Index < 5 * Hz) return {0., 0., 0};
		if (Index < 7 * Hz) return {(Index - 5 * Hz + 1) / (2. * Hz), 0., 1};
		if (Index < 10 * Hz) return {1., 0., 2};
		if (Index < 16 * Hz) return {0., 0., 3};
		if (Index < 17 * Hz) return {0., 2., 4};
		return {0., 0., 5};
	}

	struct FRecord
	{
		FCommand Input;
		FEngineSample State;
		bool operator==(const FRecord&) const = default;
	};

	using FTrace = TArray<FRecord>;

	// Preallocate the complete bounded recording. The model has no logging or file I/O.
	bool Replay(FEngineModel& Model, const TArray<FCommand>& Commands, int32 Rate, FTrace& Trace)
	{
		FSimulationClock Clock;
		Trace.Reset(StepCount);
		for (int32 Frame = 0; Frame < 24 * Rate; ++Frame)
		{
			const int32 Count = Clock.Consume(1. / Rate);
			if (Count != Hz / Rate) return false;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const FCommand& Input = Commands[Trace.Num()];
				if (!Model.Step(Input.Throttle, Input.LoadNm)) return false;
				Trace.Add(FRecord{Input, Model.Read()});
			}
		}
		return Trace.Num() == StepCount && Clock.DroppedSteps() == 0;
	}

	int32 FirstDifference(const FTrace& A, const FTrace& B)
	{
		const int32 Common = FMath::Min(A.Num(), B.Num());
		for (int32 Index = 0; Index < Common; ++Index)
		{
			if (A[Index] != B[Index]) return Index;
		}
		return A.Num() == B.Num() ? INDEX_NONE : Common;
	}

	bool Export(const FTrace& Trace)
	{
		const FString Folder = FPaths::ProjectSavedDir() / TEXT("Automation/EngineBench");
		if (!IFileManager::Get().MakeDirectory(*Folder, true)) return false;
		FString Csv = TEXT("Step,TimeSeconds,Throttle,LoadNm,DriveNm,IdleNm,DragNm,NetNm,OmegaRadSec,Rpm,Limiter,Clamped,WheelTorqueNm,ConfigId,Valid,EventSequence\n");
		Csv.Reserve(Trace.Num() * 200);
		for (int32 Index = 0; Index < Trace.Num(); ++Index)
		{
			const auto& S = Trace[Index].State;
			Csv.Appendf(TEXT("%d,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%d,%d,%.9f,mt07-us-2019-v2,1,%d\n"),
				Index, (Index + 1.) / Hz, S.Throttle, S.LoadNm, S.DriveNm, S.IdleNm, S.DragNm, S.NetNm,
				S.OmegaRadSec, S.Rpm, int32(S.bLimiter), int32(S.bClamped), S.WheelTorqueNm, Trace[Index].Input.Event);
		}
		return FFileHelper::SaveStringToFile(Csv, *(Folder / TEXT("Sweep.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	bool CheckShaft()
	{
		FEngineModel Model;
		FEngineParameters Params;
		Params.InertiaKgM2 = 1.;
		Params.IdleRpm = 100. * 30. / UE_DOUBLE_PI;
		Params.bControlsEnabled = false;
		if (!Model.Reset(Params)) return false;
		for (int32 Index = 0; Index < Hz; ++Index)
		{
			if (!Model.Step(0., -10.)) return false;
		}
		const double Peak = Model.Read().OmegaRadSec;
		for (int32 Index = 0; Index < Hz; ++Index)
		{
			if (!Model.Step(0., 10.)) return false;
		}
		const FEngineSample End = Model.Read();
		UE_LOG(LogTemp, Display, TEXT("EngineTest shaft peak=%.9f return=%.9f rad/s"), Peak, End.OmegaRadSec);
		if (!FMath::IsNearlyEqual(Peak, 110., .001) || !FMath::IsNearlyEqual(End.OmegaRadSec, 100., .001)) return false;

		const double Nan = std::numeric_limits<double>::quiet_NaN();
		const double Infinity = std::numeric_limits<double>::infinity();
		Params.InertiaKgM2 = 0.;
		if (Model.Reset(Params) || Model.Step(Nan, 0.) || Model.Step(0., Infinity)) return false;
		Params.InertiaKgM2 = Nan;
		if (Model.Reset(Params) || Model.Read() != End) return false;
		Params = FEngineParameters{};
		Params.bControlsEnabled = false;
		Params.PeakNetTorqueNm = Infinity;
		if (Model.Reset(Params) || Model.Read() != End) return false;
		Params.PeakNetTorqueNm = 68.;
		Params.ResumeRpm = Params.CutRpm;
		if (Model.Reset(Params) || Model.Read() != End) return false;
		if (!Model.Step(2., -101.) || Model.Read().Throttle != 1. || Model.Read().LoadNm != -100. || !Model.Read().bClamped) return false;
		if (!Model.Step(-1., 101.) || Model.Read().Throttle != 0. || Model.Read().LoadNm != 100. || !Model.Read().bClamped) return false;
		// Drive the isolated shaft against each numeric guard using a bounded external torque.
		Params.ResumeRpm = FEngineParameters{}.ResumeRpm;
		if (!Model.Reset(Params)) return false;
		for (int32 Index = 0; Index < 2 * Hz; ++Index)
		{
			if (!Model.Step(0., -100.)) return false;
		}
		if (!Model.Read().bClamped || !FMath::IsNearlyEqual(Model.Read().Rpm, 20000., .001)) return false;
		for (int32 Index = 0; Index < 2 * Hz; ++Index)
		{
			if (!Model.Step(0., 100.)) return false;
		}
		return Model.Read().bClamped && Model.Read().Rpm == 0.;
	}

	bool CheckReference()
	{
		const FEngineParameters P;
		double PeakNm = 0., PeakKw = 0.;
		int32 TorqueRpm = 0, PowerRpm = 0;
		for (int32 Rpm = 0; Rpm <= 10000; ++Rpm)
		{
			const double Nm = P.FullThrottleNm(Rpm);
			const double Kw = Nm * Rpm * UE_DOUBLE_PI / 30000.;
			if (!FMath::IsFinite(Nm) || Nm < 0.) return false;
			if (Nm > PeakNm) { PeakNm = Nm; TorqueRpm = Rpm; }
			if (Kw > PeakKw) { PeakKw = Kw; PowerRpm = Rpm; }
		}
		UE_LOG(LogTemp, Display, TEXT("EngineTest crank peakNm=%.3f at %d peakKw=%.3f at %d"),
			PeakNm, TorqueRpm, PeakKw, PowerRpm);
		if (TorqueRpm != 6500 || PowerRpm != 9000 || FMath::Abs(PeakNm - 68.) > .01
			|| FMath::Abs(PeakKw - 55.) > .01) return false;

		// Confirm the shaft actually gets the rated net curve without a second drag deduction.
		FEngineModel Model;
		for (int32 Index = 0; Index < 2 * Hz; ++Index)
		{
			const double Rpm = Model.Read().Rpm;
			if (!Model.Step(1., 0.)) return false;
			if (Model.Read().bLimiter) return Rpm >= 10000.;
			if (!FMath::IsNearlyEqual(Model.Read().NetNm, P.FullThrottleNm(Rpm), 1.e-8)) return false;
		}
		return false;
	}

	bool CheckSweep(const FTrace& Trace)
	{
		const FEngineParameters P;
		double Peak = 0.;
		double PreviousRpm = P.IdleRpm;
		double Low = P.IdleRpm, High = P.IdleRpm, Sum = 0.;
		int32 Cuts = 0, Resumes = 0;
		bool bCut = false;
		for (int32 Index = 0; Index < Trace.Num(); ++Index)
		{
			const auto& S = Trace[Index].State;
			if (!FMath::IsFinite(S.Rpm) || S.Rpm < 0. || S.Rpm > P.CutRpm + 75. || S.WheelTorqueNm != 0. || S.bClamped) return false;
			if ((Index < 5 * Hz || Index >= 22 * Hz) && FMath::Abs(S.Rpm - P.IdleRpm) > .05 * P.IdleRpm) return false;
			if (Index < 5 * Hz)
			{
				Low = FMath::Min(Low, S.Rpm);
				High = FMath::Max(High, S.Rpm);
				Sum += S.Rpm;
			}
			if (S.bLimiter && (S.DriveNm != 0. || S.IdleNm != 0. || S.NetNm >= 0.)) return false;
			if (S.bLimiter != (bCut ? PreviousRpm > P.ResumeRpm : PreviousRpm >= P.CutRpm)) return false;
			if (S.bLimiter != bCut)
			{
				if (S.bLimiter) ++Cuts;
				else ++Resumes;
				bCut = S.bLimiter;
			}
			if (S.CutSerial != uint32(Cuts)) return false;
			PreviousRpm = S.Rpm;
			Peak = FMath::Max(S.Rpm, Peak);
		}
		const double Before = Trace[16 * Hz - 1].State.Rpm;
		const double Loaded = Trace[17 * Hz - 1].State.Rpm;
		const double Mean = Sum / (5 * Hz);
		const double CutHz = (Trace[10 * Hz - 1].State.CutSerial - Trace[8 * Hz - 1].State.CutSerial) / 2.;
		UE_LOG(LogTemp, Display, TEXT("EngineTest idle min=%.2f mean=%.2f max=%.2f limiterHz=%.2f"),
			Low, Mean, High, CutHz);
		if (High - Low < 50. || FMath::Abs(Mean - P.IdleRpm) > 10. || CutHz < 9.5 || CutHz > 12.) return false;
		UE_LOG(LogTemp, Display, TEXT("EngineTest sweep peakRpm=%.3f cuts=%d resumes=%d preLoad=%.3f loaded=%.3f recovered=%.3f"),
			Peak, Cuts, Resumes, Before, Loaded, PreviousRpm);
		return Cuts > 0 && Cuts == Resumes && FMath::Abs(Before - P.IdleRpm) < 75. && Before - Loaded > 50.
			&& Loaded > .85 * P.IdleRpm;
	}

	bool VerifyModel()
	{
		if (!CheckShaft() || !CheckReference()) return false;
		FSimulationClock Hitch;
		const int32 Executed = Hitch.Consume(.234);
		UE_LOG(LogTemp, Display, TEXT("EngineTest hitch requested=%d executed=%d dropped=%d fraction=%.3f"),
			Executed + Hitch.DroppedSteps(), Executed, Hitch.DroppedSteps(), Hitch.Fraction);
		if (Executed != 8 || Hitch.DroppedSteps() != 20 || !FMath::IsNearlyEqual(Hitch.Fraction, .08, .000001)
			|| Hitch.Consume(0.) != 0 || Hitch.Consume(.008) != 1) return false;

		TArray<FCommand> Commands;
		Commands.Reserve(StepCount);
		for (int32 Index = 0; Index < StepCount; ++Index) Commands.Add(CommandAt(Index));
		FEngineModel Model;
		FTrace Reference, Trial;
		if (!Replay(Model, Commands, Hz, Reference) || !CheckSweep(Reference)) return false;
		for (int32 Rate : {30, 60, 120})
		{
			if (!Model.Reset() || !Replay(Model, Commands, Rate, Trial)) return false;
			const int32 Mismatch = FirstDifference(Reference, Trial);
			UE_LOG(LogTemp, Display, TEXT("EngineTest rate=%d steps=%d firstDifference=%d"), Rate, Trial.Num(), Mismatch);
			if (Mismatch != INDEX_NONE) return false;
		}
		Commands[Mutation].Throttle = 0.;
		if (!Model.Reset() || !Replay(Model, Commands, 60, Trial)) return false;
		const int32 Detected = FirstDifference(Reference, Trial);
		UE_LOG(LogTemp, Display, TEXT("EngineTest injected=%d detected=%d"), Mutation, Detected);
		return Detected == Mutation && Reference[Mutation].State.Rpm != Trial[Mutation].State.Rpm && Export(Reference);
	}

	// Also drive the standalone bench through the same input path as the rider.
	struct FGameCheck
	{
		enum class EPhase { Settle, Rev, Reset, Release, Load, Done };
		EPhase Phase = EPhase::Settle;
		double Time = 0.;
		double Peak = 0.;
		double To6000 = 0., To9000 = 0.;
		bool bCut = false;
		bool bCaptured = false;
		FTransform Start;

		void Finish(bool bOk, const TCHAR* Detail)
		{
			if (!bOk) UE_LOG(LogTemp, Error, TEXT("EngineTest failure in phase %d: %s"), int32(Phase), Detail);
			Phase = EPhase::Done;
			UE_LOG(LogTemp, Display, TEXT("EngineTest %s failures=%d"), bOk ? TEXT("PASSED") : TEXT("FAILED"), bOk ? 0 : 1);
			FPlatformMisc::RequestExitWithStatus(false, bOk ? 0 : 1);
		}

		void Tick(UWorld* World, float Dt)
		{
			if (Phase == EPhase::Done) return;
			auto* PC = Cast<ARiderController>(World->GetFirstPlayerController());
			const auto* Bike = PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
			const auto* Bench = Bike ? Bike->GetEngineBench() : nullptr;
			if (!Bench || PC->GetTuning() || Bench->Clock.DroppedSteps()) return Finish(false, TEXT("bench setup or clock"));
			if (Time == 0. && Phase == EPhase::Settle) Start = Bike->GetActorTransform();
			const auto& S = Bench->Engine.Read();
			if (!Start.Equals(Bike->GetActorTransform()) || Bike->GetRide().GetSpeedKmh() != 0.
				|| S.WheelTorqueNm != 0. || Bike->GetStage() != ECourseStage::RightGate)
			{
				return Finish(false, TEXT("motion or scoring in neutral"));
			}
			auto Key = [PC](FKey K, bool bDown)
			{
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(K, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f));
			};
			auto Next = [this](EPhase P) { Phase = P; Time = 0.; };
			Time += Dt;
			switch (Phase)
			{
			case EPhase::Settle:
				if (Time < 1.) return;
				if (PC->IsAwaitingNeutral() || !VerifyModel()) return Finish(false, TEXT("analytical or sweep checks"));
				Key(EKeys::W, true);
				Next(EPhase::Rev);
				break;
			case EPhase::Rev:
				Peak = FMath::Max(Peak, S.Rpm);
				bCut |= S.bLimiter;
				if (To6000 == 0. && S.Rpm >= 6000.) To6000 = Time;
				if (To9000 == 0. && S.Rpm >= 9000.) To9000 = Time;
				if (FApp::CanEverRender() && !bCaptured && S.Rpm >= 6000.)
				{
					UE_LOG(LogTemp, Display, TEXT("EngineTest capture rpm=%.3f"), S.Rpm);
					FScreenshotRequest::RequestScreenshot(TEXT("EngineBench"), true, true);
					bCaptured = true;
				}
				if (Time < 5.) return;
				UE_LOG(LogTemp, Display, TEXT("EngineTest W seconds to6000=%.4f to9000=%.4f"), To6000, To9000);
				if (!bCut || S.Throttle != 1. || To6000 <= 0. || To9000 <= To6000 || To9000 > 1.0001)
					return Finish(false, TEXT("throttle response or limiter"));
				Key(EKeys::R, true);
				Next(EPhase::Reset);
				break;
			case EPhase::Reset:
				if (Time < .2) return;
				if (!PC->IsAwaitingNeutral() || Bike->GetResetCount() != 1 || S.Throttle != 0.
					|| S.bLimiter || S.CutSerial || FMath::Abs(S.Rpm - 1350.) > 67.5) return Finish(false, TEXT("held throttle reset"));
				Key(EKeys::W, false);
				Key(EKeys::R, false);
				Next(EPhase::Release);
				break;
			case EPhase::Release:
				if (Time < .2) return;
				if (PC->IsAwaitingNeutral()) return Finish(false, TEXT("neutral rearm"));
				Key(EKeys::S, true);
				Next(EPhase::Load);
				break;
			case EPhase::Load:
				if (Time < 1.) return;
				Key(EKeys::S, false);
				UE_LOG(LogTemp, Display, TEXT("EngineTest game peakRpm=%.3f loadedRpm=%.3f speedKmh=%.3f resets=%d"),
					Peak, S.Rpm, Bike->GetRide().GetSpeedKmh(), Bike->GetResetCount());
				Finish(S.LoadNm == 2. && S.Rpm < 1300. && S.Rpm > 1200., TEXT("test load"));
				break;
			case EPhase::Done: break;
			}
		}
	};
}

void StartEngineVerification(APracticeGameMode* Mode)
{
	const auto Test = MakeShared<EngineVerification::FGameCheck>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode, [Mode, Test](UWorld* World, ELevelTick, float Dt)
	{
		if (World == Mode->GetWorld()) Test->Tick(World, Dt);
	});
}
#endif
