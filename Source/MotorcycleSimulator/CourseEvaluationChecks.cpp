#include "CourseEvaluation.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "EngineModel.h"
#include "SimulationClock.h"

namespace
{
	// Synthetic swept segments exercise the evaluator independently of cone collision and steering.
	struct FPracticeAttempt
	{
		FCourseEvaluation Course;
		FVector Position{2200., -1., 96.};

		void MoveTo(double X, double Y)
		{
			const FVector Start = Position;
			const FVector End(X, Y, Start.Z);
			const int32 Count = FMath::CeilToInt(FVector::Dist2D(Start, End) / 3.);
			for (int32 I = 1; I <= Count; ++I)
			{
				const FVector Next = FMath::Lerp(Start, End, double(I) / Count);
				Course.Step(Position, Next, FVector::Dist2D(Position, Next) * .01 / FEngineModel::StepSeconds, true);
				Position = Next;
			}
		}

		void ApproachBox(double X = 4400., double Y = 1200.)
		{
			MoveTo(2200., 0.);
			MoveTo(3400., 1200.);
			MoveTo(X, Y);
		}

		void Hold(int32 Steps)
		{
			for (int32 I = 0; I < Steps; ++I) Course.Step(Position, Position, 0., true);
		}
	};
}

bool CheckCourseEvaluation()
{
	int32 Checks = 0, Failed = 0;
	auto Check = [&](bool bPass, const TCHAR* Case)
	{
		++Checks;
		if (!bPass)
		{
			++Failed;
			UE_LOG(LogTemp, Error, TEXT("CourseEvaluation FAIL %s"), Case);
		}
	};
	using E = ECourseStage;
	auto First = [](FVector From, FVector To, double Speed = 4., bool bEligible = true)
	{
		FCourseEvaluation Course;
		Course.Step(From, To, Speed, bEligible);
		return Course.GetStage();
	};
	Check(First({2399,-1,96}, {2401,2,96}) == E::LeftGate, TEXT("inside at plane, ends outside"));
	Check(First({2401,-1,96}, {2399,2,96}) == E::RightGate, TEXT("outside at plane, ends inside"));
	Check(First({2000,-1,96}, {2000,0,96}) == E::LeftGate, TEXT("inclusive edge"));
	Check(First({2200,0,96}, {2200,1,96}) == E::RightGate, TEXT("start on plane"));
	Check(First({2200,1,96}, {2200,-1,96}) == E::RightGate, TEXT("wrong direction"));
	Check(First({2200,-1,96}, {2200,1,96}, -2.) == E::RightGate, TEXT("backing across gate"));
	Check(First({3399,1200,96}, {3401,1200,96}) == E::RightGate, TEXT("out of order"));
	Check(First({2200,-1,96}, {2200,1,96}, 0., false) == E::RightGate, TEXT("blocked at gate"));
	Check(First({2200,-100,96}, {2200,100,96}) == E::RightGate, TEXT("teleport across gate"));

	FCourseEvaluation Jump;
	Jump.Step({2200,-1,96}, {2200,1,96}, 2.4, true);
	Jump.Step({3399,1200,96}, {3401,1200,96}, 2.4, true);
	Check(Jump.GetStage() == E::RightGate, TEXT("teleport between gates"));

	FPracticeAttempt Turns;
	Turns.MoveTo(2200., 0.);
	Turns.MoveTo(3399., 1399.);
	Turns.Course.Step(Turns.Position, {3402,1401,96}, -4., true);
	Check(Turns.Course.GetStage() == E::LeftGate, TEXT("backing across second gate"));
	Turns.Course.Step({3402,1401,96}, Turns.Position, 4., true);
	Check(Turns.Course.GetStage() == E::LeftGate, TEXT("wrong direction at second gate"));
	Turns.Course.Step(Turns.Position, {3402,1401,96}, 4., true);
	Check(Turns.Course.GetStage() == E::StopBox, TEXT("second gate interpolation"));

	FPracticeAttempt Attempt;
	Attempt.ApproachBox(4100., 1000.);
	Attempt.Hold(59);
	Check(Attempt.Course.GetStage() == E::StopBox, TEXT("incomplete stop"));
	Attempt.Course.Step(Attempt.Position, Attempt.Position, -.2, true);
	Attempt.Hold(51);
	FSimulationClock Clock;
	Clock.Pause();
	const int32 Paused = Clock.Consume(0.);
	Attempt.Hold(Paused);
	Check(Paused == 0 && Attempt.Course.GetStage() == E::StopBox, TEXT("pause"));
	const int32 Executed = Clock.Consume(.234);
	Attempt.Hold(Executed);
	Check(Executed == 8 && Clock.DroppedSteps() == 20 && Attempt.Course.GetStage() == E::StopBox,
		TEXT("speed threshold resets stop, hitch counts only completed steps"));
	Attempt.Hold(1);
	Check(Attempt.Course.GetStage() == E::Hit, TEXT("60 steps at inclusive box corner"));
	Attempt.Course.Interrupt();
	Check(Attempt.Course.GetStage() == E::Hit, TEXT("completed result retained"));
	Attempt.Course.Reset();
	Check(Attempt.Course.GetStage() == E::RightGate, TEXT("clear result"));

	FPracticeAttempt Miss;
	Miss.ApproachBox(4700.01, 1200.);
	Miss.Hold(60);
	Check(Miss.Course.GetStage() == E::Miss, TEXT("outside box"));

	FPracticeAttempt Partial;
	Partial.ApproachBox();
	Partial.Hold(59);
	auto Sliding = Partial;
	Sliding.Course.Step(Sliding.Position, Sliding.Position + FVector(0., .25, 0.), .1, true);
	Check(Sliding.Course.GetStage() == E::StopBox, TEXT("lateral motion interrupts stop"));
	auto Reset = Partial;
	Reset.Course.Reset();
	Reset.Hold(60);
	Check(Reset.Course.GetStage() == E::RightGate, TEXT("reset cannot retain partial stop"));
	auto Lost = Partial;
	Lost.Course.Interrupt();
	Lost.Hold(60);
	Check(Lost.Course.GetStage() == E::RightGate, TEXT("interrupted on a zero-step frame"));
	auto Moved = Partial;
	Moved.Position.X += 10.;
	Moved.Hold(60);
	Check(Moved.Course.GetStage() == E::RightGate, TEXT("discontinuous pose between steps"));
	Partial.Course.Step(Partial.Position, Partial.Position, 0., false);
	Partial.Hold(60);
	Check(Partial.Course.GetStage() == E::RightGate, TEXT("collision on final stop step"));
	Partial.Course.Reset();
	Partial.Position = FVector(2200., -1., 96.);
	Partial.ApproachBox();
	Partial.Hold(60);
	Check(Partial.Course.GetStage() == E::Hit, TEXT("fresh attempt after recovery"));
	UE_LOG(LogTemp, Display, TEXT("CourseEvaluation checks=%d failed=%d hitchSteps=%d stopSteps=60"), Checks, Failed, Executed);
	return Failed == 0;
}
#endif
