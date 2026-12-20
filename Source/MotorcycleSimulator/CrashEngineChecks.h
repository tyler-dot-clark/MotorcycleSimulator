#pragma once

#if WITH_DEV_AUTOMATION_TESTS
#include "ManualDrive.h"
#include "EngineVoice.h"

// Called by the existing development-only live County crash harness.
namespace CrashEngineChecks
{
	inline bool Verify()
	{
		using EStop=FCrashEngine::EStop;
		FManualDrive Drive;
		auto& S=Drive.State;
		const auto& C=Drive.CrashEngine;
		int32 Failures=0, Checks=0;
		auto Expect=[&](bool Pass,const TCHAR* Name)
		{
			++Checks;
			if (!Pass)
			{
				++Failures;
				UE_LOG(LogTemp,Error,TEXT("CrashEngine %s rpm=%.1f tiltSec=%.4f floodSec=%.4f stop=%d"),
					Name,S.Rpm,C.OverturnSeconds,C.WaterSeconds,int(C.Stop));
			}
		};
		auto Hold=[&](int32 Ticks,double Roll,double Depth=0.)
		{
			const FQuat Q=FRotator(0.,0.,Roll).Quaternion();
			for (int32 I=0; I<Ticks; ++I) Drive.StepCrash(Q,Depth);
		};
		auto Begin=[&]()
		{
			Drive.Reset();
			Drive.CommitCrash();
		};
		FRiderCommands Input;
		Input.bValid=Input.bSteeringValid=true;
		const ERiderEvent Start[]={ERiderEvent::Start};
		const ERiderEvent Both[]={ERiderEvent::Start,ERiderEvent::Kill};

		Hold(200,180.,1.);
		Expect(!C.bCommitted && !C.bOverturned && S.bRunning && S.Rpm==1350.,TEXT("no sensor on recoverable path"));
		S.Gear=2;
		S.Ratio=11.;
		S.bLocked=true;
		S.CapacityNm=100.;
		S.DriveNm=50.;
		S.ClutchNm=45.;
		S.Rpm=6200.;
		S.Omega=S.Rpm*UE_DOUBLE_PI/30.;
		Drive.Wheels.Rear.Omega=15.;
		auto Free=Drive;
		Free.State.CapacityNm=0.;
		Free.CommitCrash();
		Drive.CommitCrash();
		Expect(S.bRunning && !S.bLocked && !S.DriveNm && !S.ClutchNm && !S.CapacityNm &&
			FMath::Abs(S.Rpm-6200.)<.001,TEXT("disconnect without rpm jump"));
		Free.StepCrash(FQuat::Identity,0.);
		Hold(1,0.);
		Expect(S.Rpm<Free.State.Rpm && Free.State.Rpm<6200. && Drive.Wheels.Rear.Omega==15.,
			TEXT("disconnected drag changes crank only"));
		Input.Throttle=1.f;
		Drive.Step(15.,Input,Start);
		Hold(720,0.);
		Expect(S.bRunning && S.Rpm>1170. && S.Rpm<1450. && !S.DriveNm && !S.ClutchNm &&
			Drive.Wheels.Rear.Omega==15.,TEXT("upright idle under held trigger"));
		Drive.Step(15.,Input,Both);
		Hold(100,90.);
		Expect(S.bKilled && !S.bRunning && !S.Rpm && C.Stop==EStop::Manual,TEXT("manual priority"));
		Drive.Step(0.,Input,Start);
		Expect(!S.CrankSteps,TEXT("no starter during crash"));

		Begin();
		Hold(59,-82.);
		Expect(S.bRunning && C.bOverturned,TEXT("tip delay"));
		Drive.CommitCrash();
		Hold(1,-82.);
		Expect(S.bKilled && !S.bRunning && S.Rpm>0. && C.Stop==EStop::Turnover,TEXT("turnover cuts ignition once"));
		Hold(120,0.);
		Expect(S.bKilled && !S.Rpm && C.Stop==EStop::Turnover,TEXT("upright cannot reignite"));
		Begin();
		Hold(20,69.);
		Hold(20,64.);
		Hold(20,71.);
		Expect(C.Stop==EStop::Turnover,TEXT("switch hysteresis"));
		Begin();
		Hold(24,180.);
		Hold(25,0.);
		Expect(!C.bOverturned && !C.OverturnSeconds,TEXT("aborted tumble"));
		Hold(45,180.);
		Expect(S.bRunning && C.Stop==EStop::None,TEXT("discontinuous tilt"));
		Hold(40,180.);
		Expect(C.Stop==EStop::Turnover,TEXT("sustained inversion"));

		Begin();
		Hold(240,30.,.01);
		Hold(12,30.,.3);
		Expect(S.bRunning && S.IntakeDistress>0. && S.Rpm<1350.,TEXT("intake response"));
		Hold(60,0.);
		Expect(S.bRunning && !C.Distress && !S.IntakeDistress && !C.WaterSeconds,TEXT("clear shallow water"));
		Hold(28,0.,.4);
		Expect(S.bRunning && S.IntakeDistress>0.,TEXT("progressive flooding"));
		Hold(1,0.,.4);
		Expect(!S.bRunning && S.bKilled && C.Stop==EStop::Water,TEXT("intake shutdown"));
		Hold(120,180.);
		Expect(!S.Rpm && C.Stop==EStop::Water,TEXT("first shutdown owns reason"));

		Begin();
		Hold(35,88.);
		Drive.Recover();
		Expect(!C.bCommitted && S.bKilled && !S.bRunning && !S.Gear && !S.Rpm,TEXT("early recovery parked"));
		Drive.Step(0.,Input);
		Expect(!S.bRunning && !S.CrankSteps,TEXT("held trigger cannot restart"));
		Input.Throttle=0.f;
		Drive.Step(0.,Input,Start);
		for (int32 I=1; I<36; ++I) Drive.Step(0.,Input);
		Expect(S.bRunning && !S.bKilled && S.Rpm>1200.,TEXT("deliberate restart"));
		Drive.ResetOff();
		Drive.Step(0.,Input,Start);
		Drive.CommitCrash();
		Hold(120,0.);
		Expect(!S.bRunning && !S.CrankSteps && !S.Rpm,TEXT("cranking cancelled"));
		Expect(VerifyCrashEngineVoice(),TEXT("recorded or fallback voice and tail"));
		UE_LOG(LogTemp,Display,TEXT("CrashEngine checks=%d failures=%d"),Checks,Failures);
		return !Failures;
	}
}
#endif
