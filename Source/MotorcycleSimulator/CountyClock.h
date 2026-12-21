#pragma once
#include "CoreMinimal.h"

class ULocalLightComponent;
class UMaterialInstanceDynamic;

namespace CountyClock
{
	// One county per standalone ride. Only the ridden pawn supplies elapsed game seconds.
	inline constexpr double DaySeconds=3600.;
	inline constexpr double HourSeconds=DaySeconds/24.;
	inline constexpr double MinuteSeconds=HourSeconds/60.;
	inline constexpr double StartHours[]={12.,18.,6.,22.};
	struct FPhase
	{
		double Seconds=12.*HourSeconds;
		void SetHour(double H) { Seconds=H*HourSeconds; }
		void Start(int32 Preset) { SetHour(StartHours[Preset]); }
		void Advance(double Dt) { Seconds=FMath::Fmod(Seconds+Dt,DaySeconds); }
		double Hour() const { return Seconds/HourSeconds; }
	};
	inline int32 Display(double H)
	{
		const int32 Minute=FMath::FloorToInt(H*60.);
		return ((Minute/60+11)%12+1)*100+Minute%60;
	}
	double Hour(const UWorld* World);
	void Advance(UWorld* World,float DeltaSeconds);
	void Title(bool bPreview);
	void Fixture(ULocalLightComponent& Light,float Threshold=.1f);
	void Window(UMaterialInstanceDynamic& Material,FName Parameter,FLinearColor Day,FLinearColor Night,float Threshold=.1f);
	float Darkness(const UWorld* World);
#if WITH_DEV_AUTOMATION_TESTS
	void Seek(UWorld* World,double H);
#endif
}
