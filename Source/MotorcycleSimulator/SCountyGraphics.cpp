#include "SCountyGraphics.h"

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

namespace CountyPanel
{
	using FOptions = CountyGraphics::FSettings;
	struct FRow
	{
		const TCHAR* Label;
		int32 FOptions::*Field;
		int32 Min, Max, Step;
	};
	constexpr FRow Rows[] = {
		{TEXT("Time of day"), &FOptions::Light, 0, 1, 1},
		{TEXT("Sun intensity"), &FOptions::Sun, 50, 150, 5},
		{TEXT("Valley haze"), &FOptions::Haze, 0, 180, 5},
		{TEXT("Cloud shade"), &FOptions::Clouds, 0, 100, 5},
		{TEXT("Foliage wind"), &FOptions::Wind, 0, 200, 10},
		{TEXT("Exposure"), &FOptions::Exposure, -10, 10, 1},
		{TEXT("Quality preset"), &FOptions::Preset, 0, 3, 1},
		{TEXT("Anti-aliasing"), &FOptions::AA, 0, 1, 1},
		{TEXT("Resolution scale"), &FOptions::Scale, 67, 120, 5},
		{TEXT("Grass range"), &FOptions::Grass, 0, 3, 1},
		{TEXT("Tree range"), &FOptions::Trees, 0, 3, 1},
		{TEXT("Shadows"), &FOptions::Shadows, 0, 3, 1},
		{TEXT("Mirror refresh"), &FOptions::Mirrors, 0, 3, 1},
		{TEXT("Low beam output"), &FOptions::LowGain, 20, 200, 5},
		{TEXT("Half-spread"), &FOptions::LowSpread, 12, 34, 1},
		{TEXT("Cutoff below level"), &FOptions::LowCutoff, 6, 30, 1},
		{TEXT("High beam output"), &FOptions::HighGain, 20, 200, 5},
		{TEXT("Half-spread"), &FOptions::HighSpread, 4, 13, 1},
		{TEXT("Pitch"), &FOptions::HighPitch, -30, 10, 1}
	};
	constexpr int32 Count = UE_ARRAY_COUNT(Rows);
	constexpr int32 QualityStart = 6;
	constexpr int32 LampStart = 13;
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
	bLiveMirrors=CountyGraphics::HasMirrors();
	bTSR=CountyGraphics::SupportsTSR();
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
					+ SVerticalBox::Slot().AutoHeight().Padding(0,16,0,0)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1).Padding(0,0,12,0)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ Column(0,QualityStart,TEXT("LIGHT & AIR")) ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0,13,0,0)[ Caption(CountyGraphics::Adapter(),10,Muted,true) ]
						]
						+ SHorizontalBox::Slot().FillWidth(1).Padding(12,0,0,0)[ Column(QualityStart,LampStart,TEXT("RENDERING")) ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0,14,0,0)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1).Padding(0,0,12,0)[ Column(LampStart,LampStart+3,TEXT("HEADLIGHT    /    LOW BEAM")) ]
						+ SHorizontalBox::Slot().FillWidth(1).Padding(12,0,0,0)[ Column(LampStart+3,Count,TEXT("HEADLIGHT    /    HIGH BEAM")) ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0,14,0,14)
					[
						SNew(STextBlock).Text_Lambda([this]{return Message;}).Font(Type(11)).ColorAndOpacity(Gold).WrapTextAt(760)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth()[ Action(TEXT("B   Benchmark"),[this]{ Benchmark(); }) ]
						+ SHorizontalBox::Slot().AutoWidth().Padding(8,0)[ Action(TEXT("D   Defaults"),[this]{ Restore(); }) ]
						+ SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[ Caption(TEXT("Use arrow keys to adjust"),10,Muted) ]
						+ SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)[ Action(TEXT("F5   Close"),[this]{ Close(); }) ]
						+ SHorizontalBox::Slot().AutoWidth()[ Action(TEXT("Enter   Apply & save"),[this]{ Commit(); },true) ]
					]
				]
			]
		]
	];
}

TSharedRef<SWidget> SCountyGraphics::Column(int32 First, int32 End, const TCHAR* Heading)
{
	using namespace CountyPanel;
	static const FSlateRoundedBoxBrush RowBackground(FLinearColor::White,5.f);
	auto List = SNew(SVerticalBox);
	List->AddSlot().AutoHeight().Padding(0,0,0,5)[ Caption(Heading,10,Muted,true) ];
	for (int32 I=First; I<End; ++I)
	{
		const auto Field=Rows[I].Field;
		const bool Enabled=(Field!=&FOptions::Mirrors || bLiveMirrors) && (Field!=&FOptions::AA || bTSR);
		List->AddSlot().AutoHeight().Padding(0,2)
		[
			SNew(SBorder).BorderImage(&RowBackground).Padding(FMargin(10,4,5,4))
			.BorderBackgroundColor_Lambda([this,I]() -> FSlateColor {
				return Selected==I ? FLinearColor(.023f,.13f,.138f) : FLinearColor(.016f,.031f,.045f);
			})
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
				[ Caption(Rows[I].Label,11,Enabled ? FLinearColor::White : Muted) ]
				+ SHorizontalBox::Slot().AutoWidth()
				[ SNew(SBox).WidthOverride(35).IsEnabled(Enabled)[ Action(TEXT("<"),[this,I]{Step(I,-1);}) ] ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(126).HAlign(HAlign_Center)
					[
						SNew(STextBlock).Text_Lambda([this,I]{return Readout(I);}).Font(Type(11,true))
						.ColorAndOpacity(Enabled ? Accent : Muted)
					]
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[ SNew(SBox).WidthOverride(35).IsEnabled(Enabled)[ Action(TEXT(">"),[this,I]{Step(I,1);}) ] ]
			]
		];
	}
	return List;
}

FText SCountyGraphics::Readout(int32 Index) const
{
	using namespace CountyPanel;
	const auto Field=Rows[Index].Field;
	const int32 Value=Draft.*Field;
	static constexpr const TCHAR* Presets[]={TEXT("Performance"),TEXT("High"),TEXT("Ultra"),TEXT("Cinematic"),TEXT("Custom")};
	static constexpr const TCHAR* Detail[]={TEXT("Low"),TEXT("High"),TEXT("Ultra"),TEXT("Max")};
	static constexpr const TCHAR* Rates[]={TEXT("10 Hz"),TEXT("15 Hz"),TEXT("20 Hz"),TEXT("30 Hz")};
	FString Text;
	if (Field==&FOptions::Light) Text=Value ? TEXT("Golden Hour") : TEXT("Daylight");
	else if (Field==&FOptions::Preset) Text=Presets[FMath::Clamp(Value,0,4)];
	else if (Field==&FOptions::AA) Text=Value ? TEXT("TSR") : TEXT("TAA");
	else if (Field==&FOptions::Exposure) Text=FString::Printf(TEXT("%+.1f EV"),Value*.1);
	else if (Field==&FOptions::LowSpread || Field==&FOptions::HighSpread) Text=FString::Printf(TEXT("%d deg"),Value);
	else if (Field==&FOptions::LowCutoff || Field==&FOptions::HighPitch) Text=FString::Printf(TEXT("%.1f deg"),Value*.1);
	else if (Field==&FOptions::Mirrors) Text=bLiveMirrors ? Rates[FMath::Clamp(Value,0,3)] : TEXT("Static");
	else if (Field==&FOptions::Grass || Field==&FOptions::Trees || Field==&FOptions::Shadows)
		Text=Detail[FMath::Clamp(Value,0,3)];
	else Text=FString::Printf(TEXT("%d%%"),Value);
	return FText::FromString(Text);
}

void SCountyGraphics::Step(int32 Index, int32 Direction)
{
	using namespace CountyPanel;
	if (BenchmarkDelay) return;
	Selected=Index;
	const FRow& Row=Rows[Index];
	if ((Row.Field==&FOptions::Mirrors && !bLiveMirrors) || (Row.Field==&FOptions::AA && !bTSR)) return;
	int32& Value=Draft.*Row.Field;
	int32 Next=Value+Row.Step*Direction;
	if (Row.Field==&FOptions::Light || Row.Field==&FOptions::AA) Next=1-Value;
	if (Row.Field==&FOptions::Scale)
	{
		if (Direction<0) Next=((Value-1)/5)*5;
		else Next=(Value/5+1)*5;
		// Include the original Showcase scale between the regular 5% increments.
		if ((Value<112 && Next>112) || (Value>112 && Next<112)) Next=112;
	}
	if (Row.Field==&FOptions::Preset && Value>Row.Max) Next=Direction>0 ? Row.Min : Row.Max;
	Next=FMath::Clamp(Next,Row.Min,Row.Max);
	if (Next==Value) return;
	if (Row.Field==&FOptions::Preset) CountyGraphics::SetPreset(Draft,Next);
	else
	{
		Value=Next;
		if (Index>QualityStart && Index<LampStart) Draft.Preset=4;
	}
	Message=FText::FromString(TEXT("Unsaved changes. Press Enter to apply or Esc to discard."));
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
	if (CountyGraphics::Apply(Draft))
	{
		Draft=CountyGraphics::Current();
		Message=FText::FromString(TEXT("Settings saved. Press F5 to return to the ride."));
	}
	else Message=FText::FromString(TEXT("Could not save the settings. Check the game log before closing."));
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
	if (Key==EKeys::Up || Key==EKeys::Gamepad_DPad_Up)
		Selected=(Selected+CountyPanel::Count-1)%CountyPanel::Count;
	else if (Key==EKeys::Down || Key==EKeys::Gamepad_DPad_Down)
		Selected=(Selected+1)%CountyPanel::Count;
	else if (Key==EKeys::Left || Key==EKeys::Gamepad_DPad_Left) Step(Selected,-1);
	else if (Key==EKeys::Right || Key==EKeys::Gamepad_DPad_Right) Step(Selected,1);
	else if (!Event.IsRepeat())
	{
		if (Key==EKeys::F5 || Key==EKeys::Escape || Key==EKeys::Gamepad_FaceButton_Right) Close();
		else if (Key==EKeys::Enter || Key==EKeys::Gamepad_FaceButton_Bottom) Commit();
		else if (Key==EKeys::D || Key==EKeys::Gamepad_FaceButton_Left) Restore();
		else if (Key==EKeys::B || Key==EKeys::Gamepad_FaceButton_Top) Benchmark();
		else return FReply::Unhandled();
	}
	return FReply::Handled();
}

FReply SCountyGraphics::OnMouseButtonDown(const FGeometry&, const FPointerEvent&)
{
	return FReply::Handled().SetUserFocus(AsShared());
}
