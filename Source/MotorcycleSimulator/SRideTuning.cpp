#include "SRideTuning.h"

#include "RiderController.h"
#include "RideUnits.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

namespace RidePanel
{
	const FLinearColor Ink(.009f, .017f, .028f, .98f);
	const FLinearColor Tile(.021f, .038f, .055f);
	const FLinearColor Soft(.48f, .61f, .69f);
	const FLinearColor Mint(.10f, .92f, .70f);
	const FLinearColor Amber(1.f, .61f, .18f);

	const FSliderStyle* SliderStyle()
	{
		static const FSliderStyle Slider = FSliderStyle()
			.SetNormalBarImage(FSlateRoundedBoxBrush(FLinearColor(.26f, .39f, .48f), 2.f))
			.SetHoveredBarImage(FSlateRoundedBoxBrush(Soft, 2.f))
			.SetNormalThumbImage(FSlateRoundedBoxBrush(Mint, FVector2f(13.f, 13.f)))
			.SetHoveredThumbImage(FSlateRoundedBoxBrush(FLinearColor::White, FVector2f(15.f, 15.f)))
			.SetBarThickness(4.f);
		return &Slider;
	}

	FSlateFontInfo Font(int32 Size, bool bBold = false)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
	}

	TSharedRef<STextBlock> Label(const FString& Text, int32 Size, FLinearColor Color, bool bBold = false)
	{
		return SNew(STextBlock).Text(FText::FromString(Text)).Font(Font(Size, bBold)).ColorAndOpacity(Color);
	}

	const FButtonStyle* Style(bool bPrimary)
	{
		static const FButtonStyle Normal = FButtonStyle()
			.SetNormal(FSlateRoundedBoxBrush(FLinearColor(.047f,.085f,.115f), 5.f))
			.SetHovered(FSlateRoundedBoxBrush(FLinearColor(.095f,.18f,.22f), 5.f))
			.SetPressed(FSlateRoundedBoxBrush(Tile, 5.f));
		static const FButtonStyle Primary = FButtonStyle()
			.SetNormal(FSlateRoundedBoxBrush(Mint, 5.f))
			.SetHovered(FSlateRoundedBoxBrush(FLinearColor(.25f,1.f,.83f), 5.f))
			.SetPressed(FSlateRoundedBoxBrush(FLinearColor(.09f,.66f,.52f), 5.f));
		return bPrimary ? &Primary : &Normal;
	}
}

TSharedRef<SWidget> SRideTuning::Button(const FString& LabelText, TFunction<void()> Action, bool bPrimary)
{
	using namespace RidePanel;
	return SNew(SButton).ButtonStyle(Style(bPrimary)).ContentPadding(FMargin(12, 7))
		.HAlign(HAlign_Center).VAlign(VAlign_Center)
		.OnClicked_Lambda([Action = MoveTemp(Action)] { Action(); return FReply::Handled(); })
		[ Label(LabelText, 10, bPrimary ? Ink : FLinearColor::White, true) ];
}

void SRideTuning::Construct(const FArguments& Args)
{
	using namespace RidePanel;
	Model = Args._Model;
	Rider = Args._Rider;
	const bool bBalance = Model->GetSchema() == ETuningSchema::BalanceV5;
	const bool bWheels = bBalance || Model->GetSchema() == ETuningSchema::WheelsV4;
	const bool bManual = bWheels || Model->GetSchema() == ETuningSchema::ManualV3;
	auto Tabs = SNew(SHorizontalBox);
	auto Tab = [&](const TCHAR* Title, ETuningPage Page, bool bPresets = false)
	{
		Tabs->AddSlot().FillWidth(bWheels && Page == ETuningPage::Drive && !bPresets ? 1.5f : 1.f).Padding(0,0,4,0)
		[
			SNew(SButton).Tag(FName(Title)).ButtonStyle(Style(false)).ContentPadding(FMargin(bManual ? 3 : 8,8)).HAlign(HAlign_Center)
			.OnClicked_Lambda([this, Page, bPresets]
			{
				if (bPresets) ShowPresets();
				else ShowPage(Page);
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Font(Font(11,true)).Text(FText::FromString(Title))
				.ColorAndOpacity_Lambda([this, Page, bPresets]
				{
					return FSlateColor((bPresets ? bLibrary : (!bLibrary && CurrentPage == Page)) ? Mint : Soft);
				})
			]
		];
	};
	Tab(TEXT("Drive & brakes"), ETuningPage::Drive);
	if (bManual) Tab(TEXT("Clutch"), ETuningPage::Clutch);
	if (bWheels) Tab(TEXT("Wheels"), ETuningPage::Wheels);
	if (Model->UsesRoadModel()) Tab(TEXT("Road"), ETuningPage::Road);
	Tab(TEXT("Handling"), ETuningPage::Handling);
	Tab(TEXT("Helmet"), ETuningPage::Helmet);
	Tab(TEXT("Presets"), ETuningPage::Drive, true);

	ChildSlot
	[
		SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
		.HAlign(HAlign_Right).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(694).HeightOverride(930).Padding(FMargin(12, 72))
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Ink).Padding(20)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ Label(Model->UsesRoadModel() ? TEXT("MT-07 road dynamics") : bBalance ? TEXT("MT-07 rider balance") : bWheels ? TEXT("MT-07 wheel dynamics") : bManual ? TEXT("MT-07 manual tuning") :
								Model->GetSchema() == ETuningSchema::MT07V2 ? TEXT("MT-07 tuning") : TEXT("Legacy tuning"), 20, FLinearColor::White, true) ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)
							[
								SNew(STextBlock).Font(Font(10)).ColorAndOpacity(Mint)
								.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
								.Text_Lambda([this]
								{
									return FText::FromString(FString::Printf(TEXT("PAUSED    /    %d changed from factory    /    %s"),
										Model->Changes(), *Model->Current().Name));
								})
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[ Button(TEXT("Resume    F2"), [this] { Resume(); }, true) ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0,16,0,8)[ Tabs ]
					+ SVerticalBox::Slot().FillHeight(1)[ SAssignNew(Rows, SBox) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0,6,0,4)
					[
						SNew(STextBlock).Font(Font(10)).ColorAndOpacity(Soft)
						.Text_Lambda([this]
						{
							if (bLibrary) return FText::FromString(TEXT("Named presets keep a copy of all settings and your notes."));
							if (CurrentPage == ETuningPage::Road) return FText::FromString(TEXT("Adjust while stopped. Use F3 to compare the front and rear tires over the same stretch."));
							if (CurrentPage == ETuningPage::Wheels)
							{
								const float Front = 100.f * Model->Get(TEXT("FrontFraction"));
								return FText::FromString(FString::Printf(TEXT("Static load    /    %.1f%% front    /    %.1f%% rear    /    F3 shows load transfer in motion"),
									Front, 100.f - Front));
							}
							if (CurrentPage == ETuningPage::Clutch)
							{
								const float Span = Model->Get(TEXT("BitePullPercent")) - Model->Get(TEXT("FullPullPercent"));
								return FText::FromString(FString::Printf(TEXT("Friction zone    /    %.1f%% of lever travel    /    %.2f s during a full key release"),
									Span, .01f * Span * Model->Get(TEXT("ClutchReleaseSeconds"))));
							}
							if (CurrentPage == ETuningPage::Helmet) return FText::FromString(TEXT("Camera changes preview immediately. Zero roll keeps the horizon level."));
							if (CurrentPage == ETuningPage::Handling)
							{
								if (Model->GetSchema() == ETuningSchema::BalanceV5)
								{
									return FText::FromString(TEXT("A / D    Turn left or right     ·     F3    Watch bars and lean     ·     R    Recover after a fall"));
								}
								const float Limit = Model->Get(TEXT("YawLimitDegPerSec"));
								const float Radius = Model->Get(TEXT("TurnRadiusM"));
								if (Model->GetSchema() != ETuningSchema::LegacyV1)
								{
									const float ParkingFt = Radius * RideUnits::FeetPerMetre / (1.f + Model->Get(TEXT("ParkingBoostPercent")) * .01f);
									return FText::FromString(FString::Printf(TEXT("Parking radius %.1f ft    /    95%% turn-in %.2f s    /    95%% return %.2f s"),
										ParkingFt, .8f / Model->Get(TEXT("SteeringPerSecond")), 1.f / Model->Get(TEXT("CenteringPerSecond"))));
								}
								return FText::FromString(FString::Printf(TEXT("Full steering    /    %.1f ft radius up to %.1f mph    /    %.2f s to full lock"),
									Radius * RideUnits::FeetPerMetre, 3.6f * Radius * FMath::DegreesToRadians(Limit) * RideUnits::MphPerKmh, 1.f / Model->Get(TEXT("SteeringPerSecond"))));
							}
							if (Model->GetSchema() == ETuningSchema::BalanceV5)
							{
								return FText::FromString(FString::Printf(TEXT("Hold Shift with Space or S for %.0f%% brake pressure. Release the brake key to ease off."),
									Model->Get(TEXT("TrailPressure")) * 100.f));
							}
							return FText::FromString(FString::Printf(TEXT("Full throttle in %.2f s    /    Brake demand %.2f ft/s²    /    Speed limit %.1f mph"),
								1.f / Model->Get(TEXT("ThrottlePerSecond")),
								(Model->Get(TEXT("FrontBrakeMps2")) + Model->Get(TEXT("RearBrakeMps2"))) * RideUnits::FeetPerMetre,
								Model->Get(TEXT("TopSpeedKmh")) * RideUnits::MphPerKmh));
						})
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0,10,0,6)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
						[ Label(TEXT("SESSION NOTES"), 10, Mint, true) ]
						+ SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
						[ Button(TEXT("Revert edits"), [this] { Model->Revert(); RefreshText(); }) ]
						+ SHorizontalBox::Slot().AutoWidth()
						[ Button(TEXT("Factory defaults"), [this] { Model->Factory(); RefreshText(); }) ]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBox).HeightOverride(61)
						[
							SAssignNew(Notes, SMultiLineEditableTextBox).Tag(TEXT("SessionNotes")).Font(Font(11)).AutoWrapText(true)
							.MaximumLength(4096).HintText(FText::FromString(TEXT("What feels good? What would you change next?")))
							.OnTextChanged_Lambda([this](const FText& Text) { Model->SetNotes(Text.ToString()); })
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0,10,0,8)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1).Padding(0,0,8,0)
						[
							SAssignNew(NameBox, SEditableTextBox).Tag(TEXT("PresetName")).Font(Font(11)).MaximumLength(48)
							.HintText(FText::FromString(TEXT("Name a preset to keep a separate copy")))
							.OnTextChanged_Lambda([this](const FText&) { PendingOverwrite.Reset(); })
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							SNew(SButton).Tag(TEXT("SavePreset")).ButtonStyle(Style(false)).ContentPadding(FMargin(16,8))
							.OnClicked_Lambda([this] { SaveNamed(); return FReply::Handled(); })
							[
								SNew(STextBlock).Font(Font(11,true)).ColorAndOpacity_Lambda([this] { return FSlateColor(PendingOverwrite.IsEmpty() ? Mint : Amber); })
								.Text_Lambda([this] { return FText::FromString(PendingOverwrite.IsEmpty() ? TEXT("Save preset") : TEXT("Confirm overwrite")); })
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Font(Font(10)).AutoWrapText(true)
						.ColorAndOpacity_Lambda([this] { return FSlateColor(Model->HasError() ? Amber : Soft); })
						.Text_Lambda([this]
						{
							return FText::FromString(Model->Message().IsEmpty()
								? TEXT("Resuming saves Last session automatically. F3 toggles ride telemetry.") : Model->Message());
						})
					]
				]
			]
		]
	];
	ShowPage(Model->LastPage);
	RefreshText();
}

TSharedRef<SWidget> SRideTuning::MakeRow(const FTuningField& Field)
{
	using namespace RidePanel;
	const FString Key = Field.Key;
	const float VerticalPadding = Field.Page == ETuningPage::Handling && Model->GetSchema() != ETuningSchema::LegacyV1 ? 5.f : 7.f;
	return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Tile).Padding(FMargin(10,VerticalPadding))
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text(FText::FromString(Field.Label)).Font(Font(11,true))
				.ColorAndOpacity_Lambda([this, Key] { return FSlateColor(FMath::IsNearlyEqual(Model->Get(Key), Model->Default(Key)) ? FLinearColor::White : Mint); })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)[ Label(Field.Help, 9, Soft) ]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(135)
			[
				SNew(SSlider).Tag(FName(*Key)).Style(SliderStyle()).MinValue(Field.DisplayMin()).MaxValue(Field.DisplayMax()).StepSize(Field.DisplayStep)
				.Value_Lambda([this, &Field] { return Field.ToDisplay(Model->Get(Field.Key)); })
				.OnValueChanged_Lambda([this, &Field](float V) { Model->SetDisplay(Field, V, true); })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10,0,6,0)
		[
			SNew(SBox).WidthOverride(76).HeightOverride(29)
			[
				SNew(SSpinBox<float>).MinValue(Field.DisplayMin()).MaxValue(Field.DisplayMax()).Delta(Field.DisplayStep)
				.MaxFractionalDigits(2).Font(Font(11,true)).EnableWheel(false).Justification(ETextJustify::Center)
				.ToolTipText(FText::FromString(FString::Printf(TEXT("Range %.2f to %.2f %s  /  Factory %.2f %s"),
					Field.DisplayMin(), Field.DisplayMax(), *Field.Unit, Field.ToDisplay(Model->Default(Key)), *Field.Unit)))
				.Value_Lambda([this, &Field] { return Field.ToDisplay(Model->Get(Field.Key)); })
				.OnValueChanged_Lambda([this, &Field](float V) { Model->SetDisplay(Field, V); })
				.OnValueCommitted_Lambda([this, &Field](float V, ETextCommit::Type) { Model->SetDisplay(Field, V); })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[ SNew(SBox).WidthOverride(43)[ Label(Field.Unit, 10, Soft) ] ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[ Button(TEXT("Reset"), [this, Key] { Model->Reset(Key); }) ]
	];
}

void SRideTuning::ShowPage(ETuningPage Page)
{
	CurrentPage = Page;
	Model->LastPage = Page;
	bLibrary = false;
	auto List = SNew(SScrollBox);
	for (const auto& Field : Model->Fields())
	{
		if (Field.Page == Page) List->AddSlot().Padding(0,0,0,4)[ MakeRow(Field) ];
	}
	if (Page == ETuningPage::Clutch)
	{
		using namespace RidePanel;
		auto Band = [](FLinearColor Color)
		{
			return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Color);
		};
		List->AddSlot().Padding(10,8,10,5)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1)[ Label(TEXT("100%  Pulled in"), 10, Soft) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Label(TEXT("Friction zone"), 10, Mint, true) ]
			+ SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Right)[ Label(TEXT("Released  0%"), 10, Soft) ]
		];
		List->AddSlot().Padding(10,0)
		[
			SNew(SBox).HeightOverride(9)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(TAttribute<float>::CreateLambda([this] { return 100.f - Model->Get(TEXT("BitePullPercent")); }))[ Band(Soft) ]
				+ SHorizontalBox::Slot().FillWidth(TAttribute<float>::CreateLambda([this] { return Model->Get(TEXT("BitePullPercent")) - Model->Get(TEXT("FullPullPercent")); }))[ Band(Mint) ]
				+ SHorizontalBox::Slot().FillWidth(TAttribute<float>::CreateLambda([this] { return Model->Get(TEXT("FullPullPercent")); }))[ Band(Soft) ]
			]
		];
	}
	Rows->SetContent(List);
}

void SRideTuning::ShowPresets()
{
	using namespace RidePanel;
	bLibrary = true;
	auto List = SNew(SScrollBox);
	List->AddSlot().Padding(0,10,0,10)[ Label(TEXT("Load a setup   /   Revert edits returns to the values you opened with."), 11, Soft) ];
	if (Model->HasSession())
	{
		List->AddSlot().Padding(0,0,0,8)
		[ Button(TEXT("Last session"), [this] { if (Model->RestoreSession()) RefreshText(); }, true) ];
	}
	const auto Names = Model->List();
	if (Names.IsEmpty())
	{
		List->AddSlot().Padding(0,10)[ Label(TEXT("No named presets yet. Enter a name below and select Save preset."), 11, Soft) ];
	}
	for (const FString& Name : Names)
	{
		List->AddSlot().Padding(0,0,0,6)
		[ Button(Name, [this, Name] { if (Model->Load(Name)) RefreshText(); }) ];
	}
	const bool bBalance = Model->GetSchema() == ETuningSchema::BalanceV5;
	const auto PreviousNames = Model->PreviousPresets();
	const bool bPreviousSession = Model->HasPreviousSession();
	if (bPreviousSession || PreviousNames.Num())
	{
		List->AddSlot().Padding(0,14,0,6)[ Label(bBalance
			? TEXT("Import from Sprint 05   /   Handling and brake key settings return to factory values.")
			: TEXT("Import from classic manual   /   Wheel settings return to factory values."), 10, Soft) ];
		if (bPreviousSession)
		{
			List->AddSlot().Padding(0,0,0,6)
			[ Button(bBalance ? TEXT("Import last wheel session") : TEXT("Import last manual session"), [this] { if (Model->ImportPrevious()) RefreshText(); }) ];
		}
		for (const FString& Name : PreviousNames)
		{
			List->AddSlot().Padding(0,0,0,6)
			[ Button(TEXT("Import   /   ") + Name, [this, Name] { if (Model->ImportPrevious(Name)) RefreshText(); }) ];
		}
	}
	const TCHAR* SessionPath = bBalance
		? TEXT("Session file    /    Saved/Tuning/Balance/LastSession.json")
		: Model->GetSchema() == ETuningSchema::WheelsV4
		? TEXT("Session file    /    Saved/Tuning/Wheels/LastSession.json")
		: Model->GetSchema() == ETuningSchema::ManualV3
		? TEXT("Session file    /    Saved/Tuning/Manual/LastSession.json")
		: Model->GetSchema() == ETuningSchema::MT07V2
		? TEXT("Session file    /    Saved/Tuning/MT07/LastSession.json")
		: TEXT("Session file    /    Saved/Tuning/LastSession.json");
	List->AddSlot().Padding(0,12)[ Label(SessionPath, 10, Soft) ];
	Rows->SetContent(List);
}

void SRideTuning::RefreshText()
{
	const FTuningPreset& Active = Model->Current();
	Notes->SetText(FText::FromString(Active.Notes));
	NameBox->SetText(FText::FromString(Active.Name == TEXT("Factory") ? TEXT("") : Active.Name));
	PendingOverwrite.Reset();
}

void SRideTuning::SaveNamed()
{
	const FString Name = NameBox->GetText().ToString().TrimStartAndEnd();
	const bool bConfirm = !PendingOverwrite.IsEmpty() && PendingOverwrite == Name;
	PendingOverwrite.Reset();
	if (Model->Save(Name, bConfirm))
	{
		if (bLibrary) ShowPresets();
	}
	else if (!bConfirm && Model->List().Contains(Name)) PendingOverwrite = Name;
}

void SRideTuning::Resume()
{
	if (Rider.IsValid()) Rider->CloseTuning();
}

FReply SRideTuning::OnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::F2 || Event.GetKey() == EKeys::Escape)
	{
		if (!Event.IsRepeat()) Resume();
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

FReply SRideTuning::OnMouseButtonDown(const FGeometry&, const FPointerEvent&)
{
	return FReply::Handled().SetUserFocus(AsShared());
}
