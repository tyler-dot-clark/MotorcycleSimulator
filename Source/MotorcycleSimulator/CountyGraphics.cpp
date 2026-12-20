#include "CountyGraphics.h"
#include "County.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkyLightComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "RenderUtils.h"
#include "RHI.h"
#include "Scalability.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/ScopeExit.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "BikeVisuals.h"
#include "MotorcyclePawn.h"
#endif
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace CountyGraphics
{
	struct FBand
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Group;
		bool bGrass;
		int32 Start,End;

		void Update(const FSettings& S) const
		{
			constexpr float Range[]={.51f,.78f,1.f,1.19f};
			const float Scale=Range[bGrass ? S.Grass : S.Trees];
			if (auto* Mesh=Group.Get())
				Mesh->SetCullDistances(FMath::RoundToInt(Start*Scale),FMath::RoundToInt(End*Scale));
		}
	};

	// One standalone local ride. Components and materials belong to its scene,
	// never to this cache. Begin replaces all handles on a new world.
	struct FRuntime
	{
		FSettings Active;
		TWeakObjectPtr<AActor> Owner;
		TWeakObjectPtr<UStaticMeshComponent> Dome;
		TWeakObjectPtr<UPostProcessComponent> Grade;
		TWeakObjectPtr<UMaterialInstanceDynamic> Clouds;
		TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Leaves;
		TArray<FBand> Bands;
	};
	static FRuntime Scene;
	static uint32 DisplayRevision=0;
	uint32 Revision() { return DisplayRevision; }

	static bool Flag(const TCHAR* Name) { return FParse::Param(FCommandLine::Get(),Name); }
	bool SupportsTSR()
	{
		return FApp::CanEverRender() && !Flag(TEXT("nullrhi")) && !Flag(TEXT("CountyNoTSR")) &&
			::SupportsTSR(GMaxRHIShaderPlatform);
	}
	FString Adapter() { return GRHIAdapterName.IsEmpty() ? TEXT("Default graphics adapter") : GRHIAdapterName; }
	// Live capture belongs to the bike, independent of a lighting scene rebuild.
	// Missing reflection assets leave the same read-only fallback as a static profile.
	static TWeakObjectPtr<USceneCaptureComponent2D> RearCamera;
	bool RequestMirrors()
	{
		return County::Enhanced() && (County::Showcase() || Flag(TEXT("CountyMirrors"))) &&
			!Flag(TEXT("NoCountyMirrors")) && FApp::CanEverRender() && !Flag(TEXT("nullrhi"));
	}
	void RegisterMirrors(USceneCaptureComponent2D* Capture) { RearCamera=Capture; }
	bool HasMirrors() { return RequestMirrors() && RearCamera.IsValid(); }

	static constexpr int32 MirrorHz[]={10,15,20,30};
	double MirrorInterval() { return 1./MirrorHz[Scene.Active.Mirrors]; }
	FSettings Current() { return Scene.Active; }

	// Ultra shares only the mirror rate with Cinematic. A load never expands a
	// preset, so a saved Ultra profile can retain an earlier 20 Hz override.
	static constexpr int32 Ultra=2, Cinematic=3, Custom=4;
	static constexpr const TCHAR* Presets[]={TEXT("Performance"),TEXT("High"),TEXT("Ultra"),TEXT("Cinematic"),TEXT("Custom")};
	void SetPreset(FSettings& S,int32 Index)
	{
		S.Preset=FMath::Clamp(Index,0,Cinematic);
		S.Grass=S.Trees=S.Shadows=S.Preset;
		S.Mirrors=S.Preset==Ultra ? 3 : S.Preset;
		constexpr int32 Scale[]={75,90,100,112};
		S.Scale=Scale[S.Preset];
		S.AA=(S.Preset<=1 && SupportsTSR()) ? 1 : 0;
	}
	bool ReapplyPreset(FSettings& Draft)
	{
		if (Draft.Preset==Custom) return false;
		const auto Before=Draft;
		SetPreset(Draft,Draft.Preset);
		return Draft!=Before;
	}
	FSettings Defaults()
	{
		FSettings S;
		SetPreset(S,County::Showcase() ? Ultra : 1);
		S.Light=Flag(TEXT("GoldenHour")) ? 1 : 0;
		return S;
	}
	static FString Recommend(FSettings& Draft,float CPU,float GPU)
	{
		if (!(CPU>0 && GPU>0)) return TEXT("Benchmark unavailable. Your settings are unchanged.");
		SetPreset(Draft,GPU>=260 && CPU>=135 ? Ultra : GPU>=180 && CPU>=90 ? 1 : 0);
		return FString::Printf(TEXT("CPU %.0f   GPU %.0f   Suggested %s. Apply to keep."),CPU,GPU,Presets[Draft.Preset]);
	}
	FString Benchmark(FSettings& Draft)
	{
		// Measure only. No engine scalability groups or player files are applied here.
		const auto Perf=Scalability::BenchmarkQualityLevels(3);
		const float CPU=Perf.CPUBenchmarkResults,GPU=Perf.GPUBenchmarkResults;
		UE_LOG(LogTemp,Display,TEXT("County benchmark CPU=%.1f GPU=%.1f"),CPU,GPU);
		return Recommend(Draft,CPU,GPU);
	}

	// One ordered registry supplies both menus and the persistence contract.
	static constexpr FField Registry[]={
		{TEXT("light"),TEXT("Time of day"),TEXT("Switch between clear daylight and the warm light of golden hour."),
			EGroup::LightAir,&FSettings::Light,0,1,1},
		{TEXT("sun"),TEXT("Sun intensity"),TEXT("Adjust direct sunlight across the county."),
			EGroup::LightAir,&FSettings::Sun,50,150,5},
		{TEXT("haze"),TEXT("Valley haze"),TEXT("Change how quickly distant hills fade into the air."),
			EGroup::LightAir,&FSettings::Haze,0,180,5},
		{TEXT("clouds"),TEXT("Cloud shade"),TEXT("Soften or deepen the shadows of passing clouds."),
			EGroup::LightAir,&FSettings::Clouds,0,100,5},
		{TEXT("wind"),TEXT("Foliage wind"),TEXT("Adjust the motion of leaves and grasses. Wind sound has its own control."),
			EGroup::LightAir,&FSettings::Wind,0,200,10},
		{TEXT("exposure"),TEXT("Exposure"),TEXT("Brighten or darken the camera image in tenths of a stop."),
			EGroup::LightAir,&FSettings::Exposure,-10,10,1},
		{TEXT("periphery"),TEXT("Peripheral motion"),TEXT("Soften nearby scenery at the edges of the helmet view above 45 mph."),
			EGroup::LightAir,&FSettings::Periphery,0,1,1,true},

		{TEXT("preset"),TEXT("Quality preset"),TEXT("Set image quality and mirror refresh together. Light and headlight settings stay unchanged."),
			EGroup::Rendering,&FSettings::Preset,0,Custom,1},
		{TEXT("aa"),TEXT("Anti-aliasing"),TEXT("TAA smooths edges. TSR reconstructs detail, especially at lower resolution scales."),
			EGroup::Rendering,&FSettings::AA,0,1,1},
		{TEXT("scale"),TEXT("Resolution scale"),TEXT("Set the internal image size. Lower values reduce GPU work. Above 100% adds detail."),
			EGroup::Rendering,&FSettings::Scale,67,120,5},
		{TEXT("grass"),TEXT("Grass range"),TEXT("Set how far roadside grass stays visible."),
			EGroup::Rendering,&FSettings::Grass,0,3,1},
		{TEXT("trees"),TEXT("Tree range"),TEXT("Change how far trees and shrubs stay visible."),
			EGroup::Rendering,&FSettings::Trees,0,3,1},
		{TEXT("shadows"),TEXT("Shadows"),TEXT("Higher settings add detail to shadows and use more GPU time."),
			EGroup::Rendering,&FSettings::Shadows,0,3,1},
		{TEXT("mirrors"),TEXT("Mirror refresh"),TEXT("Set the maximum update rate for both mirrors. Lower rates reduce GPU work."),
			EGroup::Rendering,&FSettings::Mirrors,0,3,1},

		{TEXT("lowGain"),TEXT("Low beam output"),TEXT("Adjust the brightness of the dipped beam. It stays on with high beam."),
			EGroup::LowBeam,&FSettings::LowGain,20,200,5,true},
		{TEXT("lowSpread"),TEXT("Half-spread"),TEXT("Set how far the dipped beam spreads to each side of center."),
			EGroup::LowBeam,&FSettings::LowSpread,12,34,1,true},
		{TEXT("lowCutoff"),TEXT("Cutoff below level"),TEXT("Lower the top edge of the beam by increasing this angle."),
			EGroup::LowBeam,&FSettings::LowCutoff,6,30,1,true},

		{TEXT("highGain"),TEXT("High beam output"),TEXT("Adjust the extra light projected down the road with high beam on."),
			EGroup::HighBeam,&FSettings::HighGain,20,200,5,true},
		{TEXT("highSpread"),TEXT("Half-spread"),TEXT("Set how far the high beam spreads to each side of center."),
			EGroup::HighBeam,&FSettings::HighSpread,4,13,1,true},
		{TEXT("highPitch"),TEXT("Pitch"),TEXT("Aim high beam above or below level. Negative angles tilt it down."),
			EGroup::HighBeam,&FSettings::HighPitch,-30,10,1,true}
	};
	TConstArrayView<FField> Fields() { return MakeArrayView(Registry); }

	FString Readout(const FSettings& S,const FField& F)
	{
		const auto Field=F.Member;
		const int32 Value=S.*Field;
		static constexpr const TCHAR* Detail[]={TEXT("Low"),TEXT("High"),TEXT("Ultra"),TEXT("Max")};
		if (Field==&FSettings::Light) return Value ? TEXT("Golden Hour") : TEXT("Daylight");
		if (Field==&FSettings::Periphery) return Value ? TEXT("On") : TEXT("Off");
		if (Field==&FSettings::Preset) return Presets[FMath::Clamp(Value,0,Custom)];
		if (Field==&FSettings::AA) return Value ? TEXT("TSR") : TEXT("TAA");
		if (Field==&FSettings::Exposure) return FString::Printf(TEXT("%+.1f EV"),Value*.1);
		if (Field==&FSettings::LowSpread || Field==&FSettings::HighSpread) return FString::Printf(TEXT("%d deg"),Value);
		if (Field==&FSettings::LowCutoff || Field==&FSettings::HighPitch) return FString::Printf(TEXT("%.1f deg"),Value*.1);
		if (Field==&FSettings::Mirrors)
			return HasMirrors() ? FString::Printf(TEXT("%d Hz"),MirrorHz[FMath::Clamp(Value,0,3)]) : FString(TEXT("Static"));
		if (Field==&FSettings::Grass || Field==&FSettings::Trees || Field==&FSettings::Shadows)
			return Detail[FMath::Clamp(Value,0,3)];
		return FString::Printf(TEXT("%d%%"),Value);
	}

	static const TCHAR* Unavailable(const FField& F,bool bTSR,bool bMirrors)
	{
		if (F.Member==&FSettings::AA && !bTSR)
			return TEXT("TSR is unavailable on this renderer. The ride uses TAA.");
		if (F.Member==&FSettings::Mirrors && !bMirrors)
			return TEXT("Live mirrors are unavailable in this session. Static mirrors do not refresh.");
		return nullptr;
	}
	FString DisabledReason(const FField& F)
	{
		const TCHAR* Reason=Unavailable(F,SupportsTSR(),HasMirrors());
		return Reason ? FString(Reason) : FString();
	}
	static bool Step(FSettings& Draft,const FField& F,int32 Direction,bool bTSR,bool bMirrors)
	{
		if (!Direction || Unavailable(F,bTSR,bMirrors)) return false;
		const int32 Value=Draft.*F.Member;
		int32 Next=Value+(Direction>0 ? F.Step : -F.Step);
		if (F.Member==&FSettings::Light || F.Member==&FSettings::AA || F.Member==&FSettings::Periphery) Next=1-Value;
		if (F.Member==&FSettings::Scale)
		{
			Next=(Direction<0 ? (Value-1)/F.Step : Value/F.Step+1)*F.Step;
			// Preserve both 67% and the 112% Showcase option on a 5% grid.
			if ((Value<112 && Next>112) || (Value>112 && Next<112)) Next=112;
		}
		if (F.Member==&FSettings::Preset)
		{
			// Custom describes manual edits. Only named presets can be selected.
			if (Value==Custom) Next=Direction>0 ? F.Low : Cinematic;
			Next=FMath::Clamp(Next,F.Low,Cinematic);
		}
		Next=FMath::Clamp(Next,F.Low,F.High);
		if (Next==Value) return false;
		if (F.Member==&FSettings::Preset) SetPreset(Draft,Next);
		else
		{
			Draft.*F.Member=Next;
			if (F.Group==EGroup::Rendering) Draft.Preset=Custom;
		}
		return true;
	}
	bool Adjust(FSettings& Draft,const FField& F,int32 Direction)
	{
		return Step(Draft,F,Direction,SupportsTSR(),HasMirrors());
	}

	static FString File()
	{
		return FPaths::ProjectSavedDir()/(Flag(TEXT("CountyTest")) ? TEXT("Automation/CountyGraphics.json") : TEXT("County/Graphics.json"));
	}
	static void Validate(FSettings& S)
	{
		for (const auto& F : Fields())
			S.*F.Member=FMath::Clamp(S.*F.Member,F.Low,F.High);
		if (S.AA && !SupportsTSR())
		{
			S.AA=0;
			S.Scale=FMath::Max(100,S.Scale);
			S.Preset=4;
			UE_LOG(LogTemp,Display,TEXT("County graphics fallback to TAA"));
		}
	}
	static bool ReadSettings(FSettings& S)
	{
		FString Text;
		const int64 Size=IFileManager::Get().FileSize(*File());
		if (Size<=0 || Size>8192 || !FFileHelper::LoadFileToString(Text,*File())) return false;
		TSharedPtr<FJsonObject> Data;
		int32 Version=0;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Data) || !Data ||
			!Data->TryGetNumberField(TEXT("version"),Version) || Version!=1) return false;
		FSettings Loaded;
		for (const auto& F : Fields())
		{
			int32 V;
			if (F.bOptional && !Data->HasField(F.Key)) continue; // pre-refinement v1
			if (!Data->TryGetNumberField(F.Key,V) || V<F.Low || V>F.High) return false;
			Loaded.*F.Member=V;
		}
		S=Loaded;
		return true;
	}

	static void SetOption(const TCHAR* Key,int32 Value)
	{
		if (auto* Var=IConsoleManager::Get().FindConsoleVariable(Key))
			Var->Set(Value,ECVF_SetByConsole);
	}
	static void ConfigureRenderer(const FSettings& S)
	{
		if (!FApp::CanEverRender() || Flag(TEXT("nullrhi"))) return;
		SetOption(TEXT("r.AntiAliasingMethod"),S.AA ? 4 : 2);
		SetOption(TEXT("r.DynamicRes.OperationMode"),0);
		SetOption(TEXT("r.ScreenPercentage"),S.Scale);
		constexpr int32 Samples[]={1,2,4,6};
		SetOption(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),Samples[S.Shadows]);
		SetOption(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),S.Shadows<2 ? 1 : 0);
	}

	static bool Update(const FSettings& S)
	{
		auto* Owner=Scene.Owner.Get();
		auto* Dome=Scene.Dome.Get();
		auto* Grade=Scene.Grade.Get();
		if (!Owner || !Dome || !Grade) return false;
		auto* Sun=Owner->FindComponentByClass<UDirectionalLightComponent>();
		auto* Sky=Owner->FindComponentByClass<USkyLightComponent>();
		auto* Fog=Owner->FindComponentByClass<UExponentialHeightFogComponent>();
		const bool Late=S.Light!=0;
		auto* Panorama=LoadObject<UMaterialInterface>(nullptr,Late ? TEXT("/Game/County/M_GoldenSky.M_GoldenSky") : TEXT("/Game/County/M_CountySky.M_CountySky"));
		if (!Sun || !Sky || !Fog || !Panorama) return false;
		Dome->SetMaterial(0,Panorama);
		Sun->SetRelativeRotation(Late ? FRotator(-9.4,161.,0.) : FRotator(-27.,51.,0.));
		Sun->SetLightColor(Late ? FLinearColor(1.f,.633f,.362f) : FLinearColor(1.f,.883f,.751f));
		Sun->SetLightSourceAngle(Late ? 1.22f : .92f);
		Sun->SetSpecularScale(Late ? .49f : .73f);
		Sun->SetIntensity((Late ? 9.25f : 6.4f)*S.Sun*.01f);
		if (auto* Shade=Scene.Clouds.Get())
		{
			Shade->SetScalarParameterValue(TEXT("CloudStrength"),.01f*S.Clouds);
			UE_LOG(LogTemp,Display,TEXT("County cloud shade active sun=%s"),Late ? TEXT("golden") : TEXT("day"));
		}
		Sky->SetLightColor(Late ? FLinearColor(.79f,.841f,1.f) : FLinearColor(1.f,.917f,.856f));
		Sky->SetIntensity(Late ? .59f : .39f);
		Fog->SetStartDistance(Late ? 11500.f : 4800.f);
		Fog->SetFogDensity((Late ? .00285f : .0055f)*.01f*S.Haze);
		Fog->SetFogHeightFalloff(Late ? .115f : .19f);
		Fog->SetFogInscatteringColor(Late ? FLinearColor(.38f,.444f,.543f) : FLinearColor(.38f,.55f,.71f));
		Fog->SetDirectionalInscatteringExponent(Late ? 21.f : 4.f);
		Fog->SetDirectionalInscatteringStartDistance(Late ? 14500.f : 0.f);
		Fog->SetDirectionalInscatteringColor(Late ? FLinearColor(.64f,.314f,.142f) : FLinearColor::Black);
		auto& Post=Grade->Settings;
		Post.ColorSaturation=FVector4(1.,.92,.97,Late ? .91 : .86);
		Post.BloomIntensity=Late ? .176f : .235f;
		Post.AutoExposureBias=(Late ? .53f : .74f)+.1f*S.Exposure;
		Grade->MarkRenderStateDirty();
		Sky->RecaptureSky();
		for (const auto& Material : Scene.Leaves)
			if (Material.IsValid()) Material->SetScalarParameterValue(TEXT("Breeze"),.01f*S.Wind);
		for (const auto& Band : Scene.Bands)
			if ((Band.bGrass ? S.Grass!=Scene.Active.Grass : S.Trees!=Scene.Active.Trees)) Band.Update(S);
		ConfigureRenderer(S);
		Scene.Active=S;
		++DisplayRevision;
		UE_LOG(LogTemp,Display,TEXT("County display light=%s AA=%s scale=%d grass=%d trees=%d shadows=%d mirrors=%.0f Hz"),
			Late ? TEXT("golden") : TEXT("day"),S.AA ? TEXT("TSR") : TEXT("TAA"),S.Scale,S.Grass,S.Trees,S.Shadows,1./MirrorInterval());
		return true;
	}

	void PreviewLight(int32 Light)
	{
		auto Preview=Current();
		if (Light==Preview.Light) return;
		Preview.Light=Light;
		Update(Preview);
	}

	bool Apply(const FSettings& Draft)
	{
		FSettings S=Draft;
		Validate(S);
		auto Data=MakeShared<FJsonObject>();
		Data->SetNumberField(TEXT("version"),1);
		for (const auto& F : Fields()) Data->SetNumberField(F.Key,S.*F.Member);
		FString Text;
		const FString Path=File(),Directory=FPaths::GetPath(Path);
		IFileManager& Files=IFileManager::Get();
		const bool bReplace=Files.FileExists(*Path);
		FSettings Existing;
		if (bReplace && !ReadSettings(Existing))
		{
			UE_LOG(LogTemp,Warning,TEXT("Preserving unsupported or unreadable County graphics file"));
			return false;
		}
		const FString Temp=FPaths::CreateTempFilename(*Directory,TEXT("Graphics-"));
		if (!FJsonSerializer::Serialize(Data,TJsonWriterFactory<>::Create(&Text)) ||
			!Files.MakeDirectory(*Directory,true) ||
			!FFileHelper::SaveStringToFile(Text,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&Files,FILEWRITE_NoReplaceExisting)) return false;
		ON_SCOPE_EXIT { if (Files.FileExists(*Temp)) Files.Delete(*Temp); };
		const FSettings Old=Scene.Active;
		if (!Update(S)) return false;
#if PLATFORM_WINDOWS
		// Keep the existing settings intact if replacement fails.
		const FString From=Files.ConvertToAbsolutePathForExternalAppForWrite(*Temp);
		const FString To=Files.ConvertToAbsolutePathForExternalAppForWrite(*Path);
		if (::MoveFileExW(*From,*To,bReplace ? MOVEFILE_REPLACE_EXISTING : 0)) return true;
#else
		if (Files.Move(*Path,*Temp,bReplace)) return true;
#endif
		Update(Old);
		return false;
	}

	void Begin(AActor& Owner,UStaticMeshComponent* Dome,UPostProcessComponent* Grade)
	{
		Scene=FRuntime{};
		Scene.Owner=&Owner;
		Scene.Dome=Dome;
		Scene.Grade=Grade;
		auto* Sun=Owner.FindComponentByClass<UDirectionalLightComponent>();
		auto* Parent=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_CloudShade.M_CloudShade"));
		if (Sun && Parent)
		{
			auto* Shade=UMaterialInstanceDynamic::Create(Parent,&Owner);
			Scene.Clouds=Shade;
			Sun->SetLightFunctionMaterial(Shade);
			Sun->SetLightFunctionFadeDistance(320000.f);
		}
		else UE_LOG(LogTemp,Error,TEXT("County cloud shade missing"));

		FSettings S=Defaults();
		if (!Flag(TEXT("CountyTest")) || Flag(TEXT("CountyReloadGraphics")))
		{
			if (ReadSettings(S)) UE_LOG(LogTemp,Display,TEXT("County graphics loaded local profile"));
		}
		if (Flag(TEXT("CountyDaylight"))) S.Light=0;
		if (Flag(TEXT("GoldenHour"))) S.Light=1;
		if (Flag(TEXT("CountyTSR"))) { S.AA=1; S.Scale=85; S.Preset=4; }
		if (Flag(TEXT("CountyProfile")) && !Flag(TEXT("CountyShort"))) S.Scale=100;
		Validate(S);
		UE_LOG(LogTemp,Display,TEXT("County adapter %s TSR=%d"),*Adapter(),SupportsTSR());
		if (!Update(S)) UE_LOG(LogTemp,Error,TEXT("County lighting initialization failed"));
	}

	void AddPlants(UInstancedStaticMeshComponent* Group,bool bGrass,int32 StartCm,int32 EndCm)
	{
		Scene.Bands.Add(FBand{Group,bGrass,StartCm,EndCm});
		Scene.Bands.Last().Update(Scene.Active);
	}

	UMaterialInstanceDynamic* LeafMaterial(UMaterialInterface* Parent)
	{
		if (!Parent) return nullptr;
		auto* MID=UMaterialInstanceDynamic::Create(Parent,Scene.Owner.Get());
		MID->SetScalarParameterValue(TEXT("Breeze"),Scene.Active.Wind*.01f);
		Scene.Leaves.Add(MID);
		return MID;
	}

#if WITH_DEV_AUTOMATION_TESTS
	bool VerifyFields(AMotorcyclePawn& Bike)
	{
		const FSettings Fresh;
		auto Reset=Defaults();
		if (Fresh.Mirrors!=3 || (County::Showcase() && (Reset.Preset!=Ultra || Reset.Mirrors!=3))) return false;
		const auto* Rig=Bike.FindComponentByClass<UBikeVisuals>();
		if (!Rig || HasMirrors()!=RequestMirrors()) return false;
		UE_LOG(LogTemp,Display,TEXT("County graphics registry fields=%d liveMirrors=%d preset=%d scheduledInterval=%.8f sec"),
			Fields().Num(),HasMirrors(),Current().Preset,Rig->ScheduledMirrorInterval);
		if (HasMirrors())
		{
			if (!FMath::IsNearlyEqual(Rig->ScheduledMirrorInterval,MirrorInterval(),1.e-6) ||
				(County::Showcase() && !FMath::IsNearlyEqual(MirrorInterval(),1./30.,1.e-6))) return false;
		}
		else if (Rig->ScheduledMirrorInterval!=0.) return false;
		constexpr int32 ExpectedHz[]={10,15,30,30},ExpectedScale[]={75,90,100,112};
		for (int32 I=0; I<=Cinematic; ++I)
		{
			SetPreset(Reset,I);
			if (MirrorHz[Reset.Mirrors]!=ExpectedHz[I] || Reset.Scale!=ExpectedScale[I] ||
				Reset.Grass!=I || Reset.Trees!=I || Reset.Shadows!=I) return false;
		}
		Recommend(Reset,135.f,260.f);
		if (Reset.Preset!=Ultra || Reset.Mirrors!=3 || Reset.Grass!=2 || Reset.Scale!=100) return false;
		int32 Counts[4]{};
		TSet<FString> Keys;
		for (const auto& F : Fields())
		{
			++Counts[static_cast<uint8>(F.Group)];
			if (!*F.Label || !*F.Help || !*F.Key || Keys.Contains(F.Key) || F.Step<=0 ||
				Readout(Fresh,F).IsEmpty() || !FMath::IsWithinInclusive(Fresh.*F.Member,F.Low,F.High)) return false;
			Keys.Add(F.Key);
			for (const auto& Other : Fields()) if (&Other!=&F && F.Member==Other.Member) return false;
			FSettings Draft;
			const bool bOptionalHardware=F.Member==&FSettings::AA || F.Member==&FSettings::Mirrors;
			if ((Unavailable(F,false,false)!=nullptr)!=bOptionalHardware) return false;
			if (bOptionalHardware && (Step(Draft,F,-1,false,false) || Draft!=Fresh)) return false;
			Draft.*F.Member=F.Low;
			if (!Step(Draft,F,1,true,true) || Draft.*F.Member<=F.Low) return false;
			if (!Step(Draft,F,-1,true,true) || Draft.*F.Member!=F.Low) return false;
			Draft.*F.Member=(F.Member==&FSettings::Preset ? Cinematic : F.High);
			if (!Step(Draft,F,-1,true,true) || Draft.*F.Member>=F.High) return false;
			if (!Step(Draft,F,1,true,true) || Draft.*F.Member!=(F.Member==&FSettings::Preset ? Cinematic : F.High)) return false;
		}
		return Counts[0]==7 && Counts[1]==7 && Counts[2]==3 && Counts[3]==3;
	}

	bool CheckState()
	{
		FSettings Saved;
		const auto& S=Scene.Active;
		auto* Dome=Scene.Dome.Get();
		if (!ReadSettings(Saved) || !(Saved==S) || !Dome || !Dome->GetMaterial(0) || Scene.Bands.IsEmpty()) return false;
		return Dome->GetMaterial(0)->GetName()==(S.Light ? TEXT("M_GoldenSky") : TEXT("M_CountySky")) &&
			IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod"))->GetInt()==(S.AA ? 4 : 2) &&
			IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))->GetInt()==S.Scale;
	}
#endif
}
