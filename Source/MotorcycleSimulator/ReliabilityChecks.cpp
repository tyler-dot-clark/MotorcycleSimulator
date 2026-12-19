#include "SimulationClock.h"
#include "RiderActuators.h"
#include "ManualDrive.h"
#include "MT07Reference.h"
#include "CourseEvaluation.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace Reliability20
{
	constexpr double Dt=FEngineModel::StepSeconds;
	double Frame(int32 Rate,int32 Index)
	{
		constexpr double Pattern[]={.003,.015,.027,.005,.011,.017,.022}; // 100 ms
		return Rate ? 1./Rate : Pattern[Index%UE_ARRAY_COUNT(Pattern)];
	}

	bool Accounting()
	{
		FSimulationClock Aborted;
		Aborted.Cancel(Aborted.Consume(.5));
		if (Aborted.Total.Executed || Aborted.Total.Discarded!=60) return false;
		for (int32 Rate : {30,60,90,120,144,0})
		{
			FSimulationClock C;
			const int32 Frames=Rate ? Rate*10 : 700;
			int32 Empty=0;
			for (int32 I=0;I<Frames;++I)
			{
				Empty+=!C.Consume(Frame(Rate,I));
				if (C.Fraction<0. || C.Fraction>=1. || C.Total.Requested!=C.Total.Executed+C.Total.Discarded ||
					FMath::Abs(C.Total.Wall/Dt-C.Total.Requested-C.Fraction)>1.e-8) return false;
			}
			if (C.Total.Executed!=1200 || C.Total.Discarded || C.Startup.Executed+C.Warm.Executed!=1200 ||
				((Rate==144 || !Rate) && !Empty)) return false;
		}
		FSimulationClock C;
		if (C.Consume(.1)!=8 || C.Consume(.234)!=8 || C.Consume(.5)!=8 || C.Total.Requested!=100 ||
			C.Total.Discarded!=76 || C.Total.MaxFrame!=.5 || C.Total.MaxConsecutive!=3 ||
			FMath::Abs(C.Fraction-.08)>1.e-8 || C.Consume(0.) || C.Consume(-1.)) return false;
		C.Pause();
		if (C.Total.Consecutive || C.Consume(Dt)!=1 || C.Total.Executed!=25) return false;
		C.Recover();
		if (C.Fraction!=0. || FMath::Abs(C.ResetSeconds/Dt-.08)>1.e-8 || C.Consume(.95*Dt)!=0) return false;
		if (C.Consume(4.*Dt)!=4) return false;
		C.Cancel(3); // Ended the batch after leaving pavement.
		if (C.Total.Executed!=26 || C.Total.Discarded!=79 || C.Total.Requested!=105 ||
			FMath::Abs((C.Total.Wall-C.ResetSeconds)/Dt-C.Total.Requested-C.Fraction)>1.e-8) return false;
		UE_LOG(LogTemp,Display,TEXT("Timing20 rates=5 variable=1 stepsPerRun=1200 hitchesMs=100/234/500 requested=100 executed=24 discarded=76 fraction=0.08 boundedRecovery=1"));
		return true;
	}

	bool Controls()
	{
		FRiderCommands Input;
		Input.bValid=true;
		FRiderActuators A;
		A.bBalance=A.bManual=true;
		A.KeyFront=A.KeyRear=A.KeyThrottle=Input.Clutch=1.f;
		FSimulationClock Clock;
		FRiderCommands U;
		const int32 Count=Clock.Consume(.5);
		for (int32 I=0;I<Count;++I) U=A.Step(Input);
		if (FMath::Abs(U.Throttle-.6f)>.00001f || FMath::Abs(U.Clutch-8.f/9.f)>.00001f ||
			FMath::Abs(U.FrontBrake-8.f/54.f)>.00001f || U.FrontBrake!=U.RearBrake) return false;
		A.Reset();
		A.bUsbThrottle=A.bUsbClutch=A.bUsbFront=A.bUsbRear=true;
		Input.Throttle=.23f; Input.Clutch=.73f; Input.FrontBrake=.32f; Input.RearBrake=.45f;
		U=A.Step(Input);
		return U.Throttle==Input.Throttle && U.Clutch==Input.Clutch &&
			U.FrontBrake==Input.FrontBrake && U.RearBrake==Input.RearBrake;
	}

	struct FSample
	{
		double Rpm, Acceleration, Speed, Distance, Gap, Lean, Bars;
		float Clutch, Front, Rear, Throttle;
		int32 Gear;
		bool bStalled, bAir;
		bool operator==(const FSample&) const = default;
	};

	// A timestamp is the zero-based fixed tick. Render batches may contain
	// many transitions. No controller polling, actor motion or road noise.
	bool Replay(int32 Rate, TArray<FSample>& Trace, const int32 CutTick)
	{
		FSimulationClock Clock;
		FRiderActuators A;
		A.bManual=A.bBalance=true;
		A.Gas=A.Pull=1.f;
		FManualDrive Model;
		Model.bCoupled=Model.bRoadModel=Model.bUseWheels=Model.bUseBalance=true;
		Model.State.Gear=2;
		Model.State.Rpm=9900.;
		Model.State.Omega=9900.*UE_DOUBLE_PI/30.;
		double V=30.*.44704;
		Model.Wheels.Front.Omega=V/WheelDynamics::FrontRadiusM;
		Model.Wheels.Rear.Omega=V/MT07::RadiusM;
		int32 Release=0, Landing=0, Stall=0, Shift=0;
		double Gap=0., Distance=0., BrakeStart=0., Stop=0., PeakLean=0.;
		constexpr int32 Length=1100;
		int32 N=0;
		for (int32 F=0;N<Length && F<2000;++F)
		{
			const int32 Batch=Clock.Consume(Frame(Rate,F));
			for (int32 I=0;I<Batch && N<Length;++I,++N)
			{
				FRiderCommands Input;
				Input.bValid=Input.bSteeringValid=true;
				Input.Clutch=N<120 || N>=CutTick ? 1.f : 0.f;
				A.bRapid=N>=120 && N<CutTick;
				A.KeyThrottle=N<CutTick ? 1.f : 0.f;
				Input.Steer=N>=360 && N<420 ? .25f : 0.f;
				A.KeyFront=N>=480 ? 1.f : N>=400 ? .25f : 0.f;
				A.KeyRear=N>=465 ? .55f : 0.f;
				if (N==400) BrakeStart=Distance;
				if (N==900)
				{
					if (V!=0.) return false;
					Model.Reset();
					A.Reset();
				}
				// Stationary exercise. Pull, select first, hold release with X
				// overriding Z and drop against the applied front brake.
				if (N>=900)
				{
					Input.Clutch=N<948 ? 1.f : 0.f;
					A.bHold=N>=948 && N<960;
					A.bRapid=true;
				}
				// Match the original comparison fixture's instantaneous removal of drive.
				// Return to the keyboard after the landing and settle the pull.
				A.bUsbClutch=A.bUsbThrottle=N>=CutTick && N<300;
				if (N==300) { A.Reset(); A.Pull=1.f; }
				const auto U=A.Step(Input);
				if (A.bHold && U.Clutch!=1.f) return false;
				const ERiderEvent Down=ERiderEvent::Down;
				const double Next=Model.Step(V,U,N==924 ? TConstArrayView<ERiderEvent>(&Down,1) : TConstArrayView<ERiderEvent>());
				if (N>=120) { V=Next; Distance+=V*Dt; }
				const auto& W=Model.Wheels;
				const auto& B=Model.Balance.State;
				if (B.bFallen) return false;
				Trace.Add(FSample{Model.State.Rpm,W.AccelMps2,V,Distance,W.Front.GapM,B.RollRad,B.BarRad,
					U.Clutch,U.FrontBrake,U.RearBrake,U.Throttle,Model.State.Gear,Model.State.bStalled,!W.Front.bContact});
				if (N>=120 && !Release && !U.Clutch) Release=N+1-120;
				Gap=FMath::Max(Gap,W.Front.GapM);
				if (Gap>0. && W.Front.bContact && !Landing) Landing=N;
				PeakLean=FMath::Max(PeakLean,FMath::Abs(B.RollRad));
				if (N>=400 && V==0. && !Stop) Stop=Distance-BrakeStart;
				if (!Shift && Model.State.Gear==1) Shift=N;
				if (!Stall && Model.State.bStalled) Stall=N;
			}
		}
		UE_LOG(LogTemp,Display,TEXT("Playback20 rate=%d steps=%d leverMs=%.3f gapMm=%.3f landing=%d cut=%d leanDeg=%.3f stopM=%.4f shift=%d stall=%d"),
			Rate,N,Release*Dt*1000.,Gap*1000.,Landing,CutTick,FMath::RadiansToDegrees(PeakLean),Stop,Shift,Stall);
		return N==Length && Release==10 && Gap>.15 && Landing>CutTick && Stop>0. &&
			PeakLean>.005 && Shift==924 && Stall>960 && !Clock.Total.Discarded;
	}
}

bool VerifyReliability20()
{
	using namespace Reliability20;
	if (!Accounting() || !Controls() || !CheckCourseEvaluation()) return false;
	constexpr int32 Cut=200; // Reference withdrawal timestamp, identical on every pass.
	TArray<FSample> Reference;
	if (!Replay(120,Reference,Cut)) return false;
	for (int32 Rate : {30,60,90,144,0})
	{
		TArray<FSample> Trial;
		if (!Replay(Rate,Trial,Cut) || Trial!=Reference) return false;
	}
	UE_LOG(LogTemp,Display,TEXT("Reliability20 PASSED"));
	return true;
}
#endif
