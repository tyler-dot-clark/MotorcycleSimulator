#include "CountySky.h"
#include "Containers/Ticker.h"
#include "CountyClock.h"
#include "CountyGraphics.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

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
		TWeakObjectPtr<UMaterialInstanceDynamic> Oak;
		CountyGraphics::FSettings Settings;
		double LastAirHour=-1.;
		bool bEveningFill=false;
		bool bClearSky=false;
		uint64 CaptureRevision=0;
	};
	static FLighting Rig;
#if WITH_DEV_AUTOMATION_TESTS
	void RecordSurveyLight()
	{
		auto* Sky=Rig.Sky.Get();
		if (!Sky || !Rig.Grade.IsValid() || !Rig.Fog.IsValid() || !Rig.Sun.IsValid()) return;
		const auto SH=Sky->GetIrradianceEnvironmentMap();
		const auto& P=Rig.Grade->Settings;
		UE_LOG(LogTemp,Display,TEXT("L02 clear=%d pos=%s SH0=%.4f/%.4f/%.4f sun=%.4f sky=%.4f fog=%.6f AO=%.3f EV=%.3f contrast=%.3f shadowGain=%.3f"),
			int32(Rig.bClearSky),*Sky->GetComponentLocation().ToString(),SH.R.V[0],SH.G.V[0],SH.B.V[0],Rig.Sun->Intensity,Sky->Intensity,
			Rig.Fog->FogDensity,P.AmbientOcclusionIntensity,P.AutoExposureBias,P.ColorContrast.W,P.ColorGainShadows.W);
	}

	double MeasuredSunYaw(const UWorld* World)
	{
		auto* Light=Rig.Sun.Get();
		return Light && Light->GetWorld()==World ? Light->GetComponentRotation().Yaw : -999.;
	}
#endif

	// World hours. Preserve the morning, noon and night endpoints. Let the
	// existing twilight curve extinguish the diffuse sky below the horizon.
	static float Evening(double Hour)
	{
		return FMath::SmoothStep(15.5f,18.f,float(Hour)) *
			(1.f-FMath::SmoothStep(18.f,20.7f,float(Hour)));
	}

	// The retained scan has upward-biased leaf normals. At low sun angles
	// grazing highlights can cover a whole crown. Keep the original diffuse
	// and transmission response, and share one uniform across all oak LODs.
	static void SetLeafGlint(float Weight)
	{
		if (auto* Oak=Rig.Oak.Get())
		{
			static const FName Glint(TEXT("LeafSpecular"));
			Oak->SetScalarParameterValue(Glint,FMath::Lerp(.18f,.009f,Weight));
		}
	}

	UMaterialInterface* RoadsideLeaves(AActor& Owner,UMaterialInterface* Original)
	{
		if (!FParse::Param(FCommandLine::Get(),TEXT("Lighting01"))) return Original;
		const TCHAR* Path=TEXT("/Game/County/M_RoadsideLeaves_Lighting01");
		auto* Parent=FPackageName::DoesPackageExist(Path) ? LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Game/County/M_RoadsideLeaves_Lighting01.M_RoadsideLeaves_Lighting01")) : nullptr;
		if (!Parent)
		{
			UE_LOG(LogTemp,Warning,TEXT("Lighting01 missing optional oak material, retaining V06"));
			return Original;
		}
		auto* Oak=UMaterialInstanceDynamic::Create(Parent,&Owner);
		Rig.Oak=Oak;
		if (Rig.bEveningFill && Rig.Owner.IsValid() && Rig.Owner->GetWorld()==Owner.GetWorld())
			SetLeafGlint(Evening(CountyClock::Hour(Owner.GetWorld())));
		UE_LOG(LogTemp,Display,TEXT("Lighting01 oak parent=%s specular=%.4f"),*Parent->GetName(),
			Oak->K2_GetScalarParameterValue(TEXT("LeafSpecular")));
		return Oak;
	}

	float RearDaylight(const UWorld* World)
	{
		const float Daylight=1.f-.985f*CountyClock::Darkness(World);
		if (!Rig.bEveningFill || !Rig.Owner.IsValid() || Rig.Owner->GetWorld()!=World) return Daylight;
#if WITH_DEV_AUTOMATION_TESTS
		static const bool SkyOnly=FParse::Param(FCommandLine::Get(),TEXT("LightingSkyOnly"));
		if (SkyOnly) return Daylight;
#endif
		// The albedo floor in M_RearFill and additive tint on the glass
		// otherwise stay at noon strength right up to 18:00.
		const float Hour=float(CountyClock::Hour(World));
		if (Hour<=15.5f || Hour>=20.7f) return Daylight;
		// Interpolate directly into the existing night floor. Multiplying
		// by the sky envelope instead would brighten the mirrors at dusk.
		return Hour<=18.f ? FMath::Lerp(1.f,.22f,Evening(Hour)) :
			FMath::Lerp(.22f,.015f,CountyClock::Darkness(World));
	}

	static void SetFixed(UDirectionalLightComponent& Sun,USkyLightComponent& Sky,
		UExponentialHeightFogComponent& Fog,UPostProcessComponent& Grade,const CountyGraphics::FSettings& S)
	{
		// Original Day and Golden Hour art, including the two baked solar positions.
		const bool Late=S.Light==1;
		SetLeafGlint(Rig.bEveningFill && Late ? 1.f : 0.f);
		Sun.SetRelativeRotation(Late ? FRotator(-9.4,161.,0.) : FRotator(-27.,51.,0.));
		Sun.SetLightColor(Late ? FLinearColor(1.f,.633f,.362f) : FLinearColor(1.f,.883f,.751f));
		Sun.SetLightSourceAngle(Late ? 1.22f : .92f);
		Sun.SetSpecularScale(Late ? .49f : .73f);
		Sun.SetIntensity((Late ? 9.25f : 6.4f)*S.Sun*.01f);
		Sky.SetLightColor(Late ? FLinearColor(.79f,.841f,1.f) : FLinearColor(1.f,.917f,.856f));
		float Noon=.39f;
#if WITH_DEV_AUTOMATION_TESTS
		if (FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
			FParse::Param(FCommandLine::Get(),TEXT("ExpansionViews")))
		{
			float Trial;
			if (FParse::Value(FCommandLine::Get(),TEXT("SurveySky="),Trial) && FMath::IsFinite(Trial))
				Noon=FMath::Clamp(Trial,0.f,1.f);
		}
#endif
		Sky.SetIntensity(Late ? (Rig.bEveningFill ? 1.24f : .59f) : Noon);
		Fog.SetStartDistance(Late ? 11500.f : 4800.f);
		Fog.SetFogDensity((Late ? .00285f : .0055f)*.01f*S.Haze);
		Fog.SetFogHeightFalloff(Late ? .115f : .19f);
		Fog.SetFogInscatteringColor(Late ? FLinearColor(.38f,.444f,.543f) : FLinearColor(.38f,.55f,.71f));
		Fog.SetDirectionalInscatteringExponent(Late ? 21.f : 4.f);
		Fog.SetDirectionalInscatteringStartDistance(Late ? 14500.f : 0.f);
		Fog.SetDirectionalInscatteringColor(Late ? FLinearColor(.64f,.314f,.142f) : FLinearColor::Black);
		auto& Post=Grade.Settings;
		Post.ColorSaturation=FVector4(1.,.92,.97,Late ? .91 : .86);
		Post.BloomIntensity=(Late ? .176f : .235f)*(CountyGraphics::Graphics01() ? S.Bloom*.1f : 1.f);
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
#if WITH_DEV_AUTOMATION_TESTS
		static const bool bHold=FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
			FParse::Param(FCommandLine::Get(),TEXT("P2Hold"));
		// Hold only the direction at the specified witness hour for a moving-camera control.
		static const FRotator Control=[]()
		{
			double At=18.;
			FParse::Value(FCommandLine::Get(),TEXT("P021HoldHour="),At);
			const double A=(FMath::Clamp(At,0.,24.)-12.)*UE_DOUBLE_PI/12.;
			return FRotator(-(5.8+21.2*FMath::Cos(A)+3.6*FMath::Sin(A)),51.+15.*(At-12.)+20.*FMath::Sin(A),0.);
		}();
		if (bHold) Sun->SetRelativeRotation(Control);
		else
#endif
		if (Beam>0.f) Sun->SetRelativeRotation(Incoming);
		Sun->SetIntensity(FMath::Lerp(9.25f-.65f*Dawn,6.4f,Day)*Beam*S.Sun*.01f);
		// M_CycleSky captures its noon reference, unlike the fixed panorama.
		// Match the daylight energy of the fixed panorama. Leave the Lighting 01
		// evening envelope and the low-sun, sunrise and night endpoints alone.
		const float Match=Rig.bClearSky ? .09f*FMath::SmoothStep(10.f,26.f,Alt) : 0.f;
		const float Diffuse=FMath::Lerp(.36f,.39f,Day)+Match+(Rig.bEveningFill ? .36f*Evening(Hour) : 0.f);
		Sky->SetIntensity(FMath::Lerp(.023f,Diffuse,Twilight));

		// Fog setters rebuild a render proxy. Throttle these gradual changes to
		// about 7 Hz at normal clock speed. A look change resets this throttle.
		if (FMath::Abs(Hour-Rig.LastAirHour)<(.15/CountyClock::HourSeconds)) return;
		Rig.LastAirHour=Hour;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		static const bool LogAir=FParse::Param(FCommandLine::Get(),TEXT("P021Capture"));
		if (LogAir) UE_LOG(LogTemp,Display,TEXT("P021 air frame=%llu hour=%.9f"),GFrameCounter,Hour);
#endif
		SetLeafGlint(Rig.bEveningFill ? Evening(Hour) : 0.f);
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
		Post.BloomIntensity=FMath::Lerp(.102f,.235f-.059f*Warm,Twilight)*(CountyGraphics::Graphics01() ? S.Bloom*.1f : 1.f);
		Post.AutoExposureBias=FMath::Lerp(.75f,.74f-.21f*Warm,Twilight)+.1f*S.Exposure;
	}

	bool Apply(AActor& Owner,UStaticMeshComponent& Dome,UPostProcessComponent& Grade,
		UMaterialInstanceDynamic* CloudShade,const CountyGraphics::FSettings& S,bool bTitle)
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
		Rig.bEveningFill=!bTitle && FParse::Param(FCommandLine::Get(),TEXT("Lighting01"));
		Rig.bClearSky=FParse::Param(FCommandLine::Get(),TEXT("Lighting02"));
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
		if (NewScene || Previous!=Panorama)
		{
			const uint64 Revision=++Rig.CaptureRevision;
			if (!Rig.bClearSky || NewScene) Sky->RecaptureSky();
			else
			{
				// A mid-ride material swap queues a new render proxy. Capturing
				// before that proxy reaches the scene can sample fog alone.
				// Defer this one request across a frame boundary, even in pause.
				FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
					[Revision,Frame=GFrameCounter](float)
					{
						if (Rig.CaptureRevision!=Revision || !Rig.Sky.IsValid()) return false;
						if (GFrameCounter<=Frame) return true;
						Rig.Sky->RecaptureSky();
						return false;
					}));
			}
		}
#if WITH_DEV_AUTOMATION_TESTS
		UE_LOG(LogTemp,Display,TEXT("Lighting01 enabled=%d title=%d sky=%s hour=%.4f diffuse=%.4f rear=%.4f EV=%.3f recapture=%d"),
			int32(Rig.bEveningFill),int32(bTitle),*Panorama->GetMaterial()->GetName(),CountyClock::Hour(Owner.GetWorld()),
			Sky->Intensity,RearDaylight(Owner.GetWorld()),Grade.Settings.AutoExposureBias,int32(NewScene || Previous!=Panorama));
#endif
		return true;
	}
}
