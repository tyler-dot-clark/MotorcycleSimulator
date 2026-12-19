#pragma once

#include "CoreMinimal.h"

// Ground-plane coordinates in centimetres, shared by the practice lot and its evaluator.
namespace PracticeCourse
{
	inline constexpr double HalfWidth = 200.;
	inline constexpr double Radius = 1200.;
	inline constexpr double RightEntryX = 1000.;
	inline constexpr double StartX = RightEntryX - 6000.;
	inline constexpr double BoxHalfLength = 300.;
	inline const FVector RightGate(RightEntryX + Radius, 0., 0.); // Cross toward +Y.
	inline const FVector LeftGate(RightEntryX + 2. * Radius, Radius, 0.); // Cross toward +X.
	inline const FVector Box(LeftGate.X + 700. + BoxHalfLength, LeftGate.Y, 0.);
}

enum class ECourseStage : uint8 { RightGate, LeftGate, StopBox, Hit, Miss };

/** One attempt on the practice lot. Menus freeze the attempt by advancing no steps. */
class FCourseEvaluation
{
public:
	ECourseStage GetStage() const { return Stage; }
	void Reset() { *this = FCourseEvaluation{}; }
	void Interrupt();
	// Call once per completed fixed step, including stationary steps and blocked sweeps.
	void Step(const FVector& From, const FVector& To, double SignedSpeedMps, bool bEligible);

private:
	ECourseStage Stage = ECourseStage::RightGate;
	TOptional<FVector> LastPosition;
	int32 StopSteps = 0;
};

#if WITH_DEV_AUTOMATION_TESTS
bool CheckCourseEvaluation();
#endif
