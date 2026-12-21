#pragma once
#include "CoreMinimal.h"

class UPointLightComponent;

namespace CountyClock
{
	// One county per standalone ride. Only the ridden pawn supplies elapsed game seconds.
	inline constexpr double StartHours[]={12.,18.,6.,22.};
	struct FPhase
	{
		double Seconds=12.*75.;
		void Start(int32 Preset) { Seconds=StartHours[Preset]*75.; }
		void Advance(double Dt) { Seconds=FMath::Fmod(Seconds+Dt,1800.); }
		double Hour() const { return Seconds/75.; }
	};
	inline int32 Display(double H)
	{
		const int32 Minute=FMath::FloorToInt(H*60.);
		return ((Minute/60+11)%12+1)*100+Minute%60;
	}
	double Hour(const UWorld* World);
	void Advance(UWorld* World,float DeltaSeconds);
	void Title(bool bPreview);
	void Porch(UPointLightComponent& Light);
	float Darkness(const UWorld* World);
#if WITH_DEV_AUTOMATION_TESTS
	void Seek(UWorld* World,double H);
#endif
}
