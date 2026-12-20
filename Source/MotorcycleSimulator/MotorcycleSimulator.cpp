// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "MotorcycleSimulator.h"
#include "Modules/ModuleManager.h"

#include "CountyLoading.h"
#include "PlayerExperience.h"
#include "MoviePlayer.h"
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
		CountyLoading::Paint(Size.X,Size.Y,[&](float X,float Y,float W,float H,FLinearColor C)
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
		return Layer+1;
	}
};

class FCountyModule final : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override
	{
		if (!IsRunningCommandlet() && FPlayerExperience::WantsTitle() && IsMoviePlayerEnabled() && GetMoviePlayer())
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
