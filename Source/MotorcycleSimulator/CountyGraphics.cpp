#include "CountyGraphics.h"
#include "County.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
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
	bool HasMirrors() { return (County::Showcase() || Flag(TEXT("CountyMirrors"))) && !Flag(TEXT("NoCountyMirrors")); }
	double MirrorInterval()
	{
		constexpr double Rates[]={10.,15.,20.,30.};
		return 1./Rates[Scene.Active.Mirrors];
	}
	FSettings Current() { return Scene.Active; }
	void SetPreset(FSettings& S,int32 Index)
	{
		S.Preset=FMath::Clamp(Index,0,3);
		S.Grass=S.Trees=S.Shadows=S.Mirrors=S.Preset;
		constexpr int32 Scale[]={75,90,100,112};
		S.Scale=Scale[S.Preset];
		S.AA=(S.Preset<=1 && SupportsTSR()) ? 1 : 0;
	}
	FSettings Defaults()
	{
		FSettings S;
		SetPreset(S,County::Showcase() ? 2 : 1);
		S.Light=Flag(TEXT("GoldenHour")) ? 1 : 0;
		return S;
	}
	FString Benchmark(FSettings& S)
	{
		// This is deliberately advisory. Never apply global engine scalability
		// groups or mutate GameUserSettings while the rider is previewing.
		const auto Perf=Scalability::BenchmarkQualityLevels(3);
		const float CPU=Perf.CPUBenchmarkResults,GPU=Perf.GPUBenchmarkResults;
		UE_LOG(LogTemp,Display,TEXT("County benchmark CPU=%.1f GPU=%.1f"),CPU,GPU);
		if (!(CPU>0 && GPU>0)) return TEXT("Benchmark unavailable. Your settings are unchanged.");
		SetPreset(S,GPU>=260 && CPU>=135 ? 2 : GPU>=180 && CPU>=90 ? 1 : 0);
		return FString::Printf(TEXT("CPU %.0f	GPU %.0f	Suggested preset ready. Apply to keep."),CPU,GPU);
	}

	struct FValue { const TCHAR* Key; int32 FSettings::* Member; int32 Low,High; bool bOptional=false; };
	static constexpr FValue Fields[]={
		{TEXT("light"),&FSettings::Light,0,1},{TEXT("preset"),&FSettings::Preset,0,4},
		{TEXT("aa"),&FSettings::AA,0,1},{TEXT("scale"),&FSettings::Scale,67,120},
		{TEXT("grass"),&FSettings::Grass,0,3},{TEXT("trees"),&FSettings::Trees,0,3},
		{TEXT("shadows"),&FSettings::Shadows,0,3},{TEXT("mirrors"),&FSettings::Mirrors,0,3},
		{TEXT("sun"),&FSettings::Sun,50,150},{TEXT("haze"),&FSettings::Haze,0,180},
		{TEXT("exposure"),&FSettings::Exposure,-10,10},{TEXT("wind"),&FSettings::Wind,0,200},
		{TEXT("clouds"),&FSettings::Clouds,0,100},
		{TEXT("lowGain"),&FSettings::LowGain,20,200,true},{TEXT("highGain"),&FSettings::HighGain,20,200,true},
		{TEXT("lowSpread"),&FSettings::LowSpread,12,34,true},{TEXT("highSpread"),&FSettings::HighSpread,4,13,true},
		{TEXT("lowCutoff"),&FSettings::LowCutoff,6,30,true},{TEXT("highPitch"),&FSettings::HighPitch,-30,10,true}
	};

	static FString File()
	{
		return FPaths::ProjectSavedDir()/(Flag(TEXT("CountyTest")) ? TEXT("Automation/CountyGraphics.json") : TEXT("County/Graphics.json"));
	}
	static void Validate(FSettings& S)
	{
		for (const auto& F : Fields)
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
		for (const auto& F : Fields)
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
		for (const auto& F : Fields) Data->SetNumberField(F.Key,S.*F.Member);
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
