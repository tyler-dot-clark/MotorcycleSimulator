#include "CountySky.h"
#include "CountyClock.h"
#include "CountyGraphics.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace CountySky
{
	// Like CountyGraphics, own no scene objects. The current dome retains its MID.
	struct FLighting
	{
		TWeakObjectPtr<AActor> Owner;
		TWeakObjectPtr<UDirectionalLightComponent> Sun;
		TWeakObjectPtr<USkyLightComponent> Sky;
		TWeakObjectPtr<UExponentialHeightFogComponent> Fog;
		TWeakObjectPtr<UPostProcessComponent> Grade;
		TWeakObjectPtr<UMaterialInstanceDynamic> MovingSky;
		CountyGraphics::FSettings Settings;
		double LastAirHour=-1.;
	};
	static FLighting Rig;

	static void SetFixed(UDirectionalLightComponent& Sun,USkyLightComponent& Sky,
		UExponentialHeightFogComponent& Fog,UPostProcessComponent& Grade,const CountyGraphics::FSettings& S)
	{
		// Original Day and Golden Hour art, including the two baked solar positions.
		const bool Late=S.Light==1;
		Sun.SetRelativeRotation(Late ? FRotator(-9.4,161.,0.) : FRotator(-27.,51.,0.));
		Sun.SetLightColor(Late ? FLinearColor(1.f,.633f,.362f) : FLinearColor(1.f,.883f,.751f));
		Sun.SetLightSourceAngle(Late ? 1.22f : .92f);
		Sun.SetSpecularScale(Late ? .49f : .73f);
		Sun.SetIntensity((Late ? 9.25f : 6.4f)*S.Sun*.01f);
		Sky.SetLightColor(Late ? FLinearColor(.79f,.841f,1.f) : FLinearColor(1.f,.917f,.856f));
		Sky.SetIntensity(Late ? .59f : .39f);
		Fog.SetStartDistance(Late ? 11500.f : 4800.f);
		Fog.SetFogDensity((Late ? .00285f : .0055f)*.01f*S.Haze);
		Fog.SetFogHeightFalloff(Late ? .115f : .19f);
		Fog.SetFogInscatteringColor(Late ? FLinearColor(.38f,.444f,.543f) : FLinearColor(.38f,.55f,.71f));
		Fog.SetDirectionalInscatteringExponent(Late ? 21.f : 4.f);
		Fog.SetDirectionalInscatteringStartDistance(Late ? 14500.f : 0.f);
		Fog.SetDirectionalInscatteringColor(Late ? FLinearColor(.64f,.314f,.142f) : FLinearColor::Black);
		auto& Post=Grade.Settings;
		Post.ColorSaturation=FVector4(1.,.92,.97,Late ? .91 : .86);
		Post.BloomIntensity=Late ? .176f : .235f;
		Post.AutoExposureBias=(Late ? .53f : .74f)+.1f*S.Exposure;
		Grade.MarkRenderStateDirty();
	}

	void Tick(UWorld* World)
	{
		auto* Dome=Rig.MovingSky.Get();
		if (!Dome || !Rig.Owner.IsValid() || Rig.Owner->GetWorld()!=World) return;
		auto* Sun=Rig.Sun.Get();
		auto* Sky=Rig.Sky.Get();
		auto* Fog=Rig.Fog.Get();
		auto* Grade=Rig.Grade.Get();
		if (!Sun || !Sky || !Fog || !Grade) return;
		const auto& S=Rig.Settings;
		const double Hour=CountyClock::Hour(World);

		// Art-directed periodic orbit, not a solar ephemeris. Match both existing
		// ray directions at 12 and 18, peaking just after noon. No wrap snap.
		const double Angle=(Hour-12.)*UE_DOUBLE_PI/12.;
		double Sin,Cos;
		FMath::SinCos(&Sin,&Cos,Angle);
		const double Elevation=5.8+21.2*Cos+3.6*Sin;
		const FRotator Incoming(-Elevation,51.+15.*(Hour-12.)+20.*Sin,0.);
		const FVector Axis=-Incoming.Vector();
		const float Alt=float(Elevation);
		const float Dawn=FMath::SmoothStep(-.60f,.60f,float(-Sin));
		const float Day=FMath::SmoothStep(7.f,26.f,Alt);
		const float Twilight=FMath::SmoothStep(-7.f,8.f,Alt);
		const float Beam=FMath::SmoothStep(-.6f,8.f,Alt);
		static const FName AxisName(TEXT("SolarAxis")),WeightsName(TEXT("PhaseWeights"));
		Dome->SetVectorParameterValue(AxisName,FLinearColor(float(Axis.X),float(Axis.Y),float(Axis.Z)));
		Dome->SetVectorParameterValue(WeightsName,FLinearColor(Day,Twilight,Dawn));
		if (Beam>0.f) Sun->SetRelativeRotation(Incoming);
		Sun->SetIntensity(FMath::Lerp(9.25f-.65f*Dawn,6.4f,Day)*Beam*S.Sun*.01f);
		Sky->SetIntensity(FMath::Lerp(.023f,FMath::Lerp(.36f,.39f,Day),Twilight));

		// Fog setters rebuild a render proxy. Throttle these gradual changes to
		// about 7 Hz at normal clock speed. A look change resets this throttle.
		if (FMath::Abs(Hour-Rig.LastAirHour)<(.15/CountyClock::HourSeconds)) return;
		Rig.LastAirHour=Hour;
		const float Mist=Dawn*(1.f-Day);
		const float Warm=(1.f-Day)*(1.f-Dawn);
		Sun->SetLightColor(FMath::Lerp(FLinearColor(1.f,.626f,.338f+Mist*.111f),FLinearColor(1.f,.883f,.751f),Day));
		Sun->SetLightSourceAngle(1.22f-.3f*Day);
		Sun->SetSpecularScale(.49f+.24f*Day);
		const auto Fill=FMath::Lerp(FLinearColor(.79f-Mist*.15f,.829f,1.f),FLinearColor(1.f,.917f,.856f),Day);
		Sky->SetLightColor(FMath::Lerp(FLinearColor(.44f,.61f,1.f),Fill,Twilight));
		const auto Air=FMath::Lerp(FLinearColor(.38f,.444f+Mist*.066f,.543f+Mist*.166f),FLinearColor(.38f,.55f,.71f),Day);
		Fog->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.009f,.017f,.029f),Air,Twilight));
		Fog->SetStartDistance(4800.f+6700.f*Warm-2300.f*Mist);
		Fog->SetFogDensity((.0055f-.00265f*Warm+.004f*Mist)*.01f*S.Haze);
		Fog->SetFogHeightFalloff(.19f-.075f*Warm+.15f*Mist);
		Fog->SetDirectionalInscatteringExponent(4.f+17.f*(1.f-Day));
		Fog->SetDirectionalInscatteringStartDistance(14500.f*Warm);
		Fog->SetDirectionalInscatteringColor(FLinearColor(.64f,.314f,.142f+Mist*.19f)*((1.f-Day)*Beam));
		auto& Post=Grade->Settings;
		Post.ColorSaturation=FVector4(1.,.92,.97,.86+.05*Warm);
		Post.BloomIntensity=FMath::Lerp(.102f,.235f-.059f*Warm,Twilight);
		Post.AutoExposureBias=FMath::Lerp(.75f,.74f-.21f*Warm,Twilight)+.1f*S.Exposure;
	}

	bool Apply(AActor& Owner,UStaticMeshComponent& Dome,UPostProcessComponent& Grade,
		UMaterialInstanceDynamic* CloudShade,const CountyGraphics::FSettings& S)
	{
		auto* Sun=Owner.FindComponentByClass<UDirectionalLightComponent>();
		auto* Sky=Owner.FindComponentByClass<USkyLightComponent>();
		auto* Fog=Owner.FindComponentByClass<UExponentialHeightFogComponent>();
		if (!Sun || !Sky || !Fog) return false;
		const bool Moving=S.Cycle || S.Light>=2;
		const bool NewScene=Rig.Owner.Get()!=&Owner;
		auto* Instance=NewScene ? nullptr : Rig.MovingSky.Get();
		auto* Previous=Dome.GetMaterial(0);
		UMaterialInterface* Panorama=nullptr;
		if (Moving)
		{
			if (!Instance)
			{
				auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_CycleSky.M_CycleSky"));
				if (!Material) return false;
				Instance=UMaterialInstanceDynamic::Create(Material,&Owner);
			}
			Panorama=Instance;
		}
		else Panorama=LoadObject<UMaterialInterface>(nullptr,S.Light==1 ?
			TEXT("/Game/County/M_GoldenSky.M_GoldenSky") : TEXT("/Game/County/M_CountySky.M_CountySky"));
		if (!Panorama) return false;
		Rig.Owner=&Owner;
		Rig.Sun=Sun;
		Rig.Sky=Sky;
		Rig.Fog=Fog;
		Rig.Grade=&Grade;
		Rig.Settings=S;
		Rig.LastAirHour=-1.;
		Rig.MovingSky=Moving ? Instance : nullptr;
		if (Previous!=Panorama) Dome.SetMaterial(0,Panorama);
		if (Moving) Tick(Owner.GetWorld());
		else SetFixed(*Sun,*Sky,*Fog,Grade,S);
		if (CloudShade)
		{
			CloudShade->SetScalarParameterValue(TEXT("CloudStrength"),.01f*S.Clouds);
			UE_LOG(LogTemp,Display,TEXT("County cloud shade active sun=%s"),Moving ? TEXT("cycle") : S.Light==1 ? TEXT("golden") : TEXT("day"));
		}
		if (NewScene || Previous!=Panorama) Sky->RecaptureSky();
		return true;
	}
}
