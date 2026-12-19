#include "CourseEvaluation.h"

#include "EngineModel.h"

namespace PracticeCourse
{
	// Both gates face the positive travel axis. Interpolate the lateral offset at the plane.
	static bool Crosses(double Before, double After, double SideBefore, double SideAfter)
	{
		if (Before >= 0. || After < 0.) return false;
		const double Alpha = -Before / (After - Before);
		return FMath::Abs(FMath::Lerp(SideBefore, SideAfter, Alpha)) <= HalfWidth;
	}
}

void FCourseEvaluation::Interrupt()
{
	// Completed results stay on the HUD until an explicit reset.
	if (Stage != ECourseStage::Hit && Stage != ECourseStage::Miss) Reset();
}

void FCourseEvaluation::Step(const FVector& From, const FVector& To, double SignedSpeedMps, bool bEligible)
{
	using namespace PracticeCourse;
	if (Stage == ECourseStage::Hit || Stage == ECourseStage::Miss) return;

	// There must be no gap between sweeps. A metre in a single 120 Hz
	// step is also beyond the lot's 64 m/s speed ceiling, even allowing for sideslip.
	const double TravelSq = FVector::DistSquared2D(From, To);
	if (!bEligible || !FMath::IsFinite(SignedSpeedMps) || From.ContainsNaN() || To.ContainsNaN() ||
		TravelSq > 100. * 100. || (LastPosition.IsSet() && !LastPosition->Equals(From)))
	{
		Interrupt();
		return;
	}
	LastPosition = To;

	if (Stage == ECourseStage::RightGate && SignedSpeedMps > 0. &&
		Crosses(From.Y - RightGate.Y, To.Y - RightGate.Y, From.X - RightGate.X, To.X - RightGate.X))
	{
		Stage = ECourseStage::LeftGate;
	}
	else if (Stage == ECourseStage::LeftGate && SignedSpeedMps > 0. &&
		Crosses(From.X - LeftGate.X, To.X - LeftGate.X, From.Y - LeftGate.Y, To.Y - LeftGate.Y))
	{
		Stage = ECourseStage::StopBox;
	}
	else if (Stage == ECourseStage::StopBox)
	{
		constexpr double StopMps = .2;
		constexpr double StopTravelCm = StopMps * 100. * FEngineModel::StepSeconds;
		const bool bStopped = FMath::Abs(SignedSpeedMps) < StopMps && TravelSq < StopTravelCm * StopTravelCm;
		StopSteps = bStopped ? StopSteps + 1 : 0;
		if (StopSteps * FEngineModel::StepSeconds >= .5)
		{
			const bool bInside = FMath::Abs(To.X - Box.X) <= BoxHalfLength && FMath::Abs(To.Y - Box.Y) <= HalfWidth;
			Stage = bInside ? ECourseStage::Hit : ECourseStage::Miss;
		}
	}
}
