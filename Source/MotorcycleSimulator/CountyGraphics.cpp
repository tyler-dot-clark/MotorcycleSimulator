#include "CountyGraphics.h"
#include "CountyDisplay.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CountyShade.h"
#include "Engine/World.h"
#endif
#include "CountyClock.h"
#include "CountySky.h"
#include "Saddle.h"
#include "Components/PointLightComponent.h"
#include "County.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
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
#include "Materials/Material.h"
#include "MotorcyclePawn.h"
#endif
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace CountyGraphics
{
	// Long-range, lighter Roadside blades have their own streaming cells.
	// Keep the largest live choice resident so an Apply never exposes an empty band.
	constexpr float BladeRange[]={.51f,.78f,1.f,1.5f,1.8f};
	double BladeResidencyM() { return Graphics01() ? 118. : 82.; }

	struct FBand
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Group;
		bool bGrass;
		int32 Start,End;
		bool bLongGrass;

		void Update(const FSettings& S) const
		{
			constexpr float Range[]={.51f,.78f,1.f,1.19f};
			const float Scale=bLongGrass && Graphics01() ? BladeRange[S.Grass] :
				Range[bGrass ? FMath::Min(S.Grass,3) : S.Trees];
			if (auto* Mesh=Group.Get())
				Mesh->SetCullDistances(FMath::RoundToInt(Start*Scale),FMath::RoundToInt(End*Scale));
		}
	};

	// One standalone local ride. Components and materials belong to its scene,
	// never to this cache. Begin replaces all handles on a new world.
	struct FRuntime
	{
		FSettings Active;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		TSharedPtr<ISceneViewExtension,ESPMode::ThreadSafe> ParkedShade;
#endif
		CountyClock::FPhase Phase;
		struct FFixture
		{
			TWeakObjectPtr<ULocalLightComponent> Light;
			float Peak, Threshold;
		};
		struct FWindow
		{
			TWeakObjectPtr<UMaterialInstanceDynamic> Material;
			FName Parameter;
			FLinearColor Day, Night;
			float Threshold;
		};
		TArray<FFixture> Fixtures;
		TArray<FWindow> Windows;
		float LastDark=-1.f;
		bool bTitle=false;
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
	static void SizeRear(const FSettings& S)
	{
		const auto* Camera=RearCamera.Get();
		if (!Graphics01() || !Camera || !Camera->TextureTarget) return;
		// Keep the 36:11 optical aspect, glass UVs and full 360 m culling volume.
		constexpr int32 Units[]={16,18,20,24};
		const int32 Unit=Units[S.MirrorQuality];
		auto* Target=Camera->TextureTarget.Get();
		if (Target->SizeX!=36*Unit || Target->SizeY!=11*Unit)
			Target->ResizeTarget(36*Unit,11*Unit);
		UE_LOG(LogTemp,Display,TEXT("G01 rear=%dx%d fov=%.1f reach=%.1f lod=%.2f"),
			Target->SizeX,Target->SizeY,Camera->FOVAngle,Camera->MaxViewDistanceOverride,Camera->LODDistanceFactor);
	}
	void RegisterMirrors(USceneCaptureComponent2D* Capture)
	{
		RearCamera=Capture;
		SizeRear(Scene.Active);
	}
	bool HasMirrors() { return RequestMirrors() && RearCamera.IsValid(); }

	static constexpr int32 MirrorHz[]={10,15,20,30,60};
	double MirrorInterval() { return 1./MirrorHz[Scene.Active.Mirrors]; }
	FSettings Current() { return Scene.Active; }

	bool Graphics01()
	{
		static const bool Enabled=Flag(TEXT("Graphics01"));
		return Enabled;
	}
	static constexpr int32 Ultra=2, Cinematic=3, Custom=4;
	const TCHAR* PresetName(int32 Index)
	{
		static constexpr const TCHAR* Names[]={TEXT("Performance"),TEXT("High"),TEXT("Ultra"),TEXT("Cinematic"),TEXT("Custom")};
		return Graphics01() && Index==1 ? TEXT("Balanced") : Names[FMath::Clamp(Index,0,Custom)];
	}
	void SetPreset(FSettings& S,int32 Index)
	{
		S.Preset=FMath::Clamp(Index,0,Cinematic);
		if (Graphics01())
		{
			// Keep the accepted visibility bands, day cycle, comfort choices,
			// display mode and frame pacing independent of image quality.
			struct FQuality
			{
				int32 AA,Scale,AAQuality,Sharpen,Textures,AF,Shadows,Distance,AO,Reflections,Atmosphere,Detail,MirrorQuality,Bloom;
			};
			static constexpr FQuality Levels[]={
				{0, 75,2,15,2,16,1,2,0,0,0,2,0, 5},
				{1, 75,1,10,2,16,2,2,1,1,0,2,1,10},
				// Ultra samples the canopy at native resolution. Leave TSR selectable.
				{0,100,2,10,2,16,2,2,1,1,0,2,2,10},
				{1,100,3,10,3,16,3,3,3,3,3,3,3,10}
			};
			const auto& Q=Levels[S.Preset];
			S.AA=Q.AA==1 && !SupportsTSR() ? 0 : Q.AA;
			S.Scale=Q.AA==1 && !S.AA ? FMath::Max(Q.Scale,100) : Q.Scale;
			S.AAQuality=Q.AAQuality;
			S.Sharpen=Q.Sharpen;
			S.Textures=Q.Textures;
			S.AF=Q.AF;
			S.Trees=2;
			S.Grass=S.Preset==Ultra ? 3 : S.Preset==Cinematic ? 4 : 2;
			S.Shadows=Q.Shadows;
			S.ShadowDistance=Q.Distance;
			S.AO=Q.AO;
			S.Reflections=Q.Reflections;
			S.Atmosphere=Q.Atmosphere;
			S.Detail=Q.Detail;
			S.MirrorQuality=Q.MirrorQuality;
			S.Mirrors=3;
			S.Bloom=Q.Bloom;
			return;
		}
		// Legacy profiles retain their original choices and rates.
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
		SetPreset(S,Graphics01() || County::Showcase() ? Ultra : 1);
		if (Graphics01())
		{
			Video::Initialize(S);
			int32 Seed;
			if (FParse::Value(FCommandLine::Get(),TEXT("GraphicsPreset="),Seed) && FMath::IsWithinInclusive(Seed,0,Cinematic))
				SetPreset(S,Seed);
		}
		S.Light=Flag(TEXT("GoldenHour")) ? 1 : 0;
		return S;
	}
	static FString Recommend(FSettings& Draft,float CPU,float GPU)
	{
		if (!(CPU>0 && GPU>0)) return TEXT("Benchmark unavailable. Your settings are unchanged.");
		SetPreset(Draft,GPU>=260 && CPU>=135 ? Ultra : GPU>=180 && CPU>=90 ? 1 : 0);
		return FString::Printf(TEXT("CPU %.0f   GPU %.0f   Suggested %s. Apply to keep."),CPU,GPU,PresetName(Draft.Preset));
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
		{TEXT("light"),TEXT("Time of day"),TEXT("Choose the starting light for each ride. With the cycle off, it stays fixed."),
			EGroup::LightAir,&FSettings::Light,0,3,1},
		{TEXT("cycle"),TEXT("Day / Night Cycle"),TEXT("A full day takes 60 minutes of riding. Turn off to return to the selected time."),
			EGroup::LightAir,&FSettings::Cycle,0,1,1,true},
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
	TConstArrayView<FField> Fields()
	{
		if (!Graphics01()) return MakeArrayView(Registry);
		static const TArray<FField> Expanded=[] {
			TArray<FField> Rows;
			auto Copy=[&](EGroup Group)
			{
				for (auto F : Registry)
				{
					if (F.Group!=Group) continue;
					if (F.Member==&FSettings::Exposure || F.Member==&FSettings::Periphery) F.Group=EGroup::Image;
					Rows.Add(F);
				}
			};
			Copy(EGroup::LightAir);
			Rows.Append({
				{TEXT("preset"),TEXT("Quality preset"),TEXT("Choose a profile for this ride. Editing an image setting creates a Custom profile."),EGroup::Rendering,&FSettings::Preset,0,Custom,1},
				{TEXT("aa"),TEXT("Anti-aliasing"),TEXT("TAA and TSR use motion history. FXAA smooths one frame at a time."),EGroup::Rendering,&FSettings::AA,0,3,1},
				{TEXT("aaQuality"),TEXT("Smoothing quality"),TEXT("Higher quality spends more GPU time smoothing fine edges."),EGroup::Rendering,&FSettings::AAQuality,0,3,1},
				{TEXT("scale"),TEXT("Resolution scale"),TEXT("Below 100% reconstructs a smaller image. Above 100% renders extra detail."),EGroup::Rendering,&FSettings::Scale,67,150,5},
				{TEXT("sharpen"),TEXT("Sharpening"),TEXT("Bring out pavement detail. High values can outline leaves and signs."),EGroup::Rendering,&FSettings::Sharpen,0,100,5},
				{TEXT("textures"),TEXT("Texture quality"),TEXT("Choose the detail retained in streamed textures."),EGroup::Rendering,&FSettings::Textures,0,3,1},
				{TEXT("af"),TEXT("Anisotropic filtering"),TEXT("Keep gravel, stripes and pavement clear at shallow angles."),EGroup::Rendering,&FSettings::AF,1,16,1},
				{TEXT("windowMode"),TEXT("Window mode"),TEXT("Borderless fills your desktop. Windowed lets you choose a smaller size."),EGroup::Display,&FSettings::WindowMode,0,2,1},
				{TEXT("resolution"),TEXT("Display resolution"),TEXT("Choose a window size. Confirm within 15 seconds to keep it."),EGroup::Display,&FSettings::Resolution,0,327679999,1},
				{TEXT("vsync"),TEXT("VSync"),TEXT("Match display refresh to prevent tearing. This can add input latency."),EGroup::Display,&FSettings::VSync,0,1,1},
				{TEXT("frameLimit"),TEXT("Frame rate limit"),TEXT("Cap display frames per second. Bike physics still runs at 120 Hz."),EGroup::Display,&FSettings::FrameLimit,0,240,1},
				{TEXT("shadows"),TEXT("Shadow quality"),TEXT("Choose the detail of sunlight and shade on the road."),EGroup::Environment,&FSettings::Shadows,0,3,1},
				{TEXT("shadowDistance"),TEXT("Shadow distance"),TEXT("Control how far moving sunlight casts shadows."),EGroup::Environment,&FSettings::ShadowDistance,0,3,1},
				{TEXT("ao"),TEXT("Ambient occlusion"),TEXT("Add contact shading under vegetation and around structures."),EGroup::Environment,&FSettings::AO,0,3,1},
				{TEXT("reflections"),TEXT("Reflections"),TEXT("Adjust scene reflections independently of the rear cameras."),EGroup::Environment,&FSettings::Reflections,0,3,1},
				{TEXT("grass"),TEXT("Grass range"),TEXT("Extend the fine roadside blades. Longer ranges cost more in open fields."),EGroup::Environment,&FSettings::Grass,0,4,1},
				{TEXT("trees"),TEXT("Tree range"),TEXT("Choose the viewing distance for trees and shrubs."),EGroup::Environment,&FSettings::Trees,0,3,1},
				{TEXT("detail"),TEXT("World detail"),TEXT("Adjust distant object detail without moving scenery."),EGroup::Environment,&FSettings::Detail,0,3,1},
				{TEXT("atmosphere"),TEXT("Volumetric fog"),TEXT("Render light through mist. Valley haze is controlled separately."),EGroup::Environment,&FSettings::Atmosphere,0,3,1},
				{TEXT("bloom"),TEXT("Bloom"),TEXT("Soften bright highlights around lamps and reflected sunlight."),EGroup::Image,&FSettings::Bloom,0,100,5},
				{TEXT("motionBlur"),TEXT("Motion blur"),TEXT("Add blur to moving objects. Off keeps the clearest view."),EGroup::Image,&FSettings::MotionBlur,0,100,5},
				{TEXT("mirrorQuality"),TEXT("Mirror detail"),TEXT("Set the detail rendered in both rear cameras."),EGroup::RearView,&FSettings::MirrorQuality,0,3,1},
				{TEXT("mirrors"),TEXT("Mirror refresh"),TEXT("Target per mirror. 30 Hz is recommended. Faster updates use more GPU time."),EGroup::RearView,&FSettings::Mirrors,3,4,1}
			});
			Copy(EGroup::LowBeam);
			Copy(EGroup::HighBeam);
			// F5 traverses both paired columns in reading order.
			static constexpr int32 Order[]={0,1,6,7,4,5,2,3};
			Rows.StableSort([](const FField& A,const FField& B){return Order[int32(A.Group)]<Order[int32(B.Group)];});
			return Rows;
		}();
		return MakeArrayView(Expanded);
	}

	const TCHAR* LightName(int32 Light)
	{
		static constexpr const TCHAR* Names[]={TEXT("Day"),TEXT("Golden Hour"),TEXT("Sunrise"),TEXT("Night")};
		return Names[FMath::Clamp(Light,0,3)];
	}

	FString Readout(const FSettings& S,const FField& F)
	{
		const auto Field=F.Member;
		const int32 Value=S.*Field;
		static constexpr const TCHAR* Detail[]={TEXT("Low"),TEXT("High"),TEXT("Ultra"),TEXT("Max")};
		if (Field==&FSettings::Light) return LightName(Value);
		if (Field==&FSettings::Cycle || Field==&FSettings::Periphery || Field==&FSettings::VSync) return Value ? TEXT("On") : TEXT("Off");
		if (Field==&FSettings::Preset) return PresetName(Value);
		if (Field==&FSettings::AA) return Value==1 ? TEXT("TSR") : Value==2 ? TEXT("FXAA") : Value==3 ? TEXT("Off") : TEXT("TAA");
		if (Field==&FSettings::WindowMode) return Value==1 ? TEXT("Borderless") : Value==2 ? TEXT("Windowed") : TEXT("Fullscreen");
		if (Field==&FSettings::Resolution) return Video::SizeLabel(S);
		if (Field==&FSettings::FrameLimit) return Value ? FString::Printf(TEXT("%d FPS"),Value) : FString(TEXT("Uncapped"));
		if (Field==&FSettings::AF) return FString::Printf(TEXT("%dx"),Value);
		if (Field==&FSettings::Exposure) return FString::Printf(TEXT("%+.1f EV"),Value*.1);
		if (Field==&FSettings::LowSpread || Field==&FSettings::HighSpread) return FString::Printf(TEXT("%d deg"),Value);
		if (Field==&FSettings::LowCutoff || Field==&FSettings::HighPitch) return FString::Printf(TEXT("%.1f deg"),Value*.1);
		if (Field==&FSettings::Mirrors)
			return HasMirrors() ? FString::Printf(TEXT("%d Hz"),MirrorHz[FMath::Clamp(Value,0,int32(UE_ARRAY_COUNT(MirrorHz))-1)]) : FString(TEXT("Static"));
		if (Field==&FSettings::MirrorQuality && !HasMirrors()) return TEXT("Static");
		if (Field==&FSettings::AAQuality && S.AA==3) return TEXT("Off");
		if ((Field==&FSettings::AO || Field==&FSettings::Reflections || Field==&FSettings::Atmosphere) && Value==0) return TEXT("Off");
		if (Graphics01() && Field==&FSettings::Grass)
			return FString::Printf(TEXT("%.0f m"),58.8f*BladeRange[FMath::Clamp(Value,0,4)]);
		if (Field==&FSettings::Grass || Field==&FSettings::Trees || Field==&FSettings::Shadows ||
			F.Group==EGroup::Environment || Field==&FSettings::Textures || Field==&FSettings::AAQuality || Field==&FSettings::MirrorQuality)
			return Detail[FMath::Clamp(Value,0,3)];
		return FString::Printf(TEXT("%d%%"),Value);
	}

	static const TCHAR* Unavailable(const FField& F,bool bTSR,bool bMirrors)
	{
		if (F.Member==&FSettings::AA && !bTSR && !Graphics01())
			return TEXT("TSR is unavailable on this renderer. The ride uses TAA.");
		if ((F.Member==&FSettings::Mirrors || F.Member==&FSettings::MirrorQuality) && !bMirrors)
			return TEXT("Live mirrors are unavailable in this session. Static mirrors do not refresh.");
		return nullptr;
	}
	FString DisabledReason(const FField& F,const FSettings& Draft)
	{
		if (F.Member==&FSettings::WindowMode || F.Member==&FSettings::Resolution)
		{
			if (!Video::Available()) return TEXT("A standalone game window is required for display changes.");
			if (F.Member==&FSettings::Resolution && Draft.WindowMode!=2) return TEXT("Choose Windowed to adjust the display size. Borderless uses the desktop resolution.");
		}
		if (F.Member==&FSettings::AAQuality && Draft.AA==3) return TEXT("Choose an anti-aliasing method to adjust smoothing quality.");
		const TCHAR* Reason=Unavailable(F,SupportsTSR(),HasMirrors());
		return Reason ? FString(Reason) : FString();
	}
	FString Description(const FSettings& Draft,const FField& F)
	{
		const auto Reason=DisabledReason(F,Draft);
		if (!Reason.IsEmpty()) return Reason;
		if (Graphics01() && F.Member==&FSettings::Preset)
		{
			if (Draft.Preset==Cinematic) return TEXT("Maximum detail. May run below 60 FPS.");
			if (Draft.Preset==Ultra) return TEXT("Recommended ride quality for the RTX 3070.");
			if (Draft.Preset==Custom) return TEXT("Your own mix. Choose a preset to replace the image settings.");
			return Draft.Preset==1 ? TEXT("Balanced detail with extra room for busy scenes.") : TEXT("Prioritize responsiveness and frame rate.");
		}
		if (Graphics01() && F.Member==&FSettings::Scale && Draft.Scale<100)
			return Draft.AA==1 ? TEXT("TSR reconstructs a smaller image using previous frames.") :
				Draft.AA==0 ? TEXT("TAA smooths the reduced image before display.") : TEXT("A spatial filter enlarges the reduced image.");
		return F.Help;
	}
	static constexpr int32 Limits[]={0,60,90,120,144,165,240};
	static void IdentifyPreset(FSettings& S)
	{
		for (int32 I=0; I<=Cinematic; ++I)
		{
			auto Match=S;
			SetPreset(Match,I);
			S.Preset=I;
			if (Match==S) return;
		}
		S.Preset=Custom;
	}
	static bool Step(FSettings& Draft,const FField& F,int32 Direction,bool bTSR,bool bMirrors)
	{
		if (!Direction || Unavailable(F,bTSR,bMirrors)) return false;
		const int32 Value=Draft.*F.Member;
		int32 Next=Value+(Direction>0 ? F.Step : -F.Step);
		if (F.Member==&FSettings::Light)
		{
			// Chronological navigation without renumbering the saved choices.
			static constexpr int32 Order[]={2,0,1,3};
			const auto Choices=MakeArrayView(Order);
			const int32 Index=Choices.IndexOfByKey(Value);
			Next=Choices[(Index+Choices.Num()+(Direction>0 ? 1 : -1))%Choices.Num()];
		}
		if (F.Member==&FSettings::Cycle || F.Member==&FSettings::VSync || F.Member==&FSettings::Periphery ||
			(F.Member==&FSettings::AA && !Graphics01())) Next=1-Value;
		if (F.Member==&FSettings::AA && Next==1 && !bTSR) Next=Direction>0 ? 2 : 0;
		if (F.Member==&FSettings::FrameLimit)
		{
			const auto Rates=MakeArrayView(Limits);
			Next=Rates[FMath::Clamp(Rates.IndexOfByKey(Value)+(Direction>0 ? 1 : -1),0,Rates.Num()-1)];
		}
		if (F.Member==&FSettings::AF) Next=Direction>0 ? Value*2 : Value/2;
		if (F.Member==&FSettings::Resolution || F.Member==&FSettings::WindowMode)
			return Video::Step(Draft,F.Member==&FSettings::WindowMode,Direction);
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
			if (Graphics01()) IdentifyPreset(Draft);
			else if (F.Group==EGroup::Rendering) Draft.Preset=Custom;
		}
		return true;
	}
	bool Adjust(FSettings& Draft,const FField& F,int32 Direction)
	{
		if (!DisabledReason(F,Draft).IsEmpty()) return false;
		return Step(Draft,F,Direction,SupportsTSR(),HasMirrors());
	}

	static FString File(bool bLegacy=false)
	{
		if (Graphics01() && !bLegacy)
			return FPaths::ProjectSavedDir()/(Flag(TEXT("CountyTest")) ? TEXT("Automation/CountyGraphics01.json") : TEXT("County/Graphics01.json"));
		return FPaths::ProjectSavedDir()/(Flag(TEXT("CountyTest")) ? TEXT("Automation/CountyGraphics.json") : TEXT("County/Graphics.json"));
	}
	static void Validate(FSettings& S)
	{
		for (const auto& F : Fields())
			S.*F.Member=FMath::Clamp(S.*F.Member,F.Low,F.High);
		if (S.AA==1 && !SupportsTSR())
		{
			S.AA=0;
			S.Scale=FMath::Max(100,S.Scale);
			S.Preset=4;
			UE_LOG(LogTemp,Display,TEXT("County graphics fallback to TAA"));
		}
		if (Graphics01())
		{
			if (!MakeArrayView(Limits).Contains(S.FrameLimit)) S.FrameLimit=0;
			if (!FMath::IsPowerOfTwo(S.AF)) S.AF=16;
			IdentifyPreset(S);
		}
	}
	static bool DecodeSettings(const FString& Text,FSettings& S,bool bLegacy=false)
	{
		TSharedPtr<FJsonObject> Data;
		int32 Version=0;
		const bool bExpanded=Graphics01() && !bLegacy;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Data) || !Data ||
			!Data->TryGetNumberField(TEXT("version"),Version) || Version!=(bExpanded ? 2 : 1)) return false;
		FSettings Loaded;
		const TConstArrayView<FField> Schema=bExpanded ? Fields() : MakeArrayView(Registry);
		for (const auto& F : Schema)
		{
			int32 V;
			if (!bExpanded && F.bOptional && !Data->HasField(F.Key)) continue; // pre-refinement v1
			if (!Data->TryGetNumberField(F.Key,V) || V<F.Low || V>F.High) return false;
			Loaded.*F.Member=V;
		}
		if (bExpanded && (!MakeArrayView(Limits).Contains(Loaded.FrameLimit) || !FMath::IsPowerOfTwo(Loaded.AF))) return false;
		S=Loaded;
		return true;
	}
	// Update only an exact previous named Ultra preset, in memory. Custom,
	// legacy, display and comfort settings are never migration inputs.
	static void UpgradeUltra(FSettings& S)
	{
		if (S.Preset!=Ultra || S.AA!=1 || S.Scale!=80) return;
		auto Previous=S;
		SetPreset(Previous,Ultra);
		Previous.AA=1;
		Previous.Scale=80;
		if (Previous==S) SetPreset(S,Ultra);
	}

	static bool ReadSettings(FSettings& S)
	{
		FString Text;
		// Import a v1 draft only on first use. No automatic write, no
		// replacement of the old launcher profile or a malformed v2 file.
		const bool bImport=Graphics01() && !IFileManager::Get().FileExists(*File());
		const FString Path=File(bImport);
		const int64 Size=IFileManager::Get().FileSize(*Path);
		if (Size<=0 || Size>8192 || !FFileHelper::LoadFileToString(Text,*Path) || !DecodeSettings(Text,S,bImport)) return false;
		if (Graphics01() && !bImport) UpgradeUltra(S);
		if (bImport)
		{
			Video::Initialize(S);
			int32 Seed;
			if (FParse::Value(FCommandLine::Get(),TEXT("GraphicsPreset="),Seed) && FMath::IsWithinInclusive(Seed,0,Cinematic))
				SetPreset(S,Seed);
			UE_LOG(LogTemp,Display,TEXT("Graphics01 inherited v1 settings without changing the original profile"));
		}
		return true;
	}

	static void SetOption(const TCHAR* Key,int32 Value)
	{
		if (auto* Var=IConsoleManager::Get().FindConsoleVariable(Key))
			Var->Set(Value,ECVF_SetByConsole);
	}
#include "CountyRendering.inl"
	static void ConfigureRenderer(const FSettings& S)
	{
		if (!FApp::CanEverRender() || Flag(TEXT("nullrhi"))) return;
		constexpr int32 Methods[]={2,4,1,0};
		SetOption(TEXT("r.AntiAliasingMethod"),Methods[S.AA]);
		SetOption(TEXT("r.DynamicRes.OperationMode"),0);
		SetOption(TEXT("r.ScreenPercentage"),S.Scale);
		constexpr int32 Samples[]={1,2,4,6};
		SetOption(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),Samples[S.Shadows]);
		SetOption(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),S.Shadows<2 ? 1 : 0);
		if (Saddle::Performance02() && !Flag(TEXT("P2VSM")))
		{
			static constexpr int32 Atlas[]={1024,1536,2048,4096};
			int32 Resolution=Atlas[S.Shadows];
			FParse::Value(FCommandLine::Get(),TEXT("P2Atlas="),Resolution);
			SetOption(TEXT("r.Shadow.MaxCSMResolution"),FMath::Clamp(Resolution,1024,4096));
		}
#if WITH_EDITOR
		// A streamed rigid group is stationary immediately after its edit. Give
		// it five clean frames before recaching instead of redrawing for 100.
		if (Flag(TEXT("Performance01")) && Flag(TEXT("Vegetation06")))
		{
			if (auto* Age=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.Cache.FramesStaticThreshold")))
			{
				static const int32 InitialAge=Age->GetInt();
				Age->Set(S.Cycle ? InitialAge : FMath::Min(5,InitialAge),ECVF_SetByConsole);
			}
		}
#endif
		// Use the moving-light budget only while the sun is in motion. Preserve
		// the installed scalability value when going back to fixed skies.
		if (auto* Moving=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving")))
		{
			static TOptional<float> Original;
			if (S.Cycle)
			{
				if (!Original) Original=Moving->GetFloat();
				constexpr float Bias[]={3.f,2.65f,2.25f,1.f};
				Moving->Set(Bias[S.Shadows],ECVF_SetByConsole);
			}
			else if (Original)
			{
				Moving->Set(Original.GetValue(),ECVF_SetByConsole);
				Original.Reset();
			}
		}
	}

	// Weak scene bindings are discarded by Begin. Skip constant day/night spans.
	static void UpdateLamps(UWorld* World,bool Force)
	{
		const float Dark=CountyClock::Darkness(World);
		if (!Force && (Dark==Scene.LastDark || (Dark>0.f && Dark<1.f && FMath::Abs(Dark-Scene.LastDark)<.001f))) return;
		Scene.LastDark=Dark;
		for (const auto& F : Scene.Fixtures)
			if (auto* Lamp=F.Light.Get())
				Lamp->SetIntensity(F.Peak*FMath::SmoothStep(F.Threshold,1.f,Dark));
		for (const auto& F : Scene.Windows)
			if (auto* Glass=F.Material.Get())
				Glass->SetVectorParameterValue(F.Parameter,FMath::Lerp(F.Day,F.Night,FMath::SmoothStep(F.Threshold,1.f,Dark)));
	}

	static bool Lighting(const FSettings& S)
	{
		auto* Owner=Scene.Owner.Get();
		auto* Dome=Scene.Dome.Get();
		auto* Grade=Scene.Grade.Get();
		if (!Owner || !Dome || !Grade) return false;
		if (!CountySky::Apply(*Owner,*Dome,*Grade,Scene.Clouds.Get(),S,Scene.bTitle)) return false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		// Apply on mode changes. Neither the orbit nor the clock is filtered.
		if (Saddle::Performance021())
		{
			if (auto* Sun=Owner->FindComponentByClass<UDirectionalLightComponent>())
			{
				const bool Cycle=S.Cycle && !Scene.bTitle;
				// Camera motion moves foliage across a shadow map even at a fixed hour.
				// A clock toggle must not discard Graphics 01's shade history or
				// move the cascade split through the near canopy.
				const bool Stabilize=Cycle || (Graphics01() && !Scene.bTitle);
				if (Stabilize && ((S.Scale==100 && !S.AA) || (Graphics01() && S.AA<=1)) && Flag(TEXT("Steady021")))
				{
					if (!Scene.ParkedShade) Scene.ParkedShade=CountyShade::Create(Owner->GetWorld()->Scene);
				}
				else Scene.ParkedShade.Reset();
				// With two maps the first split is 512 / (1 + bias) metres.
				// C includes more of the roadside canopy (44.5 m vs B's 32 m)
				// before blending into the coarse outer map. Fixed light stays at 22 m.
				const float MovingBias=Flag(TEXT("Canopy021")) ? 10.5f : 15.f;
				float Bias=Stabilize ? MovingBias : 22.f;
				FParse::Value(FCommandLine::Get(),TEXT("P2SplitBias="),Bias);
				Sun->SetCascadeDistributionExponent(FMath::Clamp(Bias,1.f,30.f));
				UE_LOG(LogTemp,Display,TEXT("P021 cycle=%d splitBias=%.2f cascades=%d"),int32(Cycle),Sun->CascadeDistributionExponent,Sun->DynamicShadowCascades);
			}
		}
#endif
		UpdateLamps(Owner->GetWorld(),true);
		return true;
	}

	static bool Update(const FSettings& S,bool bKeepPhase=false)
	{
		const auto Before=Scene.Phase;
		if (!bKeepPhase && (S.Light!=Scene.Active.Light || S.Cycle!=Scene.Active.Cycle))
			Scene.Phase.Start(S.Light);
		if (!Lighting(S))
		{
			Scene.Phase=Before;
			return false;
		}
		for (const auto& Material : Scene.Leaves)
			if (Material.IsValid()) Material->SetScalarParameterValue(TEXT("Breeze"),.01f*S.Wind);
		for (const auto& Band : Scene.Bands)
			if ((Band.bGrass ? S.Grass!=Scene.Active.Grass : S.Trees!=Scene.Active.Trees)) Band.Update(S);
		ConfigureRenderer(S);
		if (Graphics01()) ApplyQuality(S);
		Scene.Active=S;
		++DisplayRevision;
		UE_LOG(LogTemp,Display,TEXT("County display light=%s AA=%s scale=%d grass=%d trees=%d shadows=%d mirrors=%.0f Hz"),
			S.Cycle ? TEXT("cycle") : S.Light==1 ? TEXT("golden") : S.Light==0 ? TEXT("day") : LightName(S.Light),
			S.AA==1 ? TEXT("TSR") : S.AA==2 ? TEXT("FXAA") : S.AA==3 ? TEXT("Off") : TEXT("TAA"),S.Scale,S.Grass,S.Trees,S.Shadows,1./MirrorInterval());
		return true;
	}

	void PreviewLight(int32 Light)
	{
		auto Preview=Current();
		if (Light==Preview.Light && !Preview.Cycle) return;
		Preview.Cycle=0;
		Preview.Light=Light;
		Update(Preview);
	}

#if WITH_DEV_AUTOMATION_TESTS
	// One timed route, a fresh settle for each variant. Never save a test override.
	bool NextQualityStudy(int32 Pass)
	{
		FString Sequence;
		if (!Graphics01() || !Flag(TEXT("CountyTest")) ||
			!FParse::Value(FCommandLine::Get(),TEXT("StudySequence="),Sequence)) return false;
		TArray<FString> Variants;
		Sequence.ParseIntoArray(Variants,TEXT("~"));
		if (!Variants.IsValidIndex(Pass)) return false;
		static const FSettings Reference=Current();
		auto S=Reference;
		TArray<FString> Options;
		Variants[Pass].ParseIntoArray(Options,TEXT("+"));
		for (const auto& Option:Options)
		{
			FString Key,Value;
			if (!Option.Split(TEXT(":"),&Key,&Value) || !Value.IsNumeric()) return false;
			const FField* Field=nullptr;
			for (const auto& F:Fields()) if (Key.Equals(F.Key)) { Field=&F; break; }
			if (!Field || Field->Group==EGroup::Display || Field->Member==&FSettings::Preset)
				return false;
			S.*Field->Member=FCString::Atoi(*Value);
		}
		Validate(S);
		UE_LOG(LogTemp,Display,TEXT("G01 study pass=%d %s"),Pass+1,*Variants[Pass]);
		return Update(S,true);
	}
#endif

	bool Apply(const FSettings& Draft)
	{
		FSettings S=Draft;
		Validate(S);
		auto Data=MakeShared<FJsonObject>();
		Data->SetNumberField(TEXT("version"),Graphics01() ? 2 : 1);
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
		const auto PreviousPhase=Scene.Phase;
		if (!Update(S)) return false;
#if PLATFORM_WINDOWS
		// Keep the existing settings intact if replacement fails.
		const FString From=Files.ConvertToAbsolutePathForExternalAppForWrite(*Temp);
		const FString To=Files.ConvertToAbsolutePathForExternalAppForWrite(*Path);
		if (::MoveFileExW(*From,*To,bReplace ? MOVEFILE_REPLACE_EXISTING : 0)) return true;
#else
		if (Files.Move(*Path,*Temp,bReplace)) return true;
#endif
		Scene.Phase=PreviousPhase;
		Update(Old,true);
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
#if WITH_EDITOR
		const bool Candidate=Saddle::Performance02();
		if (Candidate)
		{
			if (!Flag(TEXT("P2NoHZB"))) SetOption(TEXT("r.InstanceCulling.OcclusionCull"),1);
			// All eight Nanite meshes in this scene are detailed V06 trunks
			// with authored raster LODs. Retain Nanite if proxies are disallowed.
			const auto* ProxyMode=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Nanite.ProxyRenderMode"));
			if (ProxyMode && ProxyMode->GetInt()==0 && !Flag(TEXT("P2Nanite"))) SetOption(TEXT("r.Nanite"),0);
		}
		if (Sun && Flag(TEXT("Vegetation06")) && Flag(TEXT("Performance01")) &&
			((Candidate && !Flag(TEXT("P2VSM"))) || Flag(TEXT("P2CSM"))))
		{
			// Conventional directional shadow maps. Allocate a shared depth atlas
			// with most texels on the near roadway while keeping the far tree line.
			// Cover the full 512 m directional field with the second cascade.
			// Bias the first toward the rider to retain narrow bands of sunlight.
			int32 Count=Candidate ? 2:3,DistanceM=Candidate ? 512:320;
			float Bias=Candidate ? 22.f:3.f;
			FParse::Value(FCommandLine::Get(),TEXT("P2SplitBias="),Bias);
			FParse::Value(FCommandLine::Get(),TEXT("P2Splits="),Count);
			FParse::Value(FCommandLine::Get(),TEXT("P2Reach="),DistanceM);
			SetOption(TEXT("r.Shadow.Virtual.Enable"),0);
			Sun->SetDynamicShadowDistanceMovableLight(100.f*FMath::Clamp(DistanceM,100,600));
			Sun->SetDynamicShadowCascades(FMath::Clamp(Count,1,4));
			Sun->SetCascadeDistributionExponent(FMath::Clamp(Bias,1.f,Count==2 ? 30.f:10.f));
			Sun->SetCascadeTransitionFraction(.18f);
			Sun->SetShadowDistanceFadeoutFraction(.18f);
			if (Candidate)
			{
				float Definition=0.f;
				FParse::Value(FCommandLine::Get(),TEXT("P2Penumbra="),Definition);
				Sun->ShadowSharpen=FMath::Clamp(Definition,0.f,1.f);
				Sun->MarkRenderStateDirty();
			}
		}
#endif
		if (Flag(TEXT("CountyDaylight"))) { S.Light=0; S.Cycle=0; }
		if (Flag(TEXT("GoldenHour"))) { S.Light=1; S.Cycle=0; }
		if (Flag(TEXT("CountyTSR"))) { S.AA=1; S.Scale=85; S.Preset=4; }
		if (Flag(TEXT("CountyProfile")) && !Flag(TEXT("CountyShort"))) S.Scale=100;
		// Seed the ride cap once. A saved display choice always wins.
		if (Graphics01() && Flag(TEXT("GraphicsRideCap")) && !IFileManager::Get().FileExists(*File()))
			S.FrameLimit=60;
		StudyQuality(S);
		Validate(S);
		if (Graphics01()) RestoreDisplay(S);
		UE_LOG(LogTemp,Display,TEXT("County adapter %s TSR=%d"),*Adapter(),SupportsTSR());
		Scene.Phase.Start(S.Light);
#if WITH_DEV_AUTOMATION_TESTS
		double SeekHour;
		if (FParse::Value(FCommandLine::Get(),TEXT("AfterDarkHour="),SeekHour) && SeekHour>=0. && SeekHour<24.)
		{
			S.Cycle=1;
			Scene.Phase.SetHour(SeekHour);
		}
#endif
		if (!Update(S,true)) UE_LOG(LogTemp,Error,TEXT("County lighting initialization failed"));
#if WITH_EDITOR
		if (Sun && Flag(TEXT("Performance01")))
		{
			for (const TCHAR* Name:{TEXT("r.Shadow.Virtual.Enable"),TEXT("r.Shadow.MaxCSMResolution"),
				TEXT("r.InstanceCulling.OcclusionCull"),TEXT("r.InstanceCulling.OcclusionQueries"),
				TEXT("r.AOGlobalDistanceFieldCacheMostlyStaticSeparately"),TEXT("r.Nanite"),
				TEXT("r.Shadow.Virtual.Cache.FramesStaticThreshold"),TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving"),
				TEXT("r.AntiAliasingMethod"),TEXT("r.ScreenPercentage"),TEXT("r.DynamicRes.OperationMode"),TEXT("r.VSync")})
				if (const auto* Var=IConsoleManager::Get().FindConsoleVariable(Name))
					UE_LOG(LogTemp,Display,TEXT("P02 rendering %s=%s"),Name,*Var->GetString());
			UE_LOG(LogTemp,Display,TEXT("P02 sun cascades=%d distance_cm=%.0f distribution=%.2f sharpen=%.2f candidate=%d"),
				Sun->DynamicShadowCascades,Sun->DynamicShadowDistanceMovableLight,Sun->CascadeDistributionExponent,Sun->ShadowSharpen,int32(Candidate));
		}
#endif
		UE_LOG(LogTemp,Display,TEXT("County clock preset=%d cycle=%d hour=%.4f"),S.Light,S.Cycle,Scene.Phase.Hour());
	}

	void AddPlants(UInstancedStaticMeshComponent* Group,bool bGrass,int32 StartCm,int32 EndCm,bool bLongGrass)
	{
		Scene.Bands.Add(FBand{Group,bGrass,StartCm,EndCm,bLongGrass});
		Scene.Bands.Last().Update(Scene.Active);
		if (bLongGrass && Graphics01())
			UE_LOG(LogTemp,Display,TEXT("G01 blades startCm=%d endCm=%d residencyM=%.0f"),
				Group->InstanceStartCullDistance,Group->InstanceEndCullDistance,BladeResidencyM());
	}

#if WITH_EDITOR
	void CopyPlantBand(UInstancedStaticMeshComponent* Source,UInstancedStaticMeshComponent* Group)
	{
		for (const FBand& Band:Scene.Bands)
			if (Band.Group.Get()==Source)
			{
				AddPlants(Group,Band.bGrass,Band.Start,Band.End,Band.bLongGrass);
				return;
			}
		Group->SetCullDistances(Source->InstanceStartCullDistance,Source->InstanceEndCullDistance);
	}

	void RemovePlantBand(UInstancedStaticMeshComponent* Group)
	{
		Scene.Bands.RemoveAllSwap([Group](const FBand& Band){ return Band.Group.Get()==Group; });
	}
#endif

	UMaterialInstanceDynamic* LeafMaterial(UMaterialInterface* Parent)
	{
		if (!Parent) return nullptr;
		auto* MID=UMaterialInstanceDynamic::Create(Parent,Scene.Owner.Get());
		MID->SetScalarParameterValue(TEXT("Breeze"),Scene.Active.Wind*.01f);
		Scene.Leaves.Add(MID);
		return MID;
	}

#if WITH_DEV_AUTOMATION_TESTS
	bool VerifyTimeProfiles()
	{
		const auto& Time=Fields()[0];
		const auto& Cycle=Fields()[1];
		if (Time.Member!=&FSettings::Light || Cycle.Member!=&FSettings::Cycle ||
			FCString::Strcmp(Time.Label,TEXT("Time of day")) || FCString::Strcmp(Cycle.Label,TEXT("Day / Night Cycle"))) return false;

		FSettings Test;
		for (const auto* Name : {TEXT("Golden Hour"),TEXT("Night"),TEXT("Sunrise"),TEXT("Day")})
			if (!Adjust(Test,Time,1) || Readout(Test,Time)!=Name) return false;
		if (!Adjust(Test,Time,-1) || Test.Light!=2 || Readout(Test,Cycle)!=TEXT("Off") ||
			!Adjust(Test,Cycle,-1) || Readout(Test,Cycle)!=TEXT("On")) return false;

		// Decode actual v1 shapes, including profiles saved before the optional beam controls.
		for (int32 Id : {0,1})
		{
			FSettings Legacy;
			Legacy.Light=Id;
			Legacy.Haze=65;
			auto Json=MakeShared<FJsonObject>();
			Json->SetNumberField(TEXT("version"),1);
			for (const auto& F : Registry)
				if (!F.bOptional) Json->SetNumberField(F.Key,Legacy.*F.Member);
			FString Text;
			if (!FJsonSerializer::Serialize(Json,TJsonWriterFactory<>::Create(&Text)) ||
				!DecodeSettings(Text,Test,true) || Test!=Legacy) return false;
			Json->SetNumberField(TEXT("cycle"),2);
			Text.Reset();
			if (!FJsonSerializer::Serialize(Json,TJsonWriterFactory<>::Create(&Text)) ||
				DecodeSettings(Text,Test,true) || Test!=Legacy) return false;
		}
		return true;
	}

	bool VerifyFields(AMotorcyclePawn& Bike)
	{
		if (!VerifyTimeProfiles()) return false;
		const FSettings Fresh;
		auto Reset=Defaults();
		if (Fresh.Mirrors!=3 || (!Graphics01() && County::Showcase() && (Reset.Preset!=Ultra || Reset.Mirrors!=3))) return false;
		const auto* Rig=Bike.FindComponentByClass<UBikeVisuals>();
		if (!Rig || HasMirrors()!=RequestMirrors()) return false;
		UE_LOG(LogTemp,Display,TEXT("County graphics registry fields=%d liveMirrors=%d preset=%d scheduledInterval=%.8f sec"),
			Fields().Num(),HasMirrors(),Current().Preset,Rig->ScheduledMirrorInterval);
		if (HasMirrors())
		{
			if (!FMath::IsNearlyEqual(Rig->ScheduledMirrorInterval,MirrorInterval(),1.e-6) ||
				(County::Showcase() && (Graphics01() ? MirrorInterval()>1./30.+1.e-6 : !FMath::IsNearlyEqual(MirrorInterval(),1./30.,1.e-6)))) return false;
		}
		else if (Rig->ScheduledMirrorInterval!=0.) return false;
		constexpr int32 ExpectedHz[]={10,15,30,30},ExpectedScale[]={75,90,100,112};
		for (int32 I=0; I<=Cinematic; ++I)
		{
			SetPreset(Reset,I);
			if (Graphics01())
			{
				if (Reset.Mirrors!=3 || Reset.Grass<2 || Reset.Trees<2) return false;
				if (I==Ultra)
				{
					if (Reset.AA!=0 || Reset.Scale!=100) return false;
					auto Old=Reset;
					Old.AA=1;
					Old.Scale=80;
					auto Manual=Old;
					Manual.Preset=Custom;
					UpgradeUltra(Manual);
					UpgradeUltra(Old);
					if (!(Old==Reset) || Manual.AA!=1 || Manual.Scale!=80) return false;
				}
				IdentifyPreset(Reset);
				if (Reset.Preset!=I) return false;
				const auto Snapshot=Reset;
				Reset.Sharpen=Snapshot.Sharpen==100 ? 95 : Snapshot.Sharpen+5;
				IdentifyPreset(Reset);
				if (Reset.Preset!=Custom) return false;
				SetPreset(Reset,I);
				if (Reset!=Snapshot) return false;
			}
			else if (MirrorHz[Reset.Mirrors]!=ExpectedHz[I] || Reset.Scale!=ExpectedScale[I] ||
				Reset.Grass!=I || Reset.Trees!=I || Reset.Shadows!=I) return false;
		}
		Recommend(Reset,135.f,260.f);
		if (Reset.Preset!=Ultra || Reset.Mirrors!=3 || Reset.Grass!=(Graphics01() ? 3 : 2) || (!Graphics01() && Reset.Scale!=100)) return false;
		int32 Counts[int32(EGroup::Count)]{};
		TSet<FString> Keys;
		for (const auto& F : Fields())
		{
			++Counts[static_cast<uint8>(F.Group)];
			if (!*F.Label || !*F.Help || !*F.Key || Keys.Contains(F.Key) || F.Step<=0 ||
				Readout(Fresh,F).IsEmpty() || !FMath::IsWithinInclusive(Fresh.*F.Member,F.Low,F.High)) return false;
			Keys.Add(F.Key);
			for (const auto& Other : Fields()) if (&Other!=&F && F.Member==Other.Member) return false;
			FSettings Draft;
			if (F.Member==&FSettings::WindowMode || F.Member==&FSettings::Resolution) continue;
			const bool bOptionalHardware=(F.Member==&FSettings::AA && !Graphics01()) || F.Member==&FSettings::Mirrors || F.Member==&FSettings::MirrorQuality;
			if ((Unavailable(F,false,false)!=nullptr)!=bOptionalHardware) return false;
			if (bOptionalHardware && (Step(Draft,F,-1,false,false) || Draft!=Fresh)) return false;
			Draft.*F.Member=F.Low;
			if (!Step(Draft,F,1,true,true) || Draft.*F.Member<=F.Low) return false;
			if (!Step(Draft,F,-1,true,true) || Draft.*F.Member!=F.Low) return false;
			Draft.*F.Member=(F.Member==&FSettings::Preset ? Cinematic : F.High);
			if (!Step(Draft,F,-1,true,true) || Draft.*F.Member>=F.High) return false;
			if (!Step(Draft,F,1,true,true) || Draft.*F.Member!=(F.Member==&FSettings::Preset ? Cinematic : F.High)) return false;
		}
		if (Graphics01()) return Counts[0]==6 && Counts[1]==7 && Counts[2]==3 && Counts[3]==3 &&
			Counts[4]==4 && Counts[5]==8 && Counts[6]==4 && Counts[7]==2;
		return Counts[0]==8 && Counts[1]==7 && Counts[2]==3 && Counts[3]==3;
	}

	bool CheckState()
	{
		FSettings Saved;
		const auto& S=Scene.Active;
		auto* Dome=Scene.Dome.Get();
		if (!ReadSettings(Saved) || !(Saved==S) || !Dome || !Dome->GetMaterial(0) || Scene.Bands.IsEmpty()) return false;
		const auto* SkyMaterial=Dome->GetMaterial(0)->GetMaterial();
		const TCHAR* Expected=S.Cycle || S.Light>=2 ? TEXT("M_CycleSky") : S.Light==1 ? TEXT("M_GoldenSky") : TEXT("M_CountySky");
		constexpr int32 ExpectedAA[]={2,4,1,0};
		return SkyMaterial && SkyMaterial->GetName()==Expected &&
			IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod"))->GetInt()==ExpectedAA[S.AA] &&
			IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))->GetInt()==S.Scale;
	}
#endif
}

namespace CountyClock
{
	using CountyGraphics::Scene;
	static bool Owns(const UWorld* World)
	{
		return Scene.Owner.IsValid() && Scene.Owner->GetWorld()==World;
	}

	double Hour(const UWorld* World)
	{
		if (Owns(World)) return Scene.Phase.Hour();
		// Retain local time outside Flint County.
		return FDateTime::Now().GetTimeOfDay().GetTotalHours();
	}

	float Darkness(const UWorld* World)
	{
		if (!Owns(World) || Scene.bTitle) return 0.f;
		const float H=float(Scene.Phase.Hour());
		return 1.f-FMath::SmoothStep(4.6f,7.7f,H)+FMath::SmoothStep(18.f,20.7f,H);
	}

	void Fixture(ULocalLightComponent& Light,float Threshold)
	{
		if (!Owns(Light.GetWorld())) return;
		Scene.Fixtures.Add({&Light,Light.Intensity,Threshold});
		Light.SetIntensity(Light.Intensity*FMath::SmoothStep(Threshold,1.f,Darkness(Light.GetWorld())));
	}

	void Window(UMaterialInstanceDynamic& Material,FName Parameter,FLinearColor Day,FLinearColor Night,float Threshold)
	{
		if (!Scene.Owner.IsValid() || Material.GetTypedOuter<AActor>()!=Scene.Owner.Get()) return;
		Scene.Windows.Add({&Material,Parameter,Day,Night,Threshold});
		Material.SetVectorParameterValue(Parameter,FMath::Lerp(Day,Night,FMath::SmoothStep(Threshold,1.f,Darkness(Scene.Owner->GetWorld()))));
	}

	static void Refresh(UWorld* World)
	{
		CountySky::Tick(World);
		CountyGraphics::UpdateLamps(World,false);
	}

	void Advance(UWorld* World,float DeltaSeconds)
	{
		if (!Scene.Active.Cycle || Scene.bTitle || !Owns(World) || DeltaSeconds<=0.f) return;
		Scene.Phase.Advance(DeltaSeconds);
		Refresh(World);
	}

	void Title(bool bPreview)
	{
		if (!Scene.Owner.IsValid() || Scene.bTitle==bPreview) return;
		Scene.bTitle=bPreview;
		auto Look=Scene.Active;
		if (bPreview) { Look.Light=1; Look.Cycle=0; }
		CountyGraphics::Lighting(Look);
	}

#if WITH_DEV_AUTOMATION_TESTS
	void Seek(UWorld* World,double H)
	{
		if (!Owns(World) || H<0. || H>=24.) return;
		Scene.Phase.SetHour(H);
		if (!Scene.bTitle) Refresh(World);
	}
#endif
}
