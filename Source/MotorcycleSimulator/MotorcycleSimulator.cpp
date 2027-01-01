// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "MotorcycleSimulator.h"
#include "Modules/ModuleManager.h"

#include "CountyLoading.h"
#include "FlintFramePace.h"
#include "PlayerExperience.h"
#include "MoviePlayer.h"
#include "ContentStreaming.h"
#include "Engine/GameViewportClient.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#endif
#include "Widgets/SLeafWidget.h"
#include "Styling/CoreStyle.h"
#include "Rendering/DrawElements.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "IImageWrapperModule.h"
#include "IImageWrapper.h"
#include "Misc/FileHelper.h"

class SCountyLoading final : public SLeafWidget
{
	TSharedPtr<FSlateDynamicImageBrush> Photo,Logo;
	bool Ice=false;
	static TSharedPtr<FSlateDynamicImageBrush> Read(const FString& Name,EImageFormat Format)
	{
		auto& Images=FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
		auto Decoder=Images.CreateImageWrapper(Format);
		TArray<uint8> Bytes,Pixels;
		if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectDir()/TEXT("Saved/Garage05")/Name)) ||
			!Decoder->SetCompressed(Bytes.GetData(),Bytes.Num()) || !Decoder->GetRaw(ERGBFormat::BGRA,8,Pixels)) return {};
		// MoviePlayer and the world overlap. Retiring the movie brush must not evict
		// the viewport's texture from Slate's name-keyed resource table.
		static int32 Serial=0;
		const FName Id(*FString::Printf(TEXT("Garage05.Load.%d.%s"),++Serial,*Name));
		return FSlateDynamicImageBrush::CreateWithImageData(Id,FVector2f(Decoder->GetWidth(),Decoder->GetHeight()),Pixels);
	}
	float WordmarkWidth=0.f, StatusWidth=0.f;
public:
	float Reveal=0.f;
	SLATE_BEGIN_ARGS(SCountyLoading) {}
	SLATE_END_ARGS()
	void Construct(const FArguments&)
	{
		ForceVolatile(true);
		if(Garage05::On())
		{
			FPlayerPreferences Pref;
			Ice=Pref.Load() && Pref.bIceFluo;
			Photo=Read(Ice?TEXT("IceFluo.jpg"):TEXT("Graphite.jpg"),EImageFormat::JPEG);
			Logo=Read(TEXT("FC.png"),EImageFormat::PNG);
			UE_LOG(LogTemp,Display,TEXT("Garage loading photo=%d logo=%d ice=%d"),int(Photo.IsValid()),int(Logo.IsValid()),int(Ice));
		}
		// Measure on the game thread. The movie player can paint from its loading thread.
		const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		WordmarkWidth=Measure->Measure(FString(CountyLoading::Wordmark),
			FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),CountyLoading::WordmarkSize)).X;
		StatusWidth=Measure->Measure(FString(CountyLoading::Status),
			FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),CountyLoading::StatusSize)).X;
	}
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(800,450); }
	virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& List,
		int32 Layer,const FWidgetStyle&,bool) const override
	{
		const auto Size=G.GetLocalSize();
		if (Size.X<1 || Size.Y<1) return Layer;
		const auto* White=FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
		if(Garage05::On())
		{
			const float W=Size.X,H=Size.Y,S=FMath::Min(W/1920,H/1080),X=FMath::Min(.048f*W,.104f*H);
			const auto Ink=FLinearColor::FromSRGBColor(FColor(10,23,29)), Paper=FLinearColor::FromSRGBColor(FColor(252,246,228));
			auto Box=[&](int Z,float U,float V,float A,float B,const FSlateBrush* Brush,FLinearColor Color)
			{
				FSlateDrawElement::MakeBox(List,Layer+Z,G.ToPaintGeometry(FVector2f(A,B),FSlateLayoutTransform(FVector2f(U,V))),Brush,ESlateDrawEffect::None,Color);
			};
			Box(0,0,0,W,H,White,Ink);
			if(Photo)
			{
				float K=FMath::Max(W*.78f/Photo->ImageSize.X,H/Photo->ImageSize.Y);
				float A=Photo->ImageSize.X*K,B=Photo->ImageSize.Y*K;
				Box(1,W*.22f+(W*.78f-A)*.3f,(H-B)*.55f,A,B,Photo.Get(),FLinearColor::White);
			}
			for(int i=0;i<240;i++)
			{
				float T=i/240.f;
				auto Color=Ink;Color.A=T<.24f?1.f:T<.31f?1.f-.11f*(T-.24f)/.07f:.89f*(.77f-T)/.46f;
				if(Color.A>0)Box(2,FMath::RoundToFloat(T*W),0,FMath::RoundToFloat((i+1)*W/240)-FMath::RoundToFloat(T*W),H,White,Color);
				Color.A=(T-.55f)/.47f;
				if(Color.A>0)Box(3,0,FMath::RoundToFloat(T*H),W,FMath::RoundToFloat((i+1)*H/240)-FMath::RoundToFloat(T*H),White,Color);
			}
			if(Logo)Box(4,X,H*.05f,.97f*X,.498f*X,Logo.Get(),Paper);
			auto Label=[&](FString Value,float Y,int Pt,const TCHAR* Style)
			{
				FSlateDrawElement::MakeText(List,Layer+5,G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(S,FVector2f(X,Y))),
					Value,FCoreStyle::GetDefaultFontStyle(Style,Pt),ESlateDrawEffect::None,Pt==54 ? FLinearColor::FromSRGBColor(FColor(255,180,127)) : Paper);
			};
			Label(Ice?TEXT("ICE FLUO"):TEXT("GRAPHITE"),.448f*H,54,TEXT("BoldItalic"));
			Label(TEXT("L O A D I N G"),.906f*H,12,TEXT("Bold"));
			float Track=W-X*2-145*S;
			Box(4,X+145*S,.917f*H,Track,6*S,White,FLinearColor(.08f,.1f,.1f));
			float Phase=.5f+.5f*FMath::Sin(float(FMath::Fmod(FPlatformTime::Seconds(),2.5)*2.513274));
			Box(5,X+145*S+Phase*.76f*Track,.917f*H,Track*.24f,6*S,White,FLinearColor::FromSRGBColor(FColor(252,99,45)));
			return Layer+5;
		}
		// Fade through the bottom ridge colour. Fading thousands of overlapping
		// individual strips would leave a grid of dark seams over the cockpit.
		constexpr float Split=.28f;
		if (Reveal<Split) CountyLoading::Paint(Size.X,Size.Y,[&](float X,float Y,float W,float H,FLinearColor C)
		{
			FSlateDrawElement::MakeBox(List,Layer,G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(FVector2f(X,Y))),
				White,ESlateDrawEffect::None,C);
		},[&](const TCHAR* Text,float X,float Y,float Pt,FLinearColor C)
		{
			const bool bWordmark=Text==CountyLoading::Wordmark;
			const int32 Nominal=bWordmark ? CountyLoading::WordmarkSize : CountyLoading::StatusSize;
			const float Scale=Pt/Nominal, Left=X-.5f*Scale*(bWordmark ? WordmarkWidth : StatusWidth);
			FSlateDrawElement::MakeText(List,Layer+1,G.ToPaintGeometry(FVector2f(Size),FSlateLayoutTransform(Scale,FVector2f(Left,Y))),
				FString(Text),FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),Nominal),ESlateDrawEffect::None,C);
		});
		if (Reveal<=0.f) return Layer+1;
		const float Alpha=Reveal<Split ? FMath::SmoothStep(0.f,Split,Reveal) :
			1.f-FMath::SmoothStep(Split,1.f,Reveal);
		FSlateDrawElement::MakeBox(List,Layer+2,G.ToPaintGeometry(),White,ESlateDrawEffect::None,
			FLinearColor(.004f,.012f,.023f,Alpha));
		return Layer+2;
	}
};

TSharedRef<SWidget> MakeGarageLoading()
{
	return SNew(SCountyLoading).Visibility(EVisibility::HitTestInvisible);
}

FCockpitLoading::FCockpitLoading(UGameViewportClient& Client) : Viewport(&Client)
{
	Start=Last=FPlatformTime::Seconds();
	Cover=SNew(SCountyLoading).Visibility(EVisibility::HitTestInvisible);
	Client.AddViewportWidgetContent(Cover.ToSharedRef(),MAX_int32);
	Draw=Client.OnEndDraw().AddLambda([this] { ++Frames; });
	UE_LOG(LogTemp,Display,TEXT("Cockpit loading covered"));
}

FCockpitLoading::~FCockpitLoading()
{
	if (auto* Client=Viewport.Get())
	{
		Client->OnEndDraw().Remove(Draw);
		Client->RemoveViewportWidgetContent(Cover.ToSharedRef());
	}
}

bool FCockpitLoading::Finished(bool bSceneReady, bool bRearStarted)
{
	if (!Viewport.IsValid()) return true;
	const double Now=FPlatformTime::Seconds();
	const double Elapsed=Now-Start;
	const double Step=Now-Last;
	Last=Now;
	const bool bDrew=Frames!=Sampled;
	if (!Sampled && bDrew) FirstDraw=Now;
#if WITH_DEV_AUTOMATION_TESTS
	static const bool Check=FParse::Param(FCommandLine::Get(),TEXT("CockpitLoadingCheck")) &&
		FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) && FApp::IsUnattended();
	if (Check && Sampled<3 && Frames>=3)
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Covered.png"),true,false);
#endif
	Sampled=Frames;
	if (!bRevealing)
	{
		auto& Streaming=IStreamingManager::Get();
		const int32 Wanted=Streaming.IsTextureStreamingEnabled() ?
			Streaming.GetRenderAssetStreamingManager().GetNumWantingResources() : 0;
		int32 Assets=0, Shaders=0;
#if WITH_EDITOR
		Assets=FAssetCompilingManager::Get().GetNumRemainingAssets();
		if (GShaderCompilingManager) Shaders=GShaderCompilingManager->GetNumRemainingJobs();
#endif
		// Require consecutive drawn frames after the last stall or resource request.
		// Global queues can include unrelated background work. Never wait indefinitely.
		if (!bSceneReady || !bRearStarted || !bDrew || Step>.1 || Wanted || Assets || Shaders || IsAsyncLoading())
		{
			Stable=0;
			Quiet=0.;
		}
		else
		{
			++Stable;
			Quiet+=Step;
		}
		const bool bReady=Stable>=28 && Quiet>=.6;
		// Map construction or a minimized window can take longer than the
		// watchdog. Start its clock only once the viewport has actually drawn.
		if (!bReady && (!Frames || Now-FirstDraw<15.)) return false;
		bRevealing=true;
		UE_LOG(LogTemp,Display,TEXT("Cockpit loading reveal ready=%d seconds=%.3f draws=%d stable=%d scene=%d rear=%d wanted=%d assets=%d shaders=%d async=%d"),
			bReady,Elapsed,Frames,Stable,bSceneReady,bRearStarted,Wanted,Assets,Shaders,IsAsyncLoading());
		return false;
	}
	// Limit the visible step after a hitch. Do not re-cover during the ride.
	if (bDrew) Fade+=FMath::Min(Step,.05);
	constexpr double FadeSeconds=.75;
#if WITH_DEV_AUTOMATION_TESTS
	if (Check && Cover->Reveal<.64f && Fade>=.64*FadeSeconds)
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Fading.png"),true,false);
#endif
	Cover->Reveal=float(Fade/FadeSeconds);
	if (Fade<FadeSeconds) return false;
	UE_LOG(LogTemp,Display,TEXT("Cockpit loading complete seconds=%.3f draws=%d"),Elapsed,Frames);
#if WITH_DEV_AUTOMATION_TESTS
	if (Check)
	{
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Revealed.png"),true,false);
			return false;
		}),.35f);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
		{
			FPlatformMisc::RequestExit(false);
			return false;
		}),1.2f);
	}
#endif
	return true;
}

class FCountyModule final : public FDefaultGameModuleImpl
{
public:
	virtual void ShutdownModule() override
	{
		FlintFramePace::Stop();
	}

	virtual void StartupModule() override
	{
		FlintFramePace::Start();
		if (!IsRunningCommandlet() && (FPlayerExperience::WantsTitle() || FPlayerExperience::WantsCockpitLoading()) &&
			IsMoviePlayerEnabled() && GetMoviePlayer())
		{
			FLoadingScreenAttributes Loading;
			Loading.bAutoCompleteWhenLoadingCompletes=true;
			Loading.WidgetLoadingScreen=SNew(SCountyLoading);
			GetMoviePlayer()->SetupLoadingScreen(Loading);
			UE_LOG(LogTemp,Display,TEXT("Flint County loading screen registered"));
		}
	}
};
IMPLEMENT_PRIMARY_GAME_MODULE(FCountyModule, MotorcycleSimulator, "MotorcycleSimulator");
