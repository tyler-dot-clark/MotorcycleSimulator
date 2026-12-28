#include "SCountyGraphics.h"
#include "CountyDisplay.h"

#include "RiderController.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElementTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Text/STextBlock.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "InputKeyEventArgs.h"
#endif

namespace CountyPanel
{
	using CountyGraphics::EGroup;
	using CountyGraphics::Fields;
	const FLinearColor PanelColor(.008f,.017f,.026f,.99f);
	const FLinearColor Muted(.46f,.60f,.68f);
	const FLinearColor Accent(.12f,.94f,.74f);
	const FLinearColor Gold(1.f,.66f,.25f);

	// Small decorative ridge above the settings. Only painted while paused.
	class SRidge : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SRidge) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&) { SetClipping(EWidgetClipping::ClipToBounds); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(198,64); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& List,
			int32 Layer, const FWidgetStyle&, bool) const override
		{
			static const FSlateRoundedBoxBrush Sun(FLinearColor::White,18.f);
			static const FLinearColor Hills[]={{.067f,.35f,.32f},{.027f,.17f,.18f},{.012f,.070f,.087f}};
			FSlateDrawElement::MakeBox(List,Layer,G.ToPaintGeometry(FVector2f(36,36), FSlateLayoutTransform(FVector2f(119,6))),
				&Sun,ESlateDrawEffect::None,Gold);
			for (int32 I=0; I<3; ++I)
			{
				const auto* Brush=FCoreStyle::Get().GetBrush("WhiteBrush");
				// Narrow fills avoid the miter spikes of a very wide line at the bends.
				for (int32 X=0; X<198; ++X)
				{
					const float Y=30.f+11.f*I+6.f*FMath::Sin(.061f*X+2.f*I)+1.4f*FMath::Sin(.18f*X+I);
					FSlateDrawElement::MakeBox(List,Layer+1+I,
						G.ToPaintGeometry(FVector2f(1.1f,64.f-Y),FSlateLayoutTransform(FVector2f(X,Y))),
						Brush,ESlateDrawEffect::None,Hills[I]);
				}
			}
			return Layer+3;
		}
	};

	FSlateFontInfo Type(int32 Size, bool Bold = false)
	{
		return FCoreStyle::GetDefaultFontStyle(Bold ? "Bold" : "Regular",Size);
	}

	TSharedRef<SWidget> Caption(const FString& S, int32 Size, FLinearColor Color, bool Bold = false)
	{
		return SNew(STextBlock).Text(FText::FromString(S)).Font(Type(Size,Bold)).ColorAndOpacity(Color);
	}

	TSharedRef<SWidget> Action(const TCHAR* Label, TFunction<void()> Callback, bool Primary = false)
	{
		static const FButtonStyle Flat = FButtonStyle()
			.SetNormal(FSlateRoundedBoxBrush(FLinearColor(.038f,.070f,.093f),5.f))
			.SetHovered(FSlateRoundedBoxBrush(FLinearColor(.073f,.195f,.22f),5.f))
			.SetPressed(FSlateRoundedBoxBrush(PanelColor,5.f));
		static const FButtonStyle Save = FButtonStyle()
			.SetNormal(FSlateRoundedBoxBrush(Accent,5.f))
			.SetHovered(FSlateRoundedBoxBrush(FLinearColor(.4f,1.f,.85f),5.f))
			.SetPressed(FSlateRoundedBoxBrush(FLinearColor(.08f,.61f,.45f),5.f));
		return SNew(SButton).ButtonStyle(Primary ? &Save : &Flat).IsFocusable(false)
			.ContentPadding(FMargin(10,6)).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.OnClicked_Lambda([Callback=MoveTemp(Callback)]{ Callback(); return FReply::Handled(); })
			[ Caption(Label,11,Primary ? PanelColor : FLinearColor::White,true) ];
	}
}

void SCountyGraphics::Construct(const FArguments& Args)
{
	using namespace CountyPanel;
	Rider=Args._Rider;
	Draft=CountyGraphics::Current();
	Message=FText::FromString(TEXT("Apply to save these settings. Close to discard pending changes."));
	static const FSlateRoundedBoxBrush Frame(PanelColor,13.f);
	ChildSlot
	[
		SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
		.HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(852).Padding(14)
			[
				SNew(SBorder).BorderImage(&Frame).Padding(24)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ Caption(TEXT("FLINT COUNTY    /    RIDE PAUSED"),10,Accent,true) ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[ Caption(TEXT("Environment & graphics"),22,FLinearColor::White,true) ]
						]
						+ SHorizontalBox::Slot().AutoWidth()[ SNew(SRidge) ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)[ Pages() ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0,14,0,14)
					[
						SNew(STextBlock).Text_Lambda([this]{
							if (bTestingMode)
								return FText::FromString(FString::Printf(TEXT("Keep this display mode? Restoring the previous mode in %d seconds."),CountyGraphics::Video::Seconds()));
							const auto& Field=CountyGraphics::Fields()[Selected];
							if (CountyGraphics::Graphics01() && !BenchmarkDelay)
								return FText::FromString(Message.ToString()+TEXT("\n")+CountyGraphics::Description(Draft,Field));
							if (!BenchmarkDelay && Field.Member==&CountyGraphics::FSettings::Cycle)
								return FText::FromString(Message.ToString()+TEXT("\n")+Field.Help);
							const auto Why=CountyGraphics::DisabledReason(Field,Draft);
							return Why.IsEmpty() || BenchmarkDelay ? Message : FText::FromString(Message.ToString()+TEXT("\n")+Why);
						}).Font(Type(11)).ColorAndOpacity(Gold).WrapTextAt(760)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox).Visibility_Lambda([this]{ return bTestingMode ? EVisibility::Collapsed : EVisibility::Visible; })
						+ SHorizontalBox::Slot().AutoWidth()[ Action(TEXT("B   Benchmark"),[this]{ Benchmark(); }) ]
						+ SHorizontalBox::Slot().AutoWidth().Padding(8,0)[ Action(TEXT("D   Defaults"),[this]{ Restore(); }) ]
						+ SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Center).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text_Lambda([this]{
								return FText::FromString(CountyGraphics::Fields()[Selected].Member==&CountyGraphics::FSettings::Preset
									? TEXT("R / RB   Reapply preset") : TEXT("Use arrow keys to adjust"));
							}).Font(Type(10)).ColorAndOpacity(Muted)
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)[ Action(TEXT("F5   Close"),[this]{ Close(); }) ]
						+ SHorizontalBox::Slot().AutoWidth()[ Action(TEXT("Enter   Apply & save"),[this]{ Commit(); },true) ]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox).Visibility_Lambda([this]{ return bTestingMode ? EVisibility::Visible : EVisibility::Collapsed; })
						+ SHorizontalBox::Slot().FillWidth(1).Padding(0,0,8,0)[ Action(TEXT("Esc / B   Revert"),[this]{ RevertMode(); }) ]
						+ SHorizontalBox::Slot().FillWidth(1)[ Action(TEXT("Enter / A   Keep & save"),[this]{ Commit(); },true) ]
					]
				]
			]
		]
	];
}

bool SCountyGraphics::SecondPage() const
{
	using namespace CountyPanel;
	const auto G=Fields()[Selected].Group;
	return CountyGraphics::Graphics01() && (G==EGroup::Display || G==EGroup::Environment || G==EGroup::LowBeam || G==EGroup::HighBeam);
}

void SCountyGraphics::SwitchPage()
{
	if (bTestingMode || BenchmarkDelay || !CountyGraphics::Graphics01()) return;
	Selected=SecondPage() ? 0 : CountyGraphics::Fields().IndexOfByPredicate([](const auto& F){ return F.Group==CountyGraphics::EGroup::Display; });
}

TSharedRef<SWidget> SCountyGraphics::Pages()
{
	using namespace CountyPanel;
	auto List=SNew(SVerticalBox).IsEnabled_Lambda([this]{ return !bTestingMode; });
	const bool Expanded=CountyGraphics::Graphics01();
	if (Expanded)
	{
		List->AddSlot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text_Lambda([this]{
					return FText::FromString(SecondPage() ? TEXT("02    DISPLAY, WORLD & BEAMS") : TEXT("01    LIGHT, IMAGE & MIRRORS"));
				}).Font(Type(11,true)).ColorAndOpacity(Accent)
			]
			+ SHorizontalBox::Slot().AutoWidth()[ Action(TEXT("Tab / LB   Switch page"),[this]{ SwitchPage(); }) ]
		];
	}
	auto Pair=[&](bool bSecond,EGroup A,const TCHAR* LabelA,EGroup B,const TCHAR* LabelB)
	{
		List->AddSlot().AutoHeight().Padding(0,12,0,0)
		[
			SNew(SHorizontalBox).Visibility_Lambda([this,bSecond]{ return SecondPage()==bSecond ? EVisibility::Visible : EVisibility::Collapsed; })
			+ SHorizontalBox::Slot().FillWidth(1).Padding(0,0,10,0)[ Column(A,LabelA) ]
			+ SHorizontalBox::Slot().FillWidth(1).Padding(10,0,0,0)[ Column(B,LabelB) ]
		];
	};
	Pair(false,EGroup::LightAir,TEXT("LIGHT & AIR"),EGroup::Rendering,TEXT("RENDERING"));
	if (Expanded)
	{
		Pair(false,EGroup::Image,TEXT("IMAGE & MOTION"),EGroup::RearView,TEXT("MIRRORS"));
		Pair(true,EGroup::Display,TEXT("DISPLAY"),EGroup::Environment,TEXT("ENVIRONMENT"));
	}
	Pair(Expanded,EGroup::LowBeam,TEXT("HEADLIGHT    /    LOW BEAM"),EGroup::HighBeam,TEXT("HEADLIGHT    /    HIGH BEAM"));
	List->AddSlot().AutoHeight().Padding(0,10,0,0)[ Caption(CountyGraphics::Adapter(),10,Muted,true) ];
	return List;
}

TSharedRef<SWidget> SCountyGraphics::Column(CountyGraphics::EGroup Group, const TCHAR* Heading)
{
	using namespace CountyPanel;
	static const FSlateRoundedBoxBrush RowBackground(FLinearColor::White,5.f);
	auto List = SNew(SVerticalBox);
	List->AddSlot().AutoHeight().Padding(0,0,0,5)[ Caption(Heading,10,Muted,true) ];
	for (int32 I=0; I<Fields().Num(); ++I)
	{
		const auto& Field=Fields()[I];
		if (Field.Group!=Group) continue;
		const auto Enabled=[this,I]{return CountyGraphics::DisabledReason(Fields()[I],Draft).IsEmpty();};
		const bool Preset=Field.Member==&CountyGraphics::FSettings::Preset;
		List->AddSlot().AutoHeight().Padding(0,2)
		[
			SNew(SBorder).BorderImage(&RowBackground).Padding(FMargin(10,4,5,4))
			.ToolTipText_Lambda([this,I]{ return FText::FromString(CountyGraphics::Description(Draft,Fields()[I])); })
			.BorderBackgroundColor_Lambda([this,I]() -> FSlateColor {
				return Selected==I ? FLinearColor(.023f,.13f,.138f) : FLinearColor(.016f,.031f,.045f);
			})
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
				[ SNew(STextBlock).Text(FText::FromString(Field.Label)).Font(Type(11)).ColorAndOpacity_Lambda([Enabled]() -> FSlateColor { return Enabled() ? FLinearColor::White : Muted; }) ]
				+ SHorizontalBox::Slot().AutoWidth()
				[ SNew(SBox).WidthOverride(35).IsEnabled_Lambda(Enabled)[ Action(TEXT("<"),[this,I]{Step(I,-1);}) ] ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(126).HAlign(HAlign_Center)
					[
						SNew(SButton).ButtonStyle(FCoreStyle::Get(),TEXT("NoBorder")).ContentPadding(0)
						.IsFocusable(false).OnClicked_Lambda([this,I, Preset]{
							Selected=I;
							if (Preset) Step(I,0);
							return FReply::Handled();
						})
						[
							SNew(STextBlock).Text_Lambda([this,I]{return Readout(I);}).Font(Type(11,true))
							.ColorAndOpacity_Lambda([Enabled]() -> FSlateColor { return Enabled() ? Accent : Muted; })
						]
					]
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[ SNew(SBox).WidthOverride(35).IsEnabled_Lambda(Enabled)[ Action(TEXT(">"),[this,I]{Step(I,1);}) ] ]
			]
		];
	}
	return List;
}

FText SCountyGraphics::Readout(int32 Index) const
{
	return FText::FromString(CountyGraphics::Readout(Draft,CountyGraphics::Fields()[Index]));
}

void SCountyGraphics::Step(int32 Index, int32 Direction)
{
	if (BenchmarkDelay) return;
	Selected=Index;
	const auto& Row=CountyGraphics::Fields()[Index];
	if (Direction==0)
	{
		if (Row.Member!=&CountyGraphics::FSettings::Preset) return;
		if (!CountyGraphics::ReapplyPreset(Draft))
		{
			Message=FText::FromString(Draft.Preset==Row.High
				? TEXT("Choose a named preset to reapply it.") : TEXT("The draft already matches this preset."));
			return;
		}
	}
	else if (!CountyGraphics::Adjust(Draft,Row,Direction)) return;
	Message=FText::FromString(Draft!=CountyGraphics::Current()
		? TEXT("Unsaved changes. Press Enter to apply or Esc to discard.") : TEXT("No pending changes."));
}

void SCountyGraphics::Restore()
{
	if (BenchmarkDelay) return;
	Draft=CountyGraphics::Defaults();
	Message=FText::FromString(TEXT("Defaults selected. Press Enter to apply or Esc to discard."));
}

void SCountyGraphics::Commit()
{
	if (BenchmarkDelay) return;
	if (!bTestingMode && CountyGraphics::Video::Changed(Draft))
	{
		bTestingMode=CountyGraphics::Video::Preview(Draft);
		if (!bTestingMode) Message=FText::FromString(TEXT("That display mode is unavailable. Choose a different size."));
		return;
	}
	const bool bSaved=bTestingMode ? CountyGraphics::Video::Commit(Draft) : CountyGraphics::Apply(Draft);
	bTestingMode=false;
	if (bSaved)
	{
		Draft=CountyGraphics::Current();
		Message=FText::FromString(TEXT("Settings saved. Press F5 to return to the ride."));
	}
	else Message=FText::FromString(TEXT("Could not save the settings. Check the game log before closing."));
}

void SCountyGraphics::RevertMode()
{
	CountyGraphics::Video::Revert(Draft);
	bTestingMode=false;
	Message=FText::FromString(TEXT("Previous display mode restored. Other edits remain in your draft."));
}

void SCountyGraphics::Benchmark()
{
	if (BenchmarkDelay) return;
	Message=FText::FromString(TEXT("Testing graphics performance. The display may pause briefly."));
	BenchmarkDelay=2;
}

void SCountyGraphics::Tick(const FGeometry& Geometry, double Time, float Delta)
{
	SCompoundWidget::Tick(Geometry,Time,Delta);
	if (bTestingMode && !CountyGraphics::Video::Seconds()) RevertMode();
	if (BenchmarkDelay && --BenchmarkDelay==0)
		Message=FText::FromString(CountyGraphics::Benchmark(Draft));
}

void SCountyGraphics::Close()
{
	if (Rider.IsValid() && Rider->IsGraphicsOpen()) Rider->ToggleGraphics();
}

FReply SCountyGraphics::OnPreviewKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	const FKey Key=Event.GetKey();
	if (bTestingMode)
	{
		if (!Event.IsRepeat() && (Key==EKeys::Enter || Key==EKeys::Gamepad_FaceButton_Bottom)) Commit();
		else if (Key==EKeys::Escape || Key==EKeys::F5 || Key==EKeys::Gamepad_FaceButton_Right) RevertMode();
		return FReply::Handled();
	}
	if (Key==EKeys::Up || Key==EKeys::Gamepad_DPad_Up)
		Selected=(Selected+CountyGraphics::Fields().Num()-1)%CountyGraphics::Fields().Num();
	else if (Key==EKeys::Down || Key==EKeys::Gamepad_DPad_Down)
		Selected=(Selected+1)%CountyGraphics::Fields().Num();
	else if (Key==EKeys::Left || Key==EKeys::Gamepad_DPad_Left) Step(Selected,-1);
	else if (Key==EKeys::Right || Key==EKeys::Gamepad_DPad_Right) Step(Selected,1);
	else if (!Event.IsRepeat())
	{
		if (Key==EKeys::F5 || Key==EKeys::Escape || Key==EKeys::Gamepad_FaceButton_Right) Close();
		else if (Key==EKeys::Enter || Key==EKeys::Gamepad_FaceButton_Bottom) Commit();
		else if (Key==EKeys::D || Key==EKeys::Gamepad_FaceButton_Left) Restore();
		else if (Key==EKeys::B || Key==EKeys::Gamepad_FaceButton_Top) Benchmark();
		else if (Key==EKeys::R || Key==EKeys::Gamepad_RightShoulder) Step(Selected,0);
		else if (Key==EKeys::Tab || Key==EKeys::Gamepad_LeftShoulder) SwitchPage();
		else return FReply::Unhandled();
	}
	return FReply::Handled();
}

FReply SCountyGraphics::OnMouseButtonDown(const FGeometry&, const FPointerEvent&)
{
	return FReply::Handled().SetUserFocus(AsShared());
}

#if WITH_DEV_AUTOMATION_TESTS
bool CountyGraphics::VerifyF5(ARiderController& PC)
{
	if (!FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) || PC.IsGraphicsOpen() || !CheckState()) return false;
	const auto Initial=Current();
	const auto Open=[&]()
	{
		PC.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::F5,IE_Pressed,1.f));
		PC.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::F5,IE_Released,0.f));
		return PC.GetGraphicsPanel();
	};
	auto Panel=Open();
	const auto Press=[&](FKey Key)
	{
		Panel->OnPreviewKeyDown(FGeometry(),FKeyEvent(Key,FModifierKeysState(),0,false,0,0));
	};
	const auto Select=[&](int32 FSettings::* Member)
	{
		for (const auto& Row : Fields())
		{
			if (Row.Member==Member) return true;
			Press(EKeys::Down);
		}
		return false;
	};
	if (!Panel || Panel->PendingSettings()!=Initial) return false;
	Press(EKeys::D);
	if (Panel->PendingSettings()!=Defaults() || Current()!=Initial) return false;
	Press(EKeys::Escape);
	if (PC.IsGraphicsOpen() || Current()!=Initial || !CheckState()) return false;

	// Emulate a previously saved Ultra profile. Opening and canceling a
	// deliberate re-selection must leave the old override intact on disk.
	auto Legacy=Initial;
	SetPreset(Legacy,2);
	const auto Expanded=Legacy;
	Legacy.Mirrors=Graphics01() ? 4 : 2;
	if (Graphics01()) Legacy.Preset=4;
	if (!Apply(Legacy) || Current()!=Legacy || !CheckState()) return false;
	Panel=Open();
	if (!Panel || Panel->PendingSettings()!=Legacy || !Select(&FSettings::Preset)) return false;
	if (Graphics01())
	{
		Press(EKeys::Gamepad_DPad_Left);
		Press(EKeys::Gamepad_DPad_Left);
	}
	Press(EKeys::Gamepad_RightShoulder);
	if (Panel->PendingSettings()!=Expanded || Expanded.Mirrors!=3 || Current()!=Legacy) return false;
	Press(EKeys::Escape);
	if (PC.IsGraphicsOpen() || Current()!=Legacy || !CheckState() || !Apply(Initial)) return false;

	Panel=Open();
	if (!Panel || Panel->PendingSettings()!=Initial || !Select(&FSettings::Sun)) return false;
	auto Edited=Initial;
	Edited.Sun+=Initial.Sun<=145 ? 5 : -5;
	Press(Edited.Sun>Initial.Sun ? EKeys::Right : EKeys::Left);
	if (Panel->PendingSettings()!=Edited || Current()!=Initial) return false;
	Press(EKeys::Enter);
	Press(EKeys::F5);
	if (PC.IsGraphicsOpen() || Current()!=Edited || !CheckState()) return false;
	Panel=Open();
	if (!Panel || Panel->PendingSettings()!=Edited || !Select(&FSettings::Periphery)) return false;
	Press(EKeys::Gamepad_DPad_Right);
	Edited.Periphery=1-Initial.Periphery;
	if (Panel->PendingSettings()!=Edited || Current()==Edited) return false;
	Press(EKeys::Enter);
	Press(EKeys::F5);
	return !PC.IsGraphicsOpen() && Current()==Edited && CheckState();
}
#endif
