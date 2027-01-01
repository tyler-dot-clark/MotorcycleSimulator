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

class SCountyLoading final : public SLeafWidget
{
	float WordmarkWidth=0.f, StatusWidth=0.f;
public:
	float Reveal=0.f;
	SLATE_BEGIN_ARGS(SCountyLoading) {}
	SLATE_END_ARGS()
	void Construct(const FArguments&)
	{
		ForceVolatile(true);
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
